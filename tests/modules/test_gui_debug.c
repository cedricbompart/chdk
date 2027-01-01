// Unit tests for the M6 memory-browser readable-range check.

#include "unity.h"

#include "camera_info.h"

#include "../../modules/gui_debug.c"

void setUp(void)
{
    memset(&camera_info, 0, sizeof(camera_info));
    camera_info.minramaddr = 0x1000;
    camera_info.maxramaddr = 0x3fffffff;
    camera_info.rombaseaddr = (int)0xe0000000;
}

void tearDown(void)
{
}

void test_is_readable_ram_and_rom_ranges(void)
{
    TEST_ASSERT_FALSE(is_readable((void *)0));
    TEST_ASSERT_FALSE(is_readable((void *)0x0fff));
    TEST_ASSERT_TRUE(is_readable((void *)0x1000));
    TEST_ASSERT_TRUE(is_readable((void *)0x3fffffff));
    TEST_ASSERT_FALSE(is_readable((void *)0x40000000));
    TEST_ASSERT_FALSE(is_readable((void *)0x80000000));
    TEST_ASSERT_FALSE(is_readable((void *)0xdfffffff));
    TEST_ASSERT_TRUE(is_readable((void *)0xe0000000));
    TEST_ASSERT_TRUE(is_readable((void *)0xfffffffc));
    TEST_ASSERT_FALSE(is_readable((void *)0xfffffffd));
    TEST_ASSERT_FALSE(is_readable((void *)0xffffffff));
}

void test_is_readable_follows_camera_info_bounds(void)
{
    camera_info.minramaddr = 0x2000;
    camera_info.maxramaddr = 0x20000;
    camera_info.rombaseaddr = (int)0xf0000000;

    TEST_ASSERT_FALSE(is_readable((void *)0x1fff));
    TEST_ASSERT_TRUE(is_readable((void *)0x2000));
    TEST_ASSERT_TRUE(is_readable((void *)0x20000));
    TEST_ASSERT_FALSE(is_readable((void *)0x20001));
    TEST_ASSERT_FALSE(is_readable((void *)0xefffffff));
    TEST_ASSERT_TRUE(is_readable((void *)0xf0000000));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_is_readable_ram_and_rom_ranges);
    RUN_TEST(test_is_readable_follows_camera_info_bounds);
    return UNITY_END();
}
