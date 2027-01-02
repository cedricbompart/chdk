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
 *                                         they set are kept (expo_override[]), an Sv as a fixed ISO
 *   each frame  FixExposure (ExpCtrl.c)   Canon meters frame 1; burst frames 2+ reuse frame 1's
 *                                         exposure, except that with Auto ISO it meters the ISO again
 *               expdrv_apply_overrides    ExpDrv set-exposure message: Av, and the gain of the
 *                                         fixed ISO
 *               shutter_apex2us           Shutter.c converts the Tv: put back the CHDK Tv
 *               fix_exif_overrides        the shot's EXIF copy and the live properties (DNG)
 *               capt_seq_raw_hook_c       CHDK raw hook; bracketing sets the next frame's Tv, Av or Sv
 *   shot end    iso_auto_restore          kbd task: Auto ISO put back after the shot
 *
 * What is handled where (tested status in platform/m6/notes.txt):
 *   Tv   override (menu, script), single shot and burst; bracketing   shutter_apex2us
 *   Av   override (menu, script), single shot and burst; bracketing   expdrv_apply_overrides,
 *        clamped to the lens range (disabled for a lens without contacts)
 *   ISO  override (menu, script), single shot and burst; bracketing, user ISO fixed or Auto: a
 *        fixed ISO mode is set at shot start (frame 1) or in the raw hook (next frame) and its gain
 *        applied in expdrv_apply_overrides; CHDK's restore puts back a fixed user ISO,
 *        iso_auto_restore an Auto one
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
 * ISO set by CHDK
 *
 * The sensor gain comes from the Sensitive.c state, which ApplyIsoModeGain builds from PROPCASE_ISO_MODE.
 * shooting_set_sv96 switches to Auto ISO, and with Auto ISO FixExposure (ExpCtrl.c sub_e0292626,
 * IsAutoIso sub_e02fb550 checked per frame @0xe0292956) takes the analog gain from Canon's own Auto ISO
 * state and puts only the rest of the CHDK Sv in the message's digital gain, which stops at -1 stop
 * (sub_e02f25a2): below that the brightness and the black level are wrong. So a CHDK Sv is set as a
 * fixed ISO mode and its gain applied in the ExpDrv message handler of that frame.
 */
extern int _IsoFromSv96(int sv96);
extern int _Sv96FromIso(short *sv96, short *sv96_2, short *a, short *b, int iso);
extern void _ApplyIsoModeGain(void);

#define ISO_MODE_FIXED   50     // ISO_MODE 0 and 1 are Auto

static int iso_user_mode;       // ISO_MODE at shot start, before CHDK changed it (Auto: 0 or 1)
static int iso_mode_fixed;      // ISO_MODE set for the coming frame, 0 if none
static int iso_gain_pending;    // the next ExpDrv message applies iso_mode_fixed; cleared once used

// Auto user ISO: ISO_MODE to put back once shooting ends, and the fixed one the shot left set
static volatile int iso_auto_restore_pending;
static volatile int iso_auto_restore_mode;
static volatile int iso_auto_restore_set;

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

// an active Sv override becomes the fixed ISO mode of the coming frame, rounded to the firmware ISO
// of its 1/3 stop band (the EXIF then says that ISO)
static void iso_override_to_fixed_mode(void)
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
    iso_mode_fixed = iso;
    iso_gain_pending = 1;
    if (iso_user_mode < ISO_MODE_FIXED) {
        iso_auto_restore_mode = iso_user_mode;
        iso_auto_restore_set = iso;
        iso_auto_restore_pending = 1;
    }
}

// ExpDrv message handler: the gain of the fixed ISO mode. Once only: the last frame's raw hook also
// sets it, and no frame follows.
static void iso_gain_apply(short *msg)
{
    if (!iso_gain_pending)
        return;
    iso_gain_pending = 0;
    _ApplyIsoModeGain();
    // the handler adds the message's extra digital gain to it later (sub_e01cfae2)
    if (msg[4] != -0xc00)   // -0xc00: no gain (ImgGain.c asserts on it)
        msg[4] = 0;
}

