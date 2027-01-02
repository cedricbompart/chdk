#include "camera.h"
#include "raw.h"

int camera_black_level(int levels[4])
{
	int v1 = get_raw_pixel(4, 4);
	int v2 = get_raw_pixel(4, 5);
	int v3 = get_raw_pixel(5, 4);
	int v4 = get_raw_pixel(5, 5);
	int mean = (v1 + v2 + v3 + v4) / 4;
	int value = mean > CAM_BLACK_LEVEL * 2 ? mean : CAM_BLACK_LEVEL;
	int i;
	for (i = 0; i < 4; i++)
		levels[i] = value;
	return value;
}
