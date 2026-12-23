/*
 * CHDK exposure overrides (Tv, Av, ISO) in the capture sequence.
 *
 * Not a separate object: capt_seq_hdr.c includes this file, so it is compiled into the generated
 * capt_seq.c with the hooks that call it. code_gen.txt places the hooks in the copied firmware code.
 *
 * Why it is needed: Canon keeps its own exposure for each frame and works it out again after CHDK
 * has set one. So each value CHDK sets in the shooting properties is noticed here and applied again
 * at the place where the firmware actually uses it.
 *
 * Order of events in a shot:
 *   shot start  capt_seq_expo_override_c  CHDK's menu and script overrides run; the Tv, Av and Sv
 *                                         they set are kept (expo_override[])
 *   each frame  FixExposure (ExpCtrl.c)   Canon meters frame 1; burst frames 2+ reuse frame 1's
 *                                         exposure, except that with Auto ISO it meters the ISO again
 *               expdrv_apply_overrides    ExpDrv set-exposure message: Av, and the ISO gain of
 *                                         burst frames
 *               shutter_apex2us           Shutter.c converts the Tv: put back the CHDK Tv
 *               fix_exif_overrides        the shot's EXIF copy and the live properties (DNG)
 *               capt_seq_raw_hook_c       CHDK raw hook; bracketing sets the next frame's Tv, Av or Sv
 *   shot end    burst_iso_restore         kbd task: Auto ISO put back after a burst
 *
 * What is handled where (tested status in platform/m6/notes.txt):
 *   Tv   override (menu, script), single shot and burst; bracketing   shutter_apex2us
 *   Av   override (menu, script), single shot and burst; bracketing   expdrv_apply_overrides,
 *        clamped to the lens range (no clamp for a lens without contacts)
 *   ISO  single shot, or frame 1 of a burst: Canon uses the properties CHDK sets, nothing to do
 *        burst frames 2+ (bracketing, menu override), user ISO fixed or Auto: a fixed ISO mode is
 *        set in the raw hook and its gain applied in expdrv_apply_overrides; CHDK's restore puts
 *        back a fixed user ISO, burst_iso_restore an Auto one
 *   EXIF and DNG of every frame                                       fix_exif_overrides
 */

/*---------------------------------------------------------------------------------------------------
 * Overrides kept for the shot: one entry each for Tv, Av and Sv
 */
typedef struct {
    int     prop;       // property CHDK sets
    int     exif_prop;  // property the EXIF reads from the per-shot copy
    short   before;     // value before the CHDK code ran
    short   value;      // CHDK value for the current or next frame
    short   metered;    // Canon's value for the current frame
    int     active;     // value is applied
} expo_override_t;

enum { EXPO_TV, EXPO_AV, EXPO_SV, EXPO_COUNT };

// EXIF: ExposureTime 0x829a PROPCASE_TV2 @0xe03cff46, FNumber 0x829d PROPCASE_AV2 @0xe03d0012,
// ISO 0x8827 PROPCASE_SV @0xe03d009a (another branch reads properties 33 and 261, not seen)
static expo_override_t expo_override[EXPO_COUNT] = {
    { PROPCASE_TV, PROPCASE_TV2 },
    { PROPCASE_AV, PROPCASE_AV2 },
    { PROPCASE_SV, PROPCASE_SV },
};

static void expo_override_snapshot(void)
{
    int i;
    for (i = 0; i < EXPO_COUNT; i++)
        get_property_case(expo_override[i].prop, &expo_override[i].before, sizeof(short));
}

// shot: the exposure override decides each shot afresh, using 'enabled' for an override equal to the
// metered value; the raw hook (bracketing, for the next burst frame) only turns overrides on
static void expo_override_keep_changes(int shot, const int *enabled)
{
    int i;
    for (i = 0; i < EXPO_COUNT; i++) {
        expo_override_t *o = &expo_override[i];
        short v = 0;
        get_property_case(o->prop, &v, sizeof(v));
        if (shot) {
            o->value = v;
            o->active = (v != o->before) || enabled[i];
        } else if (v != o->before) {
            o->value = v;
            o->active = 1;
        }
    }
}

