// Unit tests for M6 exposure override logic (platform/m6/sub/expo_override.c).

#include "unity.h"
#include "fff.h"

#include "platform.h"
#include "conf.h"
#include "properties.h"
#include "shooting.h"
#include "raw.h"
#include "camera_info.h"
#include "lolevel.h"

/* ---- property store mock ---- */
static int prop_value[1024];
static int prop_writes[1024];
static int last_prop_written;

static void prop_reset(void)
{
    memset(prop_value, 0, sizeof(prop_value));
    memset(prop_writes, 0, sizeof(prop_writes));
    last_prop_written = -1;
}

static void prop_set_direct(int id, int value)
{
    prop_value[id] = value;
}

long get_property_case(long id, void *buf, long bufsize)
{
    if (id < 0 || id >= 1024 || !buf)
        return 0;
    memset(buf, 0, bufsize);
    memcpy(buf, &prop_value[id], bufsize < (long)sizeof(int) ? bufsize : sizeof(int));
    return bufsize;
}

long set_property_case(long id, void *buf, long bufsize)
{
    if (id >= 0 && id < 1024 && buf) {
        memset(&prop_value[id], 0, sizeof(prop_value[id]));
        memcpy(&prop_value[id], buf,
               bufsize < (long)sizeof(int) ? bufsize : sizeof(int));
        prop_writes[id]++;
        last_prop_written = id;
    }
    return bufsize;
}

/* ---- firmware mocks ---- */
static int mock_av_open, mock_av_close;
static int mock_current_av;
static int mock_iso_result, mock_sv_result, mock_sv_error;
static short mock_sv96;
static int last_iso_sv;
static int last_iso_iso;
static int apply_iso_gain_calls;
static int mock_apex_result;
static int last_apex_arg;
static int mock_shooting_in_progress;
static int lens_info_calls;
static int raw_hook_calls;
static int expo_override_thumb_calls;
static int mock_hook_active;
static int mock_hook_av;
static int mock_hook_tv;

static struct {
    void *inst;
    int id;
    short value;
} inst_set_calls[32];
static int inst_set_count;

void _GetUsableAvRange(short *open_av96, short *close_av96)
{
    *open_av96 = (short)mock_av_open;
    *close_av96 = (short)mock_av_close;
}

long _GetCurrentAvValue(void)
{
    return mock_current_av;
}

int _IsoFromSv96(int sv96)
{
    last_iso_sv = sv96;
    return mock_iso_result;
}

int _Sv96FromIso(short *sv96, short *sv96_2, short *a, short *b, int iso)
{
    (void)sv96_2;
    (void)a;
    (void)b;
    last_iso_iso = iso;
    if (mock_sv_error)
        return mock_sv_error;
    if (sv96)
        *sv96 = mock_sv96;
    return 0;
}

void _ApplyIsoModeGain(void)
{
    apply_iso_gain_calls++;
}

int _PropCaseInstSet(void *inst, int id, void *buf, int size)
{
    if (inst_set_count < (int)(sizeof(inst_set_calls) / sizeof(inst_set_calls[0]))) {
        inst_set_calls[inst_set_count].inst = inst;
        inst_set_calls[inst_set_count].id = id;
        short v = 0;
        if (buf && size >= (int)sizeof(short))
            memcpy(&v, buf, sizeof(v));
        inst_set_calls[inst_set_count].value = v;
        inst_set_count++;
    }
    return 0;
}

int apex2us(int apex_tv)
{
    last_apex_arg = apex_tv;
    return mock_apex_result;
}

void shooting_expo_param_override_thumb(void)
{
    expo_override_thumb_calls++;
    if (mock_hook_active) {
        if (mock_hook_tv >= 0)
            prop_set_direct(PROPCASE_TV, mock_hook_tv);
        if (mock_hook_av >= 0) {
            prop_set_direct(PROPCASE_AV, mock_hook_av);
            prop_set_direct(PROPCASE_AV2, mock_hook_av);
        }
    }
}

int shooting_in_progress(void)
{
    return mock_shooting_in_progress;
}

void update_dng_lens_info(void)
{
    lens_info_calls++;
}

