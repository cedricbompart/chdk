#include "lolevel.h"
#include "platform.h"
#include "core.h"
#include "keyboard.h"
#include "camera_info.h"
#include "shooting.h"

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

/**
 * @header shooting.h
 */
int get_effective_focal_length(__attribute__ ((unused))int zp) {
	return _GetLensCurrentFocalLength() * 1600;
}

/**
 * @header shooting.h
 */
int get_focal_length(__attribute__ ((unused))int zp) {
	return _GetLensCurrentFocalLength() * 1000;
}

/**
 * @header shooting.h
 */
int get_zoom_x(__attribute__ ((unused))int zp) {
	// ratio x10; wide is 0 without a lens
	int wide = _GetLensWideFocalLength();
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
	camera_sensor.lens_info[0] = _GetLensWideFocalLength();
	camera_sensor.lens_info[2] = _GetLensTeleFocalLength();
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
