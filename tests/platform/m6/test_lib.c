// Unit tests for M6 platform/lib.c deterministic helpers.

#include "unity.h"
#include "fff.h"

#include "platform.h"
#include "lolevel.h"
#include "live_view.h"
#include "lib.h"
#include "camera_info.h"

FAKE_VALUE_FUNC(int, _LEDDrive, int, int);
FAKE_VALUE_FUNC(int, _PostLogicalEventToUI, int, int);
FAKE_VALUE_FUNC(int, _GetVRAMHPixelsSize);
FAKE_VALUE_FUNC(int, _GetVRAMVPixelsSize);
FAKE_VALUE_FUNC(void *, _GetActiveViewportBuffer);
FAKE_VALUE_FUNC(int, _VramTransferLock);
FAKE_VOID_FUNC(_VramTransferUnlock);
FAKE_VOID_FUNC(_transfer_src_overlay, int);

#include "../../../platform/m6/lib.c"

int displaytype;
int active_bitmap_buffer;
void *current_fb_d;
void *viewport_buffers[4];
char jpeg_count_str[] = "100-0001";
char *raw_buffer_table[7];
char *current_raw_addr;

void setUp(void)
{
    RESET_FAKE(_LEDDrive);
    RESET_FAKE(_PostLogicalEventToUI);
    RESET_FAKE(_GetVRAMHPixelsSize);
    RESET_FAKE(_GetVRAMVPixelsSize);
    RESET_FAKE(_GetActiveViewportBuffer);
    RESET_FAKE(_VramTransferLock);
    RESET_FAKE(_VramTransferUnlock);
    RESET_FAKE(_transfer_src_overlay);

    memset(&camera_info, 0, sizeof(camera_info));
    displaytype = 1;
    active_bitmap_buffer = 0;
    current_fb_d = 0;
    memset(viewport_buffers, 0, sizeof(viewport_buffers));
    memset(raw_buffer_table, 0, sizeof(raw_buffer_table));
    current_raw_addr = 0;
    _GetVRAMHPixelsSize_fake.return_val = 1234;
    _GetVRAMVPixelsSize_fake.return_val = 567;
    _GetActiveViewportBuffer_fake.return_val = (void *)0x11223344;
}

void tearDown(void)
{
}

void test_viewport_dims_by_displaytype_in_playback(void)
{
    static const struct {
        int type;
        int stride;
        int width;
        int height;
        int aspect;
    } cases[] = {
        { 0,  640,  640,  480, LV_ASPECT_4_3 },
        { 1,  736,  720,  480, LV_ASPECT_3_2 },
        { 2,  736,  720,  480, LV_ASPECT_3_2 },
        { 3,  640,  640,  480, LV_ASPECT_4_3 },
        { 4,  640,  640,  480, LV_ASPECT_4_3 },
        { 5,  640,  640,  480, LV_ASPECT_4_3 },
        { 6, 1920, 1920, 1080, LV_ASPECT_16_9 },
        { 7, 1920, 1920, 1080, LV_ASPECT_16_9 },
        { 8,  736,  720,  480, LV_ASPECT_3_2 },
        { 9,  736,  720,  480, LV_ASPECT_3_2 },
        {10,  736,  720,  480, LV_ASPECT_3_2 },
        {11, 1024, 1024,  768, LV_ASPECT_4_3 },
        {12,  928,  900,  600, LV_ASPECT_3_2 },
        // Out of range falls back to displaytype 1 (LCD).
        {13,  736,  720,  480, LV_ASPECT_3_2 },
        {-1,  736,  720,  480, LV_ASPECT_3_2 },
    };
    unsigned int i;

    camera_info.state.mode_play = 1;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        displaytype = cases[i].type;
        TEST_ASSERT_EQUAL_INT(cases[i].stride, vid_get_viewport_buffer_width_proper());
        TEST_ASSERT_EQUAL_INT(cases[i].width, vid_get_viewport_width());
        TEST_ASSERT_EQUAL_INT(cases[i].height, vid_get_viewport_height());
        TEST_ASSERT_EQUAL_INT(cases[i].width, vid_get_viewport_fullscreen_width());
        TEST_ASSERT_EQUAL_INT(cases[i].height, vid_get_viewport_fullscreen_height());
        TEST_ASSERT_EQUAL_INT(cases[i].aspect, vid_get_aspect_ratio());
        TEST_ASSERT_EQUAL_INT(cases[i].stride * 2, vid_get_viewport_byte_width());
    }
    TEST_ASSERT_EQUAL_INT(LV_FB_YUV8B, vid_get_viewport_type());
}

void test_viewport_dims_in_record_mode_use_firmware_sizes(void)
{
    camera_info.state.mode_play = 0;
    displaytype = 1;
    TEST_ASSERT_EQUAL_INT(1234, vid_get_viewport_width());
    TEST_ASSERT_EQUAL_INT(567, vid_get_viewport_height());
    TEST_ASSERT_EQUAL_INT(720, vid_get_viewport_fullscreen_width());
    TEST_ASSERT_EQUAL_INT(480, vid_get_viewport_fullscreen_height());
}

