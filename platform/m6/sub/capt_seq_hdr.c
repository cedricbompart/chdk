#include "lolevel.h"
#include "platform.h"
#include "core.h"

#define USE_STUBS_NRFLAG 1
#define NR_AUTO (-1)

#include "../../../generic/capt_seq.c"

char *current_raw_addr;

// Exposure overrides. Canon keeps its own metered values for each frame, so a value CHDK sets is
// noticed here (before/after the CHDK code that sets it) and applied again where the firmware uses it:
//   Tv: Shutter.c converts PROPCASE_TV, put back in shutter_apex2us
//   Av: ExpDrv sub_e029fa16 moves the iris to its message +4, set in expdrv_apply_overrides
//   Sv: burst frames get it as a fixed PROPCASE_ISO_MODE, applied in expdrv_apply_overrides
typedef struct {
    int     prop;       // property CHDK sets
    int     exif_prop;  // property the EXIF reads from the per-shot copy
    short   before;
    short   value;      // CHDK value for the next frame
    short   metered;    // Canon's value for the current frame
    int     active;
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

// Canon builds the EXIF from a per-shot copy of the properties (PropertyCase.c instance, read through
// PCaseWrapper.c sub_e02eafd0). The shot info keeps it at +0x1c (taken by sub_e036b286 @0xe004ca6c);
// the capture function writes it with sub_e036b47a. The copy holds Canon's metered values, so write
// the overrides used for this shot into it.
#define SHOT_PCASE_INST  (0x1c/4)
typedef int (*pcase_inst_set_t)(void *inst, int id, void *buf, int size);
#define pcase_inst_set   ((pcase_inst_set_t)0xe036b47b)

static void fix_exif_overrides(char **ptr)
{
    int k;
    void *inst = ptr[SHOT_PCASE_INST];
    if ((unsigned)inst < 0x1000) return;
    for (k = 0; k < EXPO_COUNT; k++) {
        expo_override_t *o = &expo_override[k];
        short v = o->value;
        if (!o->active) continue;
        pcase_inst_set(inst, o->exif_prop, &v, sizeof(v));
        if (o->exif_prop != o->prop)
            pcase_inst_set(inst, o->prop, &v, sizeof(v));
        // the DNG reads the live properties (capture_data_for_exif, in the raw hook before bracketing)
        set_property_case(o->prop, &v, sizeof(v));
    }
}

// called from the main capture function (sub_e004d9da_my) just before the raw hook
// ptr = shot info; sub_e00520dc stores the CaptMemMan buffer address of the shot at +0x40 (@0xe005211a)
// also puts CHDK exposure overrides into the EXIF copy of this shot (fix_exif_overrides)
void capt_seq_raw_addr_init(char **ptr)
{
    if ((unsigned)ptr < 0x1000) {
        current_raw_addr = NULL;
        return;
    }
    current_raw_addr = *(ptr + 0x40/4);
    fix_exif_overrides(ptr);
}

void clear_current_raw_addr(void)
{
    current_raw_addr = NULL;
}

// ISO of burst frames. The sensor gain comes from the Sensitive.c state, which sub_e02fb03e builds from
// PROPCASE_ISO_MODE (sub_e02fad2c). With a fixed ISO, FixExposure (ExpCtrl.c sub_e0292626) leaves it alone
// for each frame; with Auto ISO it meters its own (sub_e02fb550 checked per frame @0xe0292956).
// shooting_set_sv96 switches to Auto ISO, so a CHDK Sv for the next frame is set as a fixed ISO_MODE
// and applied in the ExpDrv message handler of that frame. A fixed user ISO is put back by CHDK's
// ISO mode restore (shooting_update_state); an Auto one by burst_iso_restore, from the kbd task.
typedef int (*iso_from_sv96_t)(int sv96);
#define iso_from_sv96    ((iso_from_sv96_t)0xe024e7cd)  // ISO of the 1/3 stop band holding sv96 (10..64000)
typedef int (*sv96_from_iso_t)(short *sv96, short *sv96_2, short *a, short *b, int iso);
#define sv96_from_iso    ((sv96_from_iso_t)0xe024e85b)  // 0 if iso is in the firmware ISO table
#define apply_iso_mode   ((void (*)(void))0xe02fb03f)    // Sensitive.c: gain from PROPCASE_ISO_MODE
#define ISO_MODE_FIXED   50                              // ISO_MODE 0 and 1 are Auto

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

static void burst_iso_before_hook(void)
{
    if (burst_iso_next) {
        // let shooting_set_sv96 see the user's ISO mode again, not the one set for this frame
        set_iso_mode_prop(burst_iso_user);
    } else {
        burst_iso_user = get_iso_mode_prop();
    }
}

static void burst_iso_after_hook(void)
{
    expo_override_t *o = &expo_override[EXPO_SV];
    short sv = 0;
    int iso;
    if (!o->active)
        return;
    iso = iso_from_sv96(o->value);
    if (sv96_from_iso(&sv, 0, 0, 0, iso) != 0)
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

// CHDK sets the next burst frame's Tv, Av or Sv during the raw hook (shooting_bracketing, from raw processing).
// Canon goes back to its metered values for each frame, so keep what CHDK set.
void capt_seq_raw_hook_c(void)
{
    burst_iso_before_hook();
    expo_override_snapshot();
    capt_seq_hook_raw_here();
    expo_override_keep_changes(0, 0);
    burst_iso_after_hook();
}

void __attribute__((naked,noinline)) capt_seq_raw_hook(void)
{
    asm volatile(
        "    push.w  {r0-r12,lr}\n"
        "    bl      capt_seq_raw_hook_c\n"
        "    pop.w   {r0-r12,pc}\n"
    );
}

// Canon recomputes the exposure after the capt_seq_task override (menu overrides, script set_tv96 etc.),
// so the override's values are saved here and applied again later.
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

// called by the copied ExpDrv sub_e029fa16 before it reads the message: +4 Av, +6 Tv (APEX96),
// +8 extra digital gain (ImgGain.c sub_e01cfa76, 0 with a fixed ISO); sent only by FixExposure and MainFlash.c
// GetUsableAvRange: Av96 range of the lens at its current zoom, from the cached lens status (0x20142c);
// both ends are equal when no lens type is reported (lens without contacts)
typedef void (*get_usable_av_range_t)(short *open_av96, short *close_av96);
#define get_usable_av_range ((get_usable_av_range_t)0xe0305cdd)

// keep a CHDK Av within the lens range, so that the EXIF and DNG say the aperture actually used
static short clamp_av96_to_lens(short av96)
{
    short open_av96 = 0, close_av96 = 0;
    get_usable_av_range(&open_av96, &close_av96);
    if (close_av96 <= open_av96)
        return av96;
    if (av96 < open_av96)
        return open_av96;
    if (av96 > close_av96)
        return close_av96;
    return av96;
}

void expdrv_apply_overrides(short *msg)
{
    expo_override[EXPO_AV].metered = msg[2];
    expo_override[EXPO_SV].metered = msg[4];
    if (expo_override[EXPO_AV].active) {
        expo_override[EXPO_AV].value = clamp_av96_to_lens(expo_override[EXPO_AV].value);
        msg[2] = expo_override[EXPO_AV].value;
    }
    if (burst_iso_apply) {
        // gain of the ISO_MODE set in the raw hook, combined with +8 later in this handler (sub_e01cfae2).
        // Once only: the last frame's raw hook also sets it, and no frame follows.
        burst_iso_apply = 0;
        apply_iso_mode();
        if (msg[4] != -0xc00)   // -0xc00: no gain (ImgGain.c asserts on it)
            msg[4] = 0;
    }
}

void __attribute__((naked,noinline)) capt_seq_expo_override(void)
{
    asm volatile(
        "    push.w  {r0-r12,lr}\n"
        "    bl      capt_seq_expo_override_c\n"
        "    pop.w   {r0-r12,pc}\n"
    );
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
