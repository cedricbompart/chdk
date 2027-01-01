#include "platform.h"
#include "lolevel.h"
#include "live_view.h"

#include "lib.h"

// fixed in BmpDDev.c: buffers 0x7fe80000/0x7fd00000 (@0xe0110abe), opacity 0x7fc40000 if the buffer is 0x7fe80000,
// else 0x7fb80000 (@0xe0110996). The firmware's runtime pointer pair (finsig bitmap_buffer 0xc6fc) is IGNOREd in stubs_min.S
char *bitmap_buffer[2] = { (char*) 0x7FE80000, (char*) 0x7FD00000 };
void *opacity_buffer[2] = { (void*) 0x7FC40000, (void*) 0x7FB80000 };

int display_needs_refresh = 0;

unsigned char* chdk_rgba = NULL;

int bm_h = CB_H;

void shutdown_soft() {
	// find_levent -full PRIMARY.BIN 0xe0000000 | grep -i PowerLever
	_PostLogicalEventForNotPowerType(0x1014, 2); // PowerLeverOff
}

void shutdown() {
	shutdown_soft();
	while (1)
		;
}

/**
 * @header debug_led.h
 */
void debug_led(int state) {
	volatile long *p = (void*) LED;
	*p = ((state) ? 0x024d0002 : 0x024c0003);
}

/**
 * Power Led = first entry in table (led 0).
 * AF Assist Lamp = second entry in table (led 1).
 *
 * @header debug_led.h
 */
void camera_set_led(int led, int state, __attribute__ ((unused))int bright) {
	static char led_table[2] = { 0, 4 };
	_LEDDrive(led_table[led % sizeof(led_table)], state <= 1 ? !state : state);
}

/**
 * @header keyboard.h
 */
void JogDial_CW(void) {
	_PostLogicalEventToUI(0x1134, 1); // ActiveEDial
	_PostLogicalEventToUI(0x8b3, 1);  // RotateEDialRight
	_PostLogicalEventToUI(0x1135, 1); // InactiveEDial
}

/**
 * @header keyboard.h
 */
void JogDial_CCW(void) {
	_PostLogicalEventToUI(0x1134, 1); // ActiveEDial
	_PostLogicalEventToUI(0x8b4, 1);  // RotateEDialLeft
	_PostLogicalEventToUI(0x1135, 1); // InactiveEDial
}

/**
 * @header properties.h
 */
int get_flash_params_count(void) {
	return 0x113; // see j_PTM_BackupUIProperty_FW
}

/**
 * @header raw_buffer.h
 */
char* hook_raw_image_addr() {
	if (current_raw_addr) {
		return current_raw_addr;
	}
	// before the first shot (benchmark): Canon's first raw buffer
	extern char *raw_buffer_table[];
	return raw_buffer_table[0];
}

/**
 * @header viewport.h
 */
void vid_bitmap_refresh() {
	// as the firmware does in VramTransferManager.c (@0xe035db30): take the VRAM transfer lock around
	// transfer_src_overlay, which does not lock by itself; skip if the transfer manager is not initialised
	extern int _VramTransferLock(void);
	extern void _VramTransferUnlock(void);
	if (_VramTransferLock() & 1) {
		return;
	}
	_transfer_src_overlay(active_bitmap_buffer & 1);
	_VramTransferUnlock();
}

/**
 * @header viewport.h
 */
void* vid_get_viewport_live_fb() {
	return _GetActiveViewportBuffer();
}

/**
 * @header viewport.h
 */
void* vid_get_bitmap_fb() {
	// for live view send YUV instead of RGBA
	return bitmap_buffer[active_bitmap_buffer & 1];
}

/**
 * @header viewport.h
 */
void* vid_get_viewport_fb_d() {
	return current_fb_d;
}

/**
 * @header viewport.h
 */
void* vid_get_viewport_fb() {
	return viewport_buffers[0];
}

// Live view size for each displaytype, as set by the firmware display setup
// (ImgDDev.c, 0xe00c0b9c): 6/7 HDMI, 11 EVF, 1/2/8/9/10 LCD
typedef struct {
	short stride, width, height, aspect;
} vp_dims_t;

static const vp_dims_t vp_dims_tab[] = {
	{  640,  640, 480, LV_ASPECT_4_3  }, // 0
	{  736,  720, 480, LV_ASPECT_3_2  }, // 1
	{  736,  720, 480, LV_ASPECT_3_2  }, // 2
	{  640,  640, 480, LV_ASPECT_4_3  }, // 3
	{  640,  640, 480, LV_ASPECT_4_3  }, // 4
	{  640,  640, 480, LV_ASPECT_4_3  }, // 5
	{ 1920, 1920, 1080, LV_ASPECT_16_9 }, // 6
	{ 1920, 1920, 1080, LV_ASPECT_16_9 }, // 7
	{  736,  720, 480, LV_ASPECT_3_2  }, // 8
	{  736,  720, 480, LV_ASPECT_3_2  }, // 9
	{  736,  720, 480, LV_ASPECT_3_2  }, // 10
	{ 1024, 1024, 768, LV_ASPECT_4_3  }, // 11
	{  928,  900, 600, LV_ASPECT_3_2  }, // 12
};

static const vp_dims_t *viewport_dims() {
	unsigned int t = (unsigned int)displaytype;
	if (t >= sizeof(vp_dims_tab) / sizeof(vp_dims_tab[0])) {
		t = 1;
	}
	return &vp_dims_tab[t];
}

/**
 * @header viewport.h
 */
int vid_get_viewport_width() {
	if (camera_info.state.mode_play) {
		return viewport_dims()->width;
	}
	return _GetVRAMHPixelsSize();
}

/**
 * @header viewport.h
 */
int vid_get_viewport_byte_width() {
	// UYVY, 2 bytes per pixel
	return vid_get_viewport_buffer_width_proper() * 2;
}

/**
 * @header viewport.h
 */
long vid_get_viewport_height() {
	if (camera_info.state.mode_play) {
		return viewport_dims()->height;
	}
	return _GetVRAMVPixelsSize();
}

/**
 * @header viewport.h
 */
void* vid_get_opacity_active_buffer() {
	return opacity_buffer[active_bitmap_buffer & 1];
}

/**
 * @header viewport.h
 */
int vid_get_viewport_display_xoffset_proper() {
	return vid_get_viewport_display_xoffset();
}

/**
 * @header viewport.h
 */
int vid_get_viewport_display_yoffset_proper() {
	return vid_get_viewport_display_yoffset();
}

/**
 * @header viewport.h
 */
int vid_get_viewport_fullscreen_width() {
	return viewport_dims()->width;
}

/**
 * @header viewport.h
 */
int vid_get_viewport_fullscreen_height() {
	return viewport_dims()->height;
}

/**
 * @header viewport.h
 */
int vid_get_viewport_buffer_width_proper() {
	return viewport_dims()->stride;
}

/**
 * @header viewport.h
 */
int vid_get_viewport_type() {
	return LV_FB_YUV8B;
}

/**
 * @header viewport.h
 */
int vid_get_aspect_ratio() {
	return viewport_dims()->aspect;
}

/**
 * @header sd_card.h
 */
char* camera_jpeg_count_str() {
	return jpeg_count_str;
}

/**
 * @header gui_draw.c
 */
void vid_bitmap_erase() {
	extern void _bzero(unsigned char *s, int n);
	_bzero(chdk_rgba, CB_W * bm_h * 4);
}