void capt_seq_hook_raw_here(void)
{
    raw_hook_calls++;
    if (mock_hook_active) {
        if (mock_hook_tv >= 0)
            prop_set_direct(PROPCASE_TV, mock_hook_tv);
        if (mock_hook_av >= 0) {
            prop_set_direct(PROPCASE_AV, mock_hook_av);
            prop_set_direct(PROPCASE_AV2, mock_hook_av);
        }
    }
}

#include "../../../../../platform/m6/sub/expo_override.c"

void setUp(void)
{
    int i;
    prop_reset();
    memset(&conf, 0, sizeof(conf));
    memset(&camera_info, 0, sizeof(camera_info));

    mock_av_open = 352; // M6 EF-M 18-55 mm wide: f/3.5 to f/5.6
    mock_av_close = 480;
    mock_current_av = 168;
    mock_iso_result = 800;
    mock_sv96 = 768;
    mock_sv_error = 0;
    last_iso_sv = 0;
    last_iso_iso = 0;
    apply_iso_gain_calls = 0;
    mock_apex_result = 777;
    last_apex_arg = 0;
    mock_shooting_in_progress = 0;
    lens_info_calls = 0;
    raw_hook_calls = 0;
    expo_override_thumb_calls = 0;
    mock_hook_active = 0;
    mock_hook_tv = -1;
    mock_hook_av = -1;
    inst_set_count = 0;
    memset(inst_set_calls, 0, sizeof(inst_set_calls));

    for (i = 0; i < EXPO_COUNT; i++) {
        expo_override[i].before = 0;
        expo_override[i].value = 0;
        expo_override[i].metered = 0;
        expo_override[i].active = 0;
    }
    iso_user_mode = 0;
    iso_mode_fixed = 0;
    iso_gain_pending = 0;
    iso_auto_restore_pending = 0;
    iso_auto_restore_mode = 0;
    iso_auto_restore_set = 0;
}

void tearDown(void)
{
}

void test_clamp_av96_to_lens(void)
{
    mock_av_open = 352; // f/3.5
    mock_av_close = 480; // f/5.6
    TEST_ASSERT_EQUAL_INT(352, clamp_av96_to_lens(100));
    TEST_ASSERT_EQUAL_INT(352, clamp_av96_to_lens(352));
    TEST_ASSERT_EQUAL_INT(400, clamp_av96_to_lens(400));
    TEST_ASSERT_EQUAL_INT(480, clamp_av96_to_lens(480));
    TEST_ASSERT_EQUAL_INT(480, clamp_av96_to_lens(500));

    // Equal ends (no lens type / manual lens): leave the value unchanged.
    mock_av_open = 400;
    mock_av_close = 400;
    TEST_ASSERT_EQUAL_INT(123, clamp_av96_to_lens(123));
}

void test_shutter_apex2us_applies_active_tv_override(void)
{
    expo_override[EXPO_TV].active = 1;
    expo_override[EXPO_TV].value = 600;

    TEST_ASSERT_EQUAL_INT(777, shutter_apex2us(700));
    TEST_ASSERT_EQUAL_INT(700, last_apex_arg);
    TEST_ASSERT_EQUAL_INT(700, expo_override[EXPO_TV].metered);
    TEST_ASSERT_EQUAL_INT(600, prop_value[PROPCASE_TV]);
    TEST_ASSERT_EQUAL_INT(600, prop_value[PROPCASE_TV2]);
    TEST_ASSERT_EQUAL_INT(1, prop_writes[PROPCASE_TV]);
    TEST_ASSERT_EQUAL_INT(1, prop_writes[PROPCASE_TV2]);

    // Inactive: just call apex2us and record meter, do not write props.
    prop_reset();
    expo_override[EXPO_TV].active = 0;
    expo_override[EXPO_TV].value = 600;
    TEST_ASSERT_EQUAL_INT(777, shutter_apex2us(500));
    TEST_ASSERT_EQUAL_INT(500, last_apex_arg);
    TEST_ASSERT_EQUAL_INT(500, expo_override[EXPO_TV].metered);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_TV]);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_TV2]);
}