/*---------------------------------------------------------------------------------------------------
 * ISO of burst frames
 *
 * The sensor gain comes from the Sensitive.c state, which ApplyIsoModeGain builds from PROPCASE_ISO_MODE.
 * With a fixed ISO, FixExposure (ExpCtrl.c sub_e0292626) leaves it alone for each frame; with Auto ISO
 * it meters its own (IsAutoIso sub_e02fb550, checked per frame @0xe0292956). shooting_set_sv96 switches
 * to Auto ISO, so a CHDK Sv for the next frame is set as a fixed ISO mode and its gain applied in the
 * ExpDrv message handler of that frame.
 */
extern int _IsoFromSv96(int sv96);
extern int _Sv96FromIso(short *sv96, short *sv96_2, short *a, short *b, int iso);
extern void _ApplyIsoModeGain(void);

#define ISO_MODE_FIXED   50     // ISO_MODE 0 and 1 are Auto

static int burst_iso_user;  // ISO_MODE before the first frame CHDK changed (Auto: 0 or 1)
static int burst_iso_next;  // ISO_MODE set for the next frame, 0 if none
static int burst_iso_apply; // the next ExpDrv message applies burst_iso_next; cleared once used

// Auto user ISO: ISO_MODE to put back once shooting ends, and the fixed one the burst left set
static volatile int burst_iso_restore_pending;
static volatile int burst_iso_restore_mode;
static volatile int burst_iso_restore_set;

static void set_iso_mode_prop(int iso)
{
    set_property_case(PROPCASE_ISO_MODE, &iso, sizeof(iso));   // the firmware reads it as 4 bytes
}

static int get_iso_mode_prop(void)
{
    int mode = 0;
    get_property_case(PROPCASE_ISO_MODE, &mode, sizeof(mode));
    return mode;
}

// raw hook, before the CHDK code
static void burst_iso_before_hook(void)
{
    if (burst_iso_next) {
        // let shooting_set_sv96 see the user's ISO mode again, not the one set for this frame
        set_iso_mode_prop(burst_iso_user);
    } else {
        burst_iso_user = get_iso_mode_prop();
    }
}

// raw hook, after the CHDK code: an active Sv override becomes the fixed ISO mode of the next frame,
// rounded to the firmware ISO of its 1/3 stop band (the EXIF then says that ISO)
static void burst_iso_after_hook(void)
{
    expo_override_t *o = &expo_override[EXPO_SV];
    short sv = 0;
    int iso;
    if (!o->active)
        return;
    iso = _IsoFromSv96(o->value);
    if (_Sv96FromIso(&sv, 0, 0, 0, iso) != 0)
        return;
    o->value = sv;
    set_iso_mode_prop(iso);
    burst_iso_next = iso;
    burst_iso_apply = 1;
    if (burst_iso_user < ISO_MODE_FIXED) {
        burst_iso_restore_mode = burst_iso_user;
        burst_iso_restore_set = iso;
        burst_iso_restore_pending = 1;
    }
}

// ExpDrv message handler: the gain of the ISO mode set in the raw hook. Once only: the last frame's
// raw hook also sets it, and no frame follows.
static void burst_iso_apply_gain(short *msg)
{
    if (!burst_iso_apply)
        return;
    burst_iso_apply = 0;
    _ApplyIsoModeGain();
    // the handler adds the message's extra digital gain to it later (sub_e01cfae2)
    if (msg[4] != -0xc00)   // -0xc00: no gain (ImgGain.c asserts on it)
        msg[4] = 0;
}

// kbd task, before kbd_process: once shooting ends, put back the Auto ISO mode the burst replaced.
// Runs before CHDK's own restore, which then puts back a fixed ISO the menu override saved.
// Left alone if something else changed ISO_MODE since the burst set it.
void burst_iso_restore(void)
{
    if (!burst_iso_restore_pending || shooting_in_progress())
        return;
    burst_iso_restore_pending = 0;
    if (get_iso_mode_prop() == burst_iso_restore_set)
        set_iso_mode_prop(burst_iso_restore_mode);
}

/*---------------------------------------------------------------------------------------------------
 * Av: kept within the lens range, so that the EXIF and DNG say the aperture actually used
 *
 * GetUsableAvRange: Av96 range of the lens at its current zoom, from the cached lens status (0x20142c);
 * both ends are equal when no lens type is reported (lens without contacts)
 */
extern void _GetUsableAvRange(short *open_av96, short *close_av96);

