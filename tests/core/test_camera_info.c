// Unit tests for static camera_sensor / camera_info initialisation.

#include "unity.h"
#include "camera_info.h"

#include "../../core/camera_info.c"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_camera_sensor_initial_levels_and_geometry(void)
{
    TEST_ASSERT_EQUAL_INT(CAM_SENSOR_BITS_PER_PIXEL, camera_sensor.bits_per_pixel);
    TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, camera_sensor.black_level);
    TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, camera_sensor.black_levels[0]);
    TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, camera_sensor.black_levels[1]);
    TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, camera_sensor.black_levels[2]);
    TEST_ASSERT_EQUAL_INT(CAM_BLACK_LEVEL, camera_sensor.black_levels[3]);
    TEST_ASSERT_EQUAL_INT(CAM_WHITE_LEVEL, camera_sensor.white_level);
    TEST_ASSERT_EQUAL_UINT(CAM_RAW_ROWS, camera_sensor.raw_rows);
    TEST_ASSERT_EQUAL_UINT(CAM_RAW_ROWPIX, camera_sensor.raw_rowpix);
    TEST_ASSERT_EQUAL_UINT((CAM_RAW_ROWPIX * CAM_SENSOR_BITS_PER_PIXEL) / 8,
                           camera_sensor.raw_rowlen);
    TEST_ASSERT_EQUAL_UINT(CAM_RAW_ROWS * camera_sensor.raw_rowlen,
                           camera_sensor.raw_size);
    TEST_ASSERT_EQUAL_INT(CAM_ACTIVE_AREA_Y1, camera_sensor.active_area.y1);
    TEST_ASSERT_EQUAL_INT(CAM_ACTIVE_AREA_X1, camera_sensor.active_area.x1);
    TEST_ASSERT_EQUAL_INT(CAM_ACTIVE_AREA_Y2, camera_sensor.active_area.y2);
    TEST_ASSERT_EQUAL_INT(CAM_ACTIVE_AREA_X2, camera_sensor.active_area.x2);
}

void test_camera_info_address_bounds(void)
{
    TEST_ASSERT_EQUAL_INT(ROMBASEADDR, camera_info.rombaseaddr);
    TEST_ASSERT_EQUAL_INT(MAXRAMADDR, camera_info.maxramaddr);
    TEST_ASSERT_EQUAL_INT(MINRAMADDR, camera_info.minramaddr);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_camera_sensor_initial_levels_and_geometry);
    RUN_TEST(test_camera_info_address_bounds);
    return UNITY_END();
}
