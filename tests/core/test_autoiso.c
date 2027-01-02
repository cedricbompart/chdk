// Unit tests for CHDK Auto ISO focal-length handling in core/autoiso.c.

#include "unity.h"
#include "camera_info.h"
#include "conf.h"
#include "shooting.h"

#include "../../core/autoiso.c"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_focal_min_shutter_uses_focal_length(void)
{
    // Values are in 1/s, using the default user factor 5 and IS factor 2.
    TEST_ASSERT_EQUAL_INT(45, autoiso_focal_min_shutter(18000, 5, 2));
    TEST_ASSERT_EQUAL_INT(125, autoiso_focal_min_shutter(50000, 5, 2));
    TEST_ASSERT_EQUAL_INT(250, autoiso_focal_min_shutter(100000, 5, 2));
}

void test_focal_min_shutter_unknown_focal_skips(void)
{
    TEST_ASSERT_EQUAL_INT(0, autoiso_focal_min_shutter(0, 5, 2));
    TEST_ASSERT_EQUAL_INT(0, autoiso_focal_min_shutter(-1000, 5, 2));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_focal_min_shutter_uses_focal_length);
    RUN_TEST(test_focal_min_shutter_unknown_focal_skips);
    return UNITY_END();
}
