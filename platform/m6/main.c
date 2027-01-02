#include "lolevel.h"
#include "platform.h"
#include "core.h"
#include "keyboard.h"
#include "camera_info.h"
#include "shooting.h"
#include "raw.h"
#include "math.h"

#include "main.h"

const int zoom_points = 1; // used usb_module

void startup(int core) {
	if (!core) { // core 0 only
		long *bss = &link_bss_start;
		// sanity check
		if ((long) &link_bss_end > (MEMISOSTART + MEMISOSIZE)) {
			while (1)
				;
		}
		// initialize .bss segment
		while (bss < &link_bss_end)
			*bss++ = 0;
	}
	boot();
}

// Canon leaves the lens name empty when no lens type is reported (lens without contacts).
// The name is not NUL-terminated and its length field can be stale, so check the first byte.
static int lens_tag_present(void) {
	char *name = 0;
	unsigned char len = 0;
	_get_ef_lens_name(&name, &len);
	return name && len > 0 && name[0] != 0;
}

/**
 * @header shooting.h
 */
int get_effective_focal_length(__attribute__ ((unused))int zp) {
	return lens_tag_present() ? _GetLensCurrentFocalLength() * 1600 : 0;
}

/**
 * @header shooting.h
 */
int get_focal_length(__attribute__ ((unused))int zp) {
	return lens_tag_present() ? _GetLensCurrentFocalLength() * 1000 : 0;
}

/**
 * @header shooting.h
 */
int get_zoom_x(__attribute__ ((unused))int zp) {
	// ratio x10; wide is 0 without a lens
	int wide;
	if (!lens_tag_present())
		return 10;
	wide = _GetLensWideFocalLength();
	return wide ? _GetLensCurrentFocalLength() * 10 / wide : 10;
}

/**
 * @header shooting.h
 */
void get_lens_name(char *buf, int size) {
	char *name;
	unsigned char len;
	_get_ef_lens_name(&name, &len);
	if (len >= size)
		len = size - 1;
	memcpy(buf, name, len);
	buf[len] = 0;
}

// DNG LensInfo focal range (mm) from the fitted lens; the f-numbers stay 0/1 (unknown), as in
// Canon's LensSpecification. 0 without a lens or with a lens without contacts.
void update_dng_lens_info(void) {
	static const int no_lens_info[8] = CAM_DNG_LENS_INFO;
	if (!lens_tag_present()) {
		memcpy(camera_sensor.lens_info, no_lens_info, sizeof(no_lens_info));
		return;
	}
	camera_sensor.lens_info[0] = _GetLensWideFocalLength();
	camera_sensor.lens_info[2] = _GetLensTeleFocalLength();
}

// Canon's digital gain unit: the trim is +/-96 at half a stop from a sensor step (gain +/-48 Sv96)
#define DEGEEN_PER_STOP         192

// Shorts into a gain table: the upper gain edge of each sensor step (CMOSGain.c 0xe0129dd8)
#define GAIN_TABLE_STEP_EDGES   (0x7e / 2)

// The two lowest sensor steps (ISO 100-250) clip the greens early. The level is
// RawTherapee's (rtengine/camconst.json, "Canon EOS M5", "Canon EOS M6": 15600 at
// ISO 100, 125, 200, 250, black 511); Canon gives no value for it.
#define LOW_STEP_WHITE          15600
#define LOW_STEP_BLACK          511

// DNG WhiteLevel for the shot: lower where Canon trims the gain down digitally (to 0.78
// at ISO 1250), and at the two lowest sensor steps for the greens.
int camera_white_level(int black_level) {
	double range = CAM_WHITE_LEVEL - black_level;
	if (degeen_gain.mode == 1 || degeen_gain.mode == 2)
		return CAM_WHITE_LEVEL;
	if (degeen_gain.trim < 0)
		range *= pow(2, (double)degeen_gain.trim / DEGEEN_PER_STOP);
	if (degeen_gain.gain <= _get_gain_table(degeen_gain.table_used)[GAIN_TABLE_STEP_EDGES + 1])
		range = range * (LOW_STEP_WHITE - LOW_STEP_BLACK) / (CAM_WHITE_LEVEL - LOW_STEP_BLACK);
	return black_level + (int)range;
}

/**
 * @header battery.h
 */
long get_vbatt_min() {
	return 2 * 3300;
}

/**
 * @header battery.h
 */
long get_vbatt_max() {
	return 2 * 4168;  // 4168 original battery just charged ASM1989
}
