#include "camera.h"
#include "raw.h"

// Canon's per-shot optical black levels, kept in RAM at 0x0015d258 by OrbbenMan.c:
// word 0 = G1, word 1 = R, word 2 = B, word 3 = G2; only the low 16 bits are used.
// The capture firmware updates them for the current shot before the raw hook.
static void canon_black_levels(const unsigned int words[4], int levels[4], int *mean) {
	int r = words[1] & 0xffff;
	int g1 = words[0] & 0xffff;
	int g2 = words[3] & 0xffff;
	int b = words[2] & 0xffff;
	int lo = CAM_BLACK_LEVEL / 2;
	int hi = CAM_WHITE_LEVEL / 4;
	if (r < lo || g1 < lo || g2 < lo || b < lo ||
	    r > hi || g1 > hi || g2 > hi || b > hi) {
		levels[0] = levels[1] = levels[2] = levels[3] = 0;
		*mean = 0;
		return;
	}
	levels[0] = r;
	levels[1] = g1;
	levels[2] = g2;
	levels[3] = b;
	*mean = (r + g1 + g2 + b + 2) / 4;
}

int camera_black_level(int levels[4]) {
	volatile unsigned int *words = (volatile unsigned int *)0x0015d258UL;
	unsigned int raw[4];
	int mean;
	int i;
	for (i = 0; i < 4; i++)
		raw[i] = words[i];
	canon_black_levels(raw, levels, &mean);
	return mean;
}
