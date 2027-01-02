// Unit tests for deterministic M6 platform/main.c helpers.

#include "unity.h"
#include "fff.h"

#include "camera_info.h"
#include "conf.h"
#include "raw.h"
#include "shooting.h"

FAKE_VALUE_FUNC(int, _GetLensCurrentFocalLength);
FAKE_VALUE_FUNC(int, _GetLensWideFocalLength);
FAKE_VALUE_FUNC(int, _GetLensTeleFocalLength);
FAKE_VALUE_FUNC(short *, _get_gain_table, int);

#include "../../../platform/m6/main.c"

static short test_gain_table[80];
static char *mock_lens_name;
static unsigned char mock_lens_len;

degeen_gain_t degeen_gain;

void _get_ef_lens_name(char **name, unsigned char *length)
{
    *name = mock_lens_name;
    *length = mock_lens_len;
}

void setUp(void)
{
    RESET_FAKE(_GetLensCurrentFocalLength);
    RESET_FAKE(_GetLensWideFocalLength);
    RESET_FAKE(_GetLensTeleFocalLength);
    RESET_FAKE(_get_gain_table);

    _GetLensCurrentFocalLength_fake.return_val = 18;
    _GetLensWideFocalLength_fake.return_val = 18;
    _GetLensTeleFocalLength_fake.return_val = 55;
    _get_gain_table_fake.return_val = test_gain_table;

    memset(test_gain_table, 0, sizeof(test_gain_table));
    memset(&degeen_gain, 0, sizeof(degeen_gain));
    degeen_gain.mode = 3;
    degeen_gain.table_used = 7;
    test_gain_table[GAIN_TABLE_STEP_EDGES + 1] = 48;

    mock_lens_name = (char *)"EF-M 18-55mm";
    mock_lens_len = 12;

    memset(&camera_sensor, 0, sizeof(camera_sensor));
    memset(&conf, 0, sizeof(conf));
}

void tearDown(void)
{
}

void test_camera_white_level_bypass_modes(void)
{
    degeen_gain.trim = -96;
    degeen_gain.gain = 0;

    degeen_gain.mode = 1;
    TEST_ASSERT_EQUAL_INT(CAM_WHITE_LEVEL, camera_white_level(511));
    degeen_gain.mode = 2;
    TEST_ASSERT_EQUAL_INT(CAM_WHITE_LEVEL, camera_white_level(511));
    TEST_ASSERT_EQUAL_UINT(0, _get_gain_table_fake.call_count);
}

void test_camera_white_level_low_step_and_normal_step(void)
{
    degeen_gain.trim = 0;

    // Gain above the low-step upper edge: full sensor range.
    degeen_gain.gain = 49;
    TEST_ASSERT_EQUAL_INT(16383, camera_white_level(511));
    TEST_ASSERT_EQUAL_INT(16383, camera_white_level(2048));
    TEST_ASSERT_EQUAL_INT(7, _get_gain_table_fake.arg0_val);

    // At or below the low-step edge the greens clip at 15600 (black 511).
    degeen_gain.gain = 48;
    TEST_ASSERT_EQUAL_INT(15600, camera_white_level(511));
    TEST_ASSERT_EQUAL_INT(15675, camera_white_level(2048));
}

void test_camera_white_level_negative_trim(void)
{
    degeen_gain.gain = 49; // no low-step scaling
    degeen_gain.trim = -96;
    TEST_ASSERT_EQUAL_INT(11734, camera_white_level(511));

    degeen_gain.trim = -32;
    TEST_ASSERT_EQUAL_INT(14819, camera_white_level(2048));

    // Positive trim is ignored (Canon only trims down digitally).
    degeen_gain.trim = 96;
    TEST_ASSERT_EQUAL_INT(16383, camera_white_level(511));

    // Low step and negative trim compose.
    degeen_gain.gain = 48;
    degeen_gain.trim = -96;
    TEST_ASSERT_EQUAL_INT(11180, camera_white_level(511));
    TEST_ASSERT_EQUAL_INT(11684, camera_white_level(2048));

    degeen_gain.trim = -64;
    TEST_ASSERT_EQUAL_INT(12487, camera_white_level(511));
}

