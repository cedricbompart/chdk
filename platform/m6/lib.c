#include "platform.h"
#include "lolevel.h"
#include "live_view.h"

#include "lib.h"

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
	*p = ((state) ? 0x4d0002 : 0x4c0003);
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
	_PostLogicalEventToUI(0x872, 1); // RotateJogDialRight
}

/**
 * @header keyboard.h
 */
void JogDial_CCW(void) {
	_PostLogicalEventToUI(0x873, 1); // RotateJogDialLeft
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
	return (char*) 0x48c57740; // TODO
}

// Run SetCurrentCaptureModeType_FW (0xe0369f1f) in the CtrlSrv task instead of the caller's task (the kbd task,
// which replaces PhySw). Called from there, set_capture_mode hung inside the firmware mode change (ModChgPre)
// when a change came while the previous one was still being finished; CtrlSrv then stopped and its message pool
// ran out (ASSERT CtrlSrv.c 1104), or the LiveImage.c pool did (data abort in SsgPeriodTask). CtrlSrv runs the
// firmware's own mode change steps, so a request queued there runs after the steps already queued.
// 0xe035fe9e(func, arg) posts {2, func, arg} to CtrlSrv (as EdetSBJTask does @0xe0417012); task_CtrlSrv
// (0xe035f893) calls func(arg) @0xe035f8b6.
// This makes set_capture_mode asynchronous: it returns before the mode has changed, and a request
// made while a change is in progress is dropped.
// The setter starts the change itself (0xe036905e -> 0xe03687f6 sets [0xca44+0x1c]) when the UI is in rec,
// and the CptMod:SepEvnt handler (0xe03696f0) clears it at the end. The UI drops shutter events sent
// meanwhile, so kbd.c holds CHDK presses while capture_mode_busy().
static volatile unsigned capmode_posted, capmode_done;  // written only by the kbd task / CtrlSrv

static void set_capture_mode_ctrlsrv(int mode) {
    ((void (*)(int))0xe0369f1f)(mode);
    capmode_done++;
}

void _SetCurrentCaptureModeType(int mode) {
    capmode_posted++;
    ((void (*)(void *, int))0xe035fe9f)((void *)set_capture_mode_ctrlsrv, mode);
}

// a requested capture mode change is queued or in progress; getter 0xe0369561 returns [0xca44+0x1c]
int capture_mode_busy(void) {
    return capmode_posted != capmode_done || ((int (*)(void))0xe0369561)();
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