void test_bitmap_and_opacity_buffers_follow_active_buffer(void)
{
    active_bitmap_buffer = 0;
    TEST_ASSERT_EQUAL_PTR((void *)0x7FE80000, vid_get_bitmap_fb());
    TEST_ASSERT_EQUAL_PTR((void *)0x7FC40000, vid_get_opacity_active_buffer());

    active_bitmap_buffer = 1;
    TEST_ASSERT_EQUAL_PTR((void *)0x7FD00000, vid_get_bitmap_fb());
    TEST_ASSERT_EQUAL_PTR((void *)0x7FB80000, vid_get_opacity_active_buffer());

    active_bitmap_buffer = 2; // masked to bit 0
    TEST_ASSERT_EQUAL_PTR((void *)0x7FE80000, vid_get_bitmap_fb());
    TEST_ASSERT_EQUAL_PTR((void *)0x7FC40000, vid_get_opacity_active_buffer());
}

void test_raw_image_address_fallback_to_buffer_table(void)
{
    raw_buffer_table[0] = (char *)0x11112222;
    current_raw_addr = 0;
    TEST_ASSERT_EQUAL_PTR((char *)0x11112222, hook_raw_image_addr());

    current_raw_addr = (char *)0x33334444;
    TEST_ASSERT_EQUAL_PTR((char *)0x33334444, hook_raw_image_addr());
}

void test_camera_set_led_mapping_and_inversion(void)
{
    _LEDDrive_fake.return_val = 0;

    camera_set_led(0, 0, 0);
    TEST_ASSERT_EQUAL_UINT(1, _LEDDrive_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0, _LEDDrive_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(1, _LEDDrive_fake.arg1_val);

    camera_set_led(0, 1, 0);
    TEST_ASSERT_EQUAL_UINT(2, _LEDDrive_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0, _LEDDrive_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(0, _LEDDrive_fake.arg1_val);

    camera_set_led(1, 0, 0);
    TEST_ASSERT_EQUAL_UINT(3, _LEDDrive_fake.call_count);
    TEST_ASSERT_EQUAL_INT(4, _LEDDrive_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(1, _LEDDrive_fake.arg1_val);

    camera_set_led(1, 3, 0);
    TEST_ASSERT_EQUAL_UINT(4, _LEDDrive_fake.call_count);
    TEST_ASSERT_EQUAL_INT(4, _LEDDrive_fake.arg0_val);
    TEST_ASSERT_EQUAL_INT(3, _LEDDrive_fake.arg1_val);
}

void test_flash_params_count(void)
{
    TEST_ASSERT_EQUAL_INT(0x113, get_flash_params_count());
}

void test_jogdial_button_events(void)
{
    JogDial_CW();
    TEST_ASSERT_EQUAL_UINT(3, _PostLogicalEventToUI_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0x1134, _PostLogicalEventToUI_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_INT(0x08b3, _PostLogicalEventToUI_fake.arg0_history[1]);
    TEST_ASSERT_EQUAL_INT(0x1135, _PostLogicalEventToUI_fake.arg0_history[2]);
    TEST_ASSERT_EQUAL_INT(1, _PostLogicalEventToUI_fake.arg1_history[0]);
    TEST_ASSERT_EQUAL_INT(1, _PostLogicalEventToUI_fake.arg1_history[2]);

    RESET_FAKE(_PostLogicalEventToUI);
    JogDial_CCW();
    TEST_ASSERT_EQUAL_UINT(3, _PostLogicalEventToUI_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0x1134, _PostLogicalEventToUI_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_INT(0x08b4, _PostLogicalEventToUI_fake.arg0_history[1]);
    TEST_ASSERT_EQUAL_INT(0x1135, _PostLogicalEventToUI_fake.arg0_history[2]);
}

void test_vid_bitmap_refresh_lock_handling(void)
{
    active_bitmap_buffer = 1;

    _VramTransferLock_fake.return_val = 1;
    vid_bitmap_refresh();
    TEST_ASSERT_EQUAL_UINT(1, _VramTransferLock_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0, _transfer_src_overlay_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0, _VramTransferUnlock_fake.call_count);

    RESET_FAKE(_VramTransferLock);
    RESET_FAKE(_transfer_src_overlay);
    RESET_FAKE(_VramTransferUnlock);
    _VramTransferLock_fake.return_val = 0;

    vid_bitmap_refresh();
    TEST_ASSERT_EQUAL_UINT(1, _transfer_src_overlay_fake.call_count);
    TEST_ASSERT_EQUAL_INT(1, _transfer_src_overlay_fake.arg0_val);
    TEST_ASSERT_EQUAL_UINT(1, _VramTransferUnlock_fake.call_count);
}

void test_misc_viewport_and_jpeg_helpers(void)
{
    current_fb_d = (void *)0x55556666;
    viewport_buffers[0] = (void *)0x77778888;

    TEST_ASSERT_EQUAL_PTR((void *)0x55556666, vid_get_viewport_fb_d());
    TEST_ASSERT_EQUAL_PTR((void *)0x77778888, vid_get_viewport_fb());
    TEST_ASSERT_EQUAL_PTR((void *)0x11223344, vid_get_viewport_live_fb());
    TEST_ASSERT_EQUAL_STRING("100-0001", camera_jpeg_count_str());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_viewport_dims_by_displaytype_in_playback);
    RUN_TEST(test_viewport_dims_in_record_mode_use_firmware_sizes);
    RUN_TEST(test_bitmap_and_opacity_buffers_follow_active_buffer);
    RUN_TEST(test_raw_image_address_fallback_to_buffer_table);
    RUN_TEST(test_camera_set_led_mapping_and_inversion);
    RUN_TEST(test_flash_params_count);
    RUN_TEST(test_jogdial_button_events);
    RUN_TEST(test_vid_bitmap_refresh_lock_handling);
    RUN_TEST(test_misc_viewport_and_jpeg_helpers);
    return UNITY_END();
}