void test_zoom_ratio_reporting(void)
{
    _GetLensCurrentFocalLength_fake.return_val = 18;
    _GetLensWideFocalLength_fake.return_val = 18;
    TEST_ASSERT_EQUAL_INT(10, get_zoom_x(0));

    _GetLensCurrentFocalLength_fake.return_val = 55;
    TEST_ASSERT_EQUAL_INT(30, get_zoom_x(0));

    _GetLensWideFocalLength_fake.return_val = 0;
    TEST_ASSERT_EQUAL_INT(10, get_zoom_x(0));

    _GetLensWideFocalLength_fake.return_val = 18;
    _GetLensCurrentFocalLength_fake.return_val = 24;
    TEST_ASSERT_EQUAL_INT(13, get_zoom_x(0));

    _GetLensCurrentFocalLength_fake.return_val = 18;
    TEST_ASSERT_EQUAL_INT(18000, get_focal_length(0));
    TEST_ASSERT_EQUAL_INT(28800, get_effective_focal_length(0));

    // No lens tag (manual lens): focal length is unknown, same as Canon.
    mock_lens_len = 0;
    _GetLensCurrentFocalLength_fake.return_val = 50;
    _GetLensWideFocalLength_fake.return_val = 50;
    TEST_ASSERT_EQUAL_INT(0, get_focal_length(0));
    TEST_ASSERT_EQUAL_INT(0, get_effective_focal_length(0));
    TEST_ASSERT_EQUAL_INT(10, get_zoom_x(0));

    // Empty lens name with a stale length field also counts as no lens tag.
    mock_lens_name = (char *)"";
    mock_lens_len = 12;
    TEST_ASSERT_EQUAL_INT(0, get_focal_length(0));
    TEST_ASSERT_EQUAL_INT(0, get_effective_focal_length(0));
    TEST_ASSERT_EQUAL_INT(10, get_zoom_x(0));

    // Null lens name pointer also counts as no lens tag.
    mock_lens_name = NULL;
    mock_lens_len = 12;
    TEST_ASSERT_EQUAL_INT(0, get_focal_length(0));
    TEST_ASSERT_EQUAL_INT(0, get_effective_focal_length(0));
    TEST_ASSERT_EQUAL_INT(10, get_zoom_x(0));
}

void test_lens_name_copy_and_truncation(void)
{
    char buf[64];

    memset(buf, 'X', sizeof(buf));
    get_lens_name(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("EF-M 18-55mm", buf);

    memset(buf, 'X', sizeof(buf));
    get_lens_name(buf, 8);
    TEST_ASSERT_EQUAL_STRING("EF-M 18", buf);
    TEST_ASSERT_EQUAL_CHAR('\0', buf[7]);
    TEST_ASSERT_EQUAL_CHAR('X', buf[8]);

    mock_lens_len = 0;
    memset(buf, 'X', sizeof(buf));
    get_lens_name(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("", buf);
}

void test_update_dng_lens_info(void)
{
    int i;
    for (i = 0; i < 8; i++)
        camera_sensor.lens_info[i] = -1;
    _GetLensWideFocalLength_fake.return_val = 24;
    _GetLensTeleFocalLength_fake.return_val = 72;

    update_dng_lens_info();

    TEST_ASSERT_EQUAL_INT(24, camera_sensor.lens_info[0]);
    TEST_ASSERT_EQUAL_INT(-1, camera_sensor.lens_info[1]);
    TEST_ASSERT_EQUAL_INT(72, camera_sensor.lens_info[2]);
    TEST_ASSERT_EQUAL_INT(-1, camera_sensor.lens_info[3]);

    // No lens tag (manual lens): Canon reports no lens specification.
    mock_lens_len = 0;
    _GetLensWideFocalLength_fake.return_val = 50;
    _GetLensTeleFocalLength_fake.return_val = 50;
    update_dng_lens_info();
    for (i = 0; i < 8; i++)
        TEST_ASSERT_EQUAL_INT((i & 1) ? 1 : 0, camera_sensor.lens_info[i]);

    // Empty lens name with a stale length field is also no lens tag.
    mock_lens_name = (char *)"";
    mock_lens_len = 12;
    for (i = 0; i < 8; i++)
        camera_sensor.lens_info[i] = -1;
    update_dng_lens_info();
    for (i = 0; i < 8; i++)
        TEST_ASSERT_EQUAL_INT((i & 1) ? 1 : 0, camera_sensor.lens_info[i]);

    // Null lens name pointer is also no lens tag.
    mock_lens_name = NULL;
    mock_lens_len = 12;
    for (i = 0; i < 8; i++)
        camera_sensor.lens_info[i] = -1;
    update_dng_lens_info();
    for (i = 0; i < 8; i++)
        TEST_ASSERT_EQUAL_INT((i & 1) ? 1 : 0, camera_sensor.lens_info[i]);
}

void test_battery_limits(void)
{
    TEST_ASSERT_EQUAL_INT(6600, get_vbatt_min());
    TEST_ASSERT_EQUAL_INT(8336, get_vbatt_max());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_camera_white_level_bypass_modes);
    RUN_TEST(test_camera_white_level_low_step_and_normal_step);
    RUN_TEST(test_camera_white_level_negative_trim);
    RUN_TEST(test_zoom_ratio_reporting);
    RUN_TEST(test_lens_name_copy_and_truncation);
    RUN_TEST(test_update_dng_lens_info);
    RUN_TEST(test_battery_limits);
    return UNITY_END();
}