static short clamp_av96_to_lens(short av96)
{
    short open_av96 = 0, close_av96 = 0;
    _GetUsableAvRange(&open_av96, &close_av96);
    if (close_av96 <= open_av96)
        return av96;
    if (av96 < open_av96)
        return open_av96;
    if (av96 > close_av96)
        return close_av96;
    return av96;
}

/*---------------------------------------------------------------------------------------------------
 * Hooks
 */

// shot start (capt_seq_task, wrapper capt_seq_expo_override): Canon works out the exposure again
// after the CHDK override (menu overrides, script set_tv96 etc.), so the values it sets are kept here
// and applied again later
void capt_seq_expo_override_c(void)
{
    int enabled[EXPO_COUNT];
    enabled[EXPO_TV] = is_tv_override_enabled;
    enabled[EXPO_AV] = is_av_override_enabled;
    enabled[EXPO_SV] = is_iso_override_enabled;
    burst_iso_next = 0;
    burst_iso_apply = 0;
    expo_override_snapshot();
    extern void shooting_expo_param_override_thumb(void);
    shooting_expo_param_override_thumb();
    expo_override_keep_changes(1, enabled);
}

// called by the copied ExpDrv set-exposure function sub_e029fa16 before it reads the message:
// +4 Av, +6 Tv (APEX96), +8 extra digital gain (ImgGain.c sub_e01cfa76, 0 with a fixed ISO).
// Sent only by FixExposure and MainFlash.c.
void expdrv_apply_overrides(short *msg)
{
    expo_override[EXPO_AV].metered = msg[2];
    expo_override[EXPO_SV].metered = msg[4];
    if (expo_override[EXPO_AV].active) {
        expo_override[EXPO_AV].value = clamp_av96_to_lens(expo_override[EXPO_AV].value);
        msg[2] = expo_override[EXPO_AV].value;
    }
    burst_iso_apply_gain(msg);
}

extern int apex2us(int apex_tv);

// called by the Shutter.c function in place of _apex2us
int shutter_apex2us(int apex_tv)
{
    expo_override[EXPO_TV].metered = apex_tv;
    if (expo_override[EXPO_TV].active) {
        // PROPCASE_TV is what apex2us uses; PROPCASE_TV2 too, as shooting_set_tv96_direct sets both
        short tv = expo_override[EXPO_TV].value;
        set_property_case(PROPCASE_TV, &tv, sizeof(tv));
        set_property_case(PROPCASE_TV2, &tv, sizeof(tv));
    }
    return apex2us(apex_tv);
}

// Canon builds the EXIF from a per-shot copy of the properties (PropertyCase.c instance, read through
// PCaseWrapper.c sub_e02eafd0). The shot info keeps it at +0x1c (taken by sub_e036b286 @0xe004ca6c);
// the capture function writes it with PropCaseInstSet. The copy holds Canon's metered values, so the
// overrides used for this shot are written into it. Called just before the raw hook.
#define SHOT_PCASE_INST  (0x1c/4)
extern int _PropCaseInstSet(void *inst, int id, void *buf, int size);

static void fix_exif_overrides(char **shot)
{
    int k;
    void *inst = shot[SHOT_PCASE_INST];
    if ((unsigned)inst < 0x1000) return;   // first page unmapped: no copy
    for (k = 0; k < EXPO_COUNT; k++) {
        expo_override_t *o = &expo_override[k];
        short v = o->value;
        if (!o->active) continue;
        _PropCaseInstSet(inst, o->exif_prop, &v, sizeof(v));
        if (o->exif_prop != o->prop)
            _PropCaseInstSet(inst, o->prop, &v, sizeof(v));
        // the DNG reads the live properties (capture_data_for_exif, in the raw hook before bracketing)
        set_property_case(o->prop, &v, sizeof(v));
    }
}

// raw hook (wrapper capt_seq_raw_hook): CHDK sets the next burst frame's Tv, Av or Sv here
// (shooting_bracketing, from raw processing). Canon goes back to its own values for each frame,
// so keep what CHDK set.
void capt_seq_raw_hook_c(void)
{
    burst_iso_before_hook();
    expo_override_snapshot();
    capt_seq_hook_raw_here();
    expo_override_keep_changes(0, 0);
    burst_iso_after_hook();
}
