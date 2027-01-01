// Unit tests for the M6 capture-mode request busy state.

#include "unity.h"

#include "platform.h"
#include "camera_info.h"
#include "conf.h"
#include "shooting.h"

#include "../../../platform/m6/shooting.c"

static void (*posted_func)(int);
static int posted_arg;
static int post_count;
static int fw_mode;
static int fw_calls;
static int changing;

void _PostCallToCtrlSrv(void (*func)(int), int arg)
{
    posted_func = func;
    posted_arg = arg;
    post_count++;
}

void _SetCurrentCaptureModeType_FW(int mode)
{
    fw_mode = mode;
    fw_calls++;
}

int _IsCaptureModeChanging(void)
{
    return changing;
}

void setUp(void)
{
    capmode_posted = 0;
    capmode_done = 0;
    posted_func = 0;
    posted_arg = 0;
    post_count = 0;
    fw_mode = 0;
    fw_calls = 0;
    changing = 0;
}

void tearDown(void)
{
}

void test_set_capture_mode_posts_to_ctrlsrv_and_done_clears_busy(void)
{
    TEST_ASSERT_EQUAL_INT(0, capture_mode_busy());

    _SetCurrentCaptureModeType(32773);
    TEST_ASSERT_EQUAL_INT(1, post_count);
    TEST_ASSERT_NOT_NULL(posted_func);
    TEST_ASSERT_EQUAL_INT(32773, posted_arg);
    TEST_ASSERT_EQUAL_INT(0, fw_calls);
    TEST_ASSERT_EQUAL_INT(1, capture_mode_busy());

    posted_func(posted_arg);
    TEST_ASSERT_EQUAL_INT(1, fw_calls);
    TEST_ASSERT_EQUAL_INT(32773, fw_mode);
    TEST_ASSERT_EQUAL_INT(0, capture_mode_busy());

    _SetCurrentCaptureModeType(32770);
    TEST_ASSERT_EQUAL_INT(2, post_count);
    TEST_ASSERT_EQUAL_INT(1, capture_mode_busy());
    posted_func(posted_arg);
    TEST_ASSERT_EQUAL_INT(32770, fw_mode);
    TEST_ASSERT_EQUAL_INT(0, capture_mode_busy());
}

void test_capture_mode_busy_also_tracks_firmware_changing_flag(void)
{
    changing = 1;
    TEST_ASSERT_EQUAL_INT(1, capture_mode_busy());
    changing = 0;
    TEST_ASSERT_EQUAL_INT(0, capture_mode_busy());

    changing = 1;
    _SetCurrentCaptureModeType(32771);
    TEST_ASSERT_EQUAL_INT(1, capture_mode_busy());
    posted_func(posted_arg);
    TEST_ASSERT_EQUAL_INT(1, capture_mode_busy());
    changing = 0;
    TEST_ASSERT_EQUAL_INT(0, capture_mode_busy());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_set_capture_mode_posts_to_ctrlsrv_and_done_clears_busy);
    RUN_TEST(test_capture_mode_busy_also_tracks_firmware_changing_flag);
    return UNITY_END();
}
