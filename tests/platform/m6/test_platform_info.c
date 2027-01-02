// M6-specific checks on the static camera_sensor / camera_info tables.

#include "unity.h"

#include "camera_info.h"

#include "../../../core/camera_info.c"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_m6_sensor_geometry_and_defaults(void)
{
    TEST_ASSERT_EQUAL_INT(14, camera_sensor.bits_per_pixel);
    TEST_ASSERT_EQUAL_INT(511, camera_sensor.black_level);
    TEST_ASSERT_EQUAL_INT(511, camera_sensor.black_levels[0]);
    TEST_ASSERT_EQUAL_INT(511, camera_sensor.black_levels[1]);
    TEST_ASSERT_EQUAL_INT(511, camera_sensor.black_levels[2]);
    TEST_ASSERT_EQUAL_INT(511, camera_sensor.black_levels[3]);
    TEST_ASSERT_EQUAL_INT(16383, camera_sensor.white_level);
    TEST_ASSERT_EQUAL_UINT(6288, camera_sensor.raw_rowpix);
    TEST_ASSERT_EQUAL_UINT(4056, camera_sensor.raw_rows);
    TEST_ASSERT_EQUAL_UINT(11004, camera_sensor.raw_rowlen);
    TEST_ASSERT_EQUAL_UINT(44632224, camera_sensor.raw_size);
    TEST_ASSERT_EQUAL_INT(12, camera_sensor.jpeg.x);
    TEST_ASSERT_EQUAL_INT(12, camera_sensor.jpeg.y);
    TEST_ASSERT_EQUAL_INT(6000, camera_sensor.jpeg.width);
    TEST_ASSERT_EQUAL_INT(4000, camera_sensor.jpeg.height);
    TEST_ASSERT_EQUAL_INT(36, camera_sensor.active_area.y1);
    TEST_ASSERT_EQUAL_INT(264, camera_sensor.active_area.x1);
    TEST_ASSERT_EQUAL_INT(4056, camera_sensor.active_area.y2);
    TEST_ASSERT_EQUAL_INT(6288, camera_sensor.active_area.x2);
    TEST_ASSERT_EQUAL_INT(0x02010100, camera_sensor.cfa_pattern);
    TEST_ASSERT_EQUAL_INT(0, camera_sensor.cfa_offsets[CFA_R][0]);
    TEST_ASSERT_EQUAL_INT(0, camera_sensor.cfa_offsets[CFA_R][1]);
    TEST_ASSERT_EQUAL_INT(1, camera_sensor.cfa_offsets[CFA_G1][0]);
    TEST_ASSERT_EQUAL_INT(0, camera_sensor.cfa_offsets[CFA_G1][1]);
    TEST_ASSERT_EQUAL_INT(0, camera_sensor.cfa_offsets[CFA_G2][0]);
    TEST_ASSERT_EQUAL_INT(1, camera_sensor.cfa_offsets[CFA_G2][1]);
    TEST_ASSERT_EQUAL_INT(1, camera_sensor.cfa_offsets[CFA_B][0]);
    TEST_ASSERT_EQUAL_INT(1, camera_sensor.cfa_offsets[CFA_B][1]);
}

void test_m6_camera_info_bounds_and_props(void)
{
    TEST_ASSERT_EQUAL_INT(0xe0000000, camera_info.rombaseaddr);
    TEST_ASSERT_EQUAL_INT(0x3fffffff, camera_info.maxramaddr);
    TEST_ASSERT_EQUAL_INT(0x1000, camera_info.minramaddr);
    TEST_ASSERT_EQUAL_INT(3, camera_info.params.camera_name);
    TEST_ASSERT_EQUAL_INT(11, camera_info.props.propset);
    TEST_ASSERT_EQUAL_INT(284, camera_info.props.wb_adj);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_m6_sensor_geometry_and_defaults);
    RUN_TEST(test_m6_camera_info_bounds_and_props);
    return UNITY_END();
}