// kbd task, before kbd_process: once shooting ends, put back the Auto ISO mode the shot replaced.
// Runs before CHDK's own restore, which then puts back a fixed ISO the menu override saved.
// Left alone if something else changed ISO_MODE since the shot set it.
void iso_auto_restore(void)
{
    if (!iso_auto_restore_pending || shooting_in_progress())
        return;
    iso_auto_restore_pending = 0;
    if (get_iso_mode_prop() == iso_auto_restore_set)
        set_iso_mode_prop(iso_auto_restore_mode);
}

/*---------------------------------------------------------------------------------------------------
 * Av: kept within the lens range, so that the EXIF and DNG say the aperture actually used
 *
 * GetUsableAvRange: Av96 range of the lens at its current zoom, from the cached lens status (0x20142c);
 * both ends are equal when no lens type is reported (lens without contacts)
 */
extern void _GetUsableAvRange(short *open_av96, short *close_av96);

// Returns 0 for a lens without contacts; its Av cannot be controlled, so Canon's Av is kept.
static int lens_av96_range(short *open_av96, short *close_av96)
{
    short open = 0, close = 0;
    _GetUsableAvRange(&open, &close);
    if (close <= open)
        return 0;
    if (open_av96)
        *open_av96 = open;
    if (close_av96)
        *close_av96 = close;
    return 1;
}

static short clamp_av96_to_range(short av96, short open_av96, short close_av96)
{
    if (av96 < open_av96)
        return open_av96;
    if (av96 > close_av96)
        return close_av96;
    return av96;
}

static short clamp_av96_to_lens(short av96)
{
    short open_av96 = 0, close_av96 = 0;
    if (!lens_av96_range(&open_av96, &close_av96))
        return av96;
    return clamp_av96_to_range(av96, open_av96, close_av96);
}

// A lens without contacts cannot be stopped down by CHDK: put Canon's current Av back.
static void restore_canon_av_without_lens(void)
{
    short av;
    if (lens_av96_range(0, 0))
        return;
    av = (short)_GetCurrentAvValue();
    set_property_case(PROPCASE_AV, &av, sizeof(av));
    set_property_case(PROPCASE_AV2, &av, sizeof(av));
    expo_override[EXPO_AV].value = av;
    expo_override[EXPO_AV].active = 0;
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
    iso_user_mode = get_iso_mode_prop();
    iso_mode_fixed = 0;
    iso_gain_pending = 0;
    expo_override_snapshot();
    extern void shooting_expo_param_override_thumb(void);
    shooting_expo_param_override_thumb();
    expo_override_keep_changes(1, enabled);
    restore_canon_av_without_lens();
    iso_override_to_fixed_mode();
}

// called by the copied ExpDrv set-exposure function sub_e029fa16 before it reads the message:
// +4 Av, +6 Tv (APEX96), +8 extra digital gain (ImgGain.c sub_e01cfa76, 0 with a fixed ISO).
// Sent only by FixExposure and MainFlash.c.
void expdrv_apply_overrides(short *msg)
{
    expo_override[EXPO_AV].metered = msg[2];
    expo_override[EXPO_SV].metered = msg[4];
    if (expo_override[EXPO_AV].active) {
        short open_av96 = 0, close_av96 = 0;
        if (lens_av96_range(&open_av96, &close_av96)) {
            expo_override[EXPO_AV].value =
                clamp_av96_to_range(expo_override[EXPO_AV].value, open_av96, close_av96);
            msg[2] = expo_override[EXPO_AV].value;
        }
    }
    iso_gain_apply(msg);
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
        if (k == EXPO_AV && !lens_av96_range(0, 0)) continue;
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
extern void update_dng_lens_info(void);     // main.c

void capt_seq_raw_hook_c(void)
{
    // let shooting_set_sv96 see the user's ISO mode again, not the one set for this frame
    if (iso_mode_fixed)
        set_iso_mode_prop(iso_user_mode);
    expo_override_snapshot();
    update_dng_lens_info();     // read by the DNG header code in the CHDK raw hook
    capt_seq_hook_raw_here();
    expo_override_keep_changes(0, 0);
    restore_canon_av_without_lens();
    iso_override_to_fixed_mode();
}
