// M6 platform-specific weak globals and stubs for host-executed unit tests.
// Strong definitions in a test or in production platform/m6 sources take precedence.

#include "camera.h"
#include "raw.h"
#include "shooting.h"

// platform/m6/main.c normally provides the per-shot white level from Canon's gain trim.
__attribute__((weak)) int camera_white_level(int black_level)
{
    (void)black_level;
    return CAM_WHITE_LEVEL;
}

// platform/m6/black_level.c normally provides Canon's per-shot black levels.
__attribute__((weak)) int camera_black_level(int levels[4])
{
    int i;
    for (i = 0; i < 4; i++)
        levels[i] = CAM_BLACK_LEVEL;
    return CAM_BLACK_LEVEL;
}

// platform/m6/main.c normally provides this.
__attribute__((weak)) const int zoom_points = 1;
