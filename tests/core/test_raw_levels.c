// Unit tests for the generic black/white-level dispatch in core/raw.c.

#include "unity.h"

#include "camera_info.h"
#include "raw.h"

#include "../../core/raw.c"

#if !defined(CAM_CALC_BLACK_LEVEL)
#error "test_raw_levels needs CAM_CALC_BLACK_LEVEL"
#endif

static int fake_black_mean;
static int fake_black_levels[4];
static int black_calls;
static int fake_white_level;
static int white_calls;
static int white_black_arg;
static int call_order[8];
static int call_order_len;

static void record_call(int id)
{
    if (call_order_len < (int)(sizeof(call_order) / sizeof(call_order[0])))
        call_order[call_order_len] = id;
    call_order_len++;
}

int camera_black_level(int levels[4])
{
    int i;
    black_calls++;
    record_call(1);
    for (i = 0; i < 4; i++)
        levels[i] = fake_black_levels[i];
    return fake_black_mean;
}

int camera_white_level(int black_level)
{
    white_calls++;
    white_black_arg = black_level;
    record_call(2);
    return fake_white_level;
}

void setUp(void)
{
    memset(&camera_sensor, 0, sizeof(camera_sensor));
    memset(&conf, 0, sizeof(conf));
    fake_black_mean = 2048;
    fake_black_levels[0] = 2021;
    fake_black_levels[1] = 2030;
    fake_black_levels[2] = 2030;
    fake_black_levels[3] = 2022;
    black_calls = 0;
    fake_white_level = 16000;
    white_calls = 0;
    white_black_arg = -1;
    call_order_len = 0;
}

void tearDown(void)
{
}

void test_camera_levels_applied_in_order(void)
{
    int i;

    raw_apply_camera_levels();

    TEST_ASSERT_EQUAL_INT(1, black_calls);
    TEST_ASSERT_EQUAL_INT(fake_black_mean, camera_sensor.black_level);
    for (i = 0; i < 4; i++)
        TEST_ASSERT_EQUAL_INT(fake_black_levels[i], camera_sensor.black_levels[i]);
#if defined(CAM_CALC_WHITE_LEVEL)
    TEST_ASSERT_EQUAL_INT(1, white_calls);
    TEST_ASSERT_EQUAL_INT(fake_black_mean, white_black_arg);
    TEST_ASSERT_EQUAL_INT(fake_white_level, camera_sensor.white_level);
    TEST_ASSERT_EQUAL_INT(2, call_order_len);
    TEST_ASSERT_EQUAL_INT(1, call_order[0]);
    TEST_ASSERT_EQUAL_INT(2, call_order[1]);
#else
    TEST_ASSERT_EQUAL_INT(0, white_calls);
#endif
}

void test_camera_levels_fallback_on_zero_or_negative_mean(void)
{
    int i;
    int pass;

    for (pass = 0; pass < 2; pass++) {
        fake_black_mean = pass == 0 ? 0 : -1;
        camera_sensor.black_level = 123;
        for (i = 0; i < 4; i++)
            camera_sensor.black_levels[i] = 456;
        white_black_arg = -1;
        white_calls = 0;
        black_calls = 0;

        raw_apply_camera_levels();

        TEST_ASSERT_EQUAL_INT(1, black_calls);
        TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, camera_sensor.black_level);
        for (i = 0; i < 4; i++)
            TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, camera_sensor.black_levels[i]);
#if defined(CAM_CALC_WHITE_LEVEL)
        TEST_ASSERT_EQUAL_INT(1, white_calls);
        TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, white_black_arg);
        TEST_ASSERT_EQUAL_INT(fake_white_level, camera_sensor.white_level);
#endif
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_camera_levels_applied_in_order);
    RUN_TEST(test_camera_levels_fallback_on_zero_or_negative_mean);
    return UNITY_END();
}