void test_expdrv_apply_overrides_clamps_av_and_applies_iso_gain_once(void)
{
    short msg[6] = {0, 0, 350, 0, -0xc00, 0};

    expo_override[EXPO_AV].active = 1;
    expo_override[EXPO_AV].value = 100;
    mock_av_open = 352; // M6 EF-M 18-55 mm wide: f/3.5 to f/5.6
    mock_av_close = 480;

    expdrv_apply_overrides(msg);
    TEST_ASSERT_EQUAL_INT(350, expo_override[EXPO_AV].metered);
    TEST_ASSERT_EQUAL_INT(352, expo_override[EXPO_AV].value);
    TEST_ASSERT_EQUAL_INT(352, msg[2]);
    TEST_ASSERT_EQUAL_INT(-0xc00, expo_override[EXPO_SV].metered);
    TEST_ASSERT_EQUAL_INT(0, apply_iso_gain_calls);

    // Inactive AV leaves the ExpDrv message untouched.
    msg[2] = 350;
    expo_override[EXPO_AV].active = 0;
    expo_override[EXPO_AV].value = 100;
    expdrv_apply_overrides(msg);
    TEST_ASSERT_EQUAL_INT(350, expo_override[EXPO_AV].metered);
    TEST_ASSERT_EQUAL_INT(100, expo_override[EXPO_AV].value);
    TEST_ASSERT_EQUAL_INT(350, msg[2]);

    // Equal range = manual lens / no contacts: Canon's Av stays in the message.
    msg[2] = 350;
    expo_override[EXPO_AV].active = 1;
    expo_override[EXPO_AV].value = 100;
    mock_av_open = 352;
    mock_av_close = 352;
    expdrv_apply_overrides(msg);
    TEST_ASSERT_EQUAL_INT(350, msg[2]);
    TEST_ASSERT_EQUAL_INT(100, expo_override[EXPO_AV].value);

    // ISO gain is applied once, then pending cleared.
    expo_override[EXPO_AV].active = 0;
    msg[4] = 123;
    iso_gain_pending = 1;
    expdrv_apply_overrides(msg);
    TEST_ASSERT_EQUAL_INT(1, apply_iso_gain_calls);
    TEST_ASSERT_EQUAL_INT(0, msg[4]);
    TEST_ASSERT_EQUAL_INT(0, iso_gain_pending);
    msg[4] = 456;
    expdrv_apply_overrides(msg);
    TEST_ASSERT_EQUAL_INT(1, apply_iso_gain_calls);
    TEST_ASSERT_EQUAL_INT(456, msg[4]);

    // -0xc00 means "no gain": do not overwrite it.
    msg[4] = -0xc00;
    iso_gain_pending = 1;
    expdrv_apply_overrides(msg);
    TEST_ASSERT_EQUAL_INT(2, apply_iso_gain_calls);
    TEST_ASSERT_EQUAL_INT(-0xc00, msg[4]);
}

void test_iso_override_to_fixed_mode_and_restore(void)
{
    expo_override[EXPO_SV].active = 1;
    expo_override[EXPO_SV].value = 768; // Sv96 for ISO 800
    iso_user_mode = 0; // Auto ISO

    iso_override_to_fixed_mode();

    TEST_ASSERT_EQUAL_INT(768, last_iso_sv);
    TEST_ASSERT_EQUAL_INT(800, last_iso_iso);
    TEST_ASSERT_EQUAL_INT(768, expo_override[EXPO_SV].value);
    TEST_ASSERT_EQUAL_INT(800, prop_value[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(1, prop_writes[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(800, iso_mode_fixed);
    TEST_ASSERT_EQUAL_INT(1, iso_gain_pending);
    TEST_ASSERT_EQUAL_INT(1, iso_auto_restore_pending);
    TEST_ASSERT_EQUAL_INT(0, iso_auto_restore_mode);
    TEST_ASSERT_EQUAL_INT(800, iso_auto_restore_set);

    // Inactive override does nothing.
    prop_reset();
    expo_override[EXPO_SV].active = 0;
    iso_mode_fixed = 0;
    iso_gain_pending = 0;
    iso_auto_restore_pending = 0;
    iso_override_to_fixed_mode();
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(0, iso_mode_fixed);
    TEST_ASSERT_EQUAL_INT(0, iso_gain_pending);
    TEST_ASSERT_EQUAL_INT(0, iso_auto_restore_pending);

    // Rounding failure does not change props.
    prop_reset();
    expo_override[EXPO_SV].active = 1;
    expo_override[EXPO_SV].value = 768;
    iso_mode_fixed = 0;
    mock_sv_error = 1;
    iso_override_to_fixed_mode();
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(768, expo_override[EXPO_SV].value);
    TEST_ASSERT_EQUAL_INT(0, iso_mode_fixed);
    TEST_ASSERT_EQUAL_INT(0, iso_gain_pending);

    // User fixed ISO: no Auto restore needed.
    prop_reset();
    mock_sv_error = 0;
    expo_override[EXPO_SV].active = 1;
    expo_override[EXPO_SV].value = 768;
    iso_user_mode = 200;
    iso_auto_restore_pending = 0;
    iso_override_to_fixed_mode();
    TEST_ASSERT_EQUAL_INT(800, iso_mode_fixed);
    TEST_ASSERT_EQUAL_INT(0, iso_auto_restore_pending);

    // Restore only if the shot's fixed mode is still the current property.
    prop_reset();
    iso_auto_restore_pending = 1;
    iso_auto_restore_mode = 1;
    iso_auto_restore_set = 800;
    prop_set_direct(PROPCASE_ISO_MODE, 800);
    mock_shooting_in_progress = 0;
    iso_auto_restore();
    TEST_ASSERT_EQUAL_INT(1, prop_value[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(0, iso_auto_restore_pending);

    prop_reset();
    iso_auto_restore_pending = 1;
    iso_auto_restore_mode = 1;
    iso_auto_restore_set = 800;
    prop_set_direct(PROPCASE_ISO_MODE, 999);
    iso_auto_restore();
    TEST_ASSERT_EQUAL_INT(999, prop_value[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(0, iso_auto_restore_pending);

    prop_reset();
    iso_auto_restore_pending = 1;
    iso_auto_restore_mode = 1;
    iso_auto_restore_set = 800;
    prop_set_direct(PROPCASE_ISO_MODE, 800);
    mock_shooting_in_progress = 1;
    iso_auto_restore();
    TEST_ASSERT_EQUAL_INT(800, prop_value[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(1, iso_auto_restore_pending);
}

void test_capt_seq_expo_override_keeps_changes_and_fixes_iso(void)
{
    conf.override_disable = 0;
    conf.tv_override_enabled = 1;
    conf.tv_enum_type = TV_OVERRIDE_EV_STEP;
    conf.av_override_enabled = 1;
    conf.iso_override_value = 1;
    conf.iso_override_koef = 1;

    prop_set_direct(PROPCASE_ISO_MODE, 1);
    prop_set_direct(PROPCASE_TV, 100);
    prop_set_direct(PROPCASE_AV, 200);
    prop_set_direct(PROPCASE_SV, 672); // Sv96 for ISO 400
    mock_hook_active = 1;
    mock_hook_tv = -1; // unchanged
    mock_hook_av = 250; // changed by Canon/CHDK hook
    mock_sv96 = 672;
    mock_iso_result = 400;

    capt_seq_expo_override_c();

    TEST_ASSERT_EQUAL_INT(1, expo_override_thumb_calls);
    TEST_ASSERT_EQUAL_INT(1, expo_override[EXPO_TV].active);
    TEST_ASSERT_EQUAL_INT(100, expo_override[EXPO_TV].value);
    TEST_ASSERT_EQUAL_INT(1, expo_override[EXPO_AV].active);
    TEST_ASSERT_EQUAL_INT(250, expo_override[EXPO_AV].value);
    TEST_ASSERT_EQUAL_INT(1, expo_override[EXPO_SV].active);
    TEST_ASSERT_EQUAL_INT(672, expo_override[EXPO_SV].value);
    TEST_ASSERT_EQUAL_INT(1, iso_user_mode);
    TEST_ASSERT_EQUAL_INT(400, prop_value[PROPCASE_ISO_MODE]);
    TEST_ASSERT_EQUAL_INT(400, iso_mode_fixed);
    TEST_ASSERT_EQUAL_INT(1, iso_gain_pending);
    TEST_ASSERT_EQUAL_INT(1, iso_auto_restore_pending);
    TEST_ASSERT_EQUAL_INT(1, iso_auto_restore_mode);
    TEST_ASSERT_EQUAL_INT(400, iso_auto_restore_set);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_AV]);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_AV2]);
}

void test_capt_seq_expo_override_blocks_av_without_lens(void)
{
    conf.override_disable = 0;
    conf.av_override_enabled = 1;
    conf.tv_override_enabled = 0;
    conf.iso_override_koef = 0;

    prop_set_direct(PROPCASE_AV, 576);
    prop_set_direct(PROPCASE_AV2, 576);
    mock_av_open = 168;
    mock_av_close = 168;
    mock_current_av = 168;
    mock_hook_active = 1;
    mock_hook_tv = -1;
    mock_hook_av = 576;

    capt_seq_expo_override_c();

    TEST_ASSERT_EQUAL_INT(168, prop_value[PROPCASE_AV]);
    TEST_ASSERT_EQUAL_INT(168, prop_value[PROPCASE_AV2]);
    TEST_ASSERT_EQUAL_INT(168, expo_override[EXPO_AV].value);
    TEST_ASSERT_EQUAL_INT(0, expo_override[EXPO_AV].active);
}

void test_capt_seq_raw_hook_blocks_av_without_lens(void)
{
    prop_set_direct(PROPCASE_AV, 168);
    prop_set_direct(PROPCASE_AV2, 168);
    mock_av_open = 168;
    mock_av_close = 168;
    mock_current_av = 168;
    mock_hook_active = 1;
    mock_hook_tv = -1;
    mock_hook_av = 576; // Av bracketing writes the next frame's value

    capt_seq_raw_hook_c();

    TEST_ASSERT_EQUAL_INT(168, prop_value[PROPCASE_AV]);
    TEST_ASSERT_EQUAL_INT(168, prop_value[PROPCASE_AV2]);
    TEST_ASSERT_EQUAL_INT(168, expo_override[EXPO_AV].value);
    TEST_ASSERT_EQUAL_INT(0, expo_override[EXPO_AV].active);
}

void test_capt_seq_raw_hook_restores_iso_mode_and_tracks_bracketing(void)
{
    expo_override[EXPO_TV].active = 0;
    expo_override[EXPO_AV].active = 0;
    expo_override[EXPO_SV].active = 0;
    iso_mode_fixed = 400;
    iso_user_mode = 1;
    prop_set_direct(PROPCASE_ISO_MODE, 400);
    prop_set_direct(PROPCASE_TV, 100);
    prop_set_direct(PROPCASE_AV, 250);
    prop_set_direct(PROPCASE_SV, 672);
    mock_hook_active = 1;
    mock_hook_tv = 150; // bracketing changes Tv for next frame
    mock_hook_av = -1;

    capt_seq_raw_hook_c();

    TEST_ASSERT_EQUAL_INT(1, prop_value[PROPCASE_ISO_MODE]); // user mode restored first
    TEST_ASSERT_EQUAL_INT(1, lens_info_calls);
    TEST_ASSERT_EQUAL_INT(1, raw_hook_calls);
    TEST_ASSERT_EQUAL_INT(1, expo_override[EXPO_TV].active);
    TEST_ASSERT_EQUAL_INT(150, expo_override[EXPO_TV].value);
    TEST_ASSERT_EQUAL_INT(0, expo_override[EXPO_AV].active);
    TEST_ASSERT_EQUAL_INT(0, expo_override[EXPO_SV].active);
}

void test_fix_exif_overrides_writes_active_entries(void)
{
    char *shot[8];
    int i;

    memset(shot, 0, sizeof(shot));
    shot[0x1c / 4] = (char *)0x2000;

    expo_override[EXPO_TV].active = 1;
    expo_override[EXPO_TV].value = 600;
    expo_override[EXPO_AV].active = 1;
    expo_override[EXPO_AV].value = 300;
    expo_override[EXPO_SV].active = 1;
    expo_override[EXPO_SV].value = 768;

    fix_exif_overrides(shot);

    TEST_ASSERT_EQUAL_INT(5, inst_set_count);
    TEST_ASSERT_EQUAL_PTR((void *)0x2000, inst_set_calls[0].inst);
    TEST_ASSERT_EQUAL_INT(PROPCASE_TV2, inst_set_calls[0].id);
    TEST_ASSERT_EQUAL_INT(600, inst_set_calls[0].value);
    TEST_ASSERT_EQUAL_INT(PROPCASE_TV, inst_set_calls[1].id);
    TEST_ASSERT_EQUAL_INT(600, inst_set_calls[1].value);
    TEST_ASSERT_EQUAL_INT(PROPCASE_AV2, inst_set_calls[2].id);
    TEST_ASSERT_EQUAL_INT(300, inst_set_calls[2].value);
    TEST_ASSERT_EQUAL_INT(PROPCASE_AV, inst_set_calls[3].id);
    TEST_ASSERT_EQUAL_INT(300, inst_set_calls[3].value);
    TEST_ASSERT_EQUAL_INT(PROPCASE_SV, inst_set_calls[4].id);
    TEST_ASSERT_EQUAL_INT(768, inst_set_calls[4].value);

    for (i = 0; i < EXPO_COUNT; i++)
        TEST_ASSERT_EQUAL_INT(1, prop_writes[expo_override[i].prop]);
    TEST_ASSERT_EQUAL_INT(600, prop_value[PROPCASE_TV]);
    TEST_ASSERT_EQUAL_INT(300, prop_value[PROPCASE_AV]);
    TEST_ASSERT_EQUAL_INT(768, prop_value[PROPCASE_SV]);

    // Manual lens / no contacts: skip the Av override in EXIF and live properties.
    inst_set_count = 0;
    prop_reset();
    expo_override[EXPO_TV].active = 0;
    expo_override[EXPO_AV].active = 1;
    expo_override[EXPO_AV].value = 300;
    expo_override[EXPO_SV].active = 0;
    mock_av_open = 352;
    mock_av_close = 352;
    fix_exif_overrides(shot);
    TEST_ASSERT_EQUAL_INT(0, inst_set_count);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_AV]);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_AV2]);
    mock_av_open = 352;
    mock_av_close = 480;

    // Low/invalid per-shot property copy pointer: skip everything.
    inst_set_count = 0;
    prop_reset();
    shot[0x1c / 4] = (char *)0x100;
    fix_exif_overrides(shot);
    TEST_ASSERT_EQUAL_INT(0, inst_set_count);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_TV]);

    // Inactive entries produce no writes.
    inst_set_count = 0;
    prop_reset();
    shot[0x1c / 4] = (char *)0x2000;
    for (i = 0; i < EXPO_COUNT; i++)
        expo_override[i].active = 0;
    fix_exif_overrides(shot);
    TEST_ASSERT_EQUAL_INT(0, inst_set_count);
    TEST_ASSERT_EQUAL_INT(0, prop_writes[PROPCASE_TV]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_clamp_av96_to_lens);
    RUN_TEST(test_shutter_apex2us_applies_active_tv_override);
    RUN_TEST(test_expdrv_apply_overrides_clamps_av_and_applies_iso_gain_once);
    RUN_TEST(test_iso_override_to_fixed_mode_and_restore);
    RUN_TEST(test_capt_seq_expo_override_keeps_changes_and_fixes_iso);
    RUN_TEST(test_capt_seq_expo_override_blocks_av_without_lens);
    RUN_TEST(test_capt_seq_raw_hook_blocks_av_without_lens);
    RUN_TEST(test_capt_seq_raw_hook_restores_iso_mode_and_tracks_bracketing);
    RUN_TEST(test_fix_exif_overrides_writes_active_entries);
    return UNITY_END();
}
