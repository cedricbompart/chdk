// Shared CHDK globals and weak fallbacks for host-executed unit tests.
// Tests may override any weak definition with a strong FFF fake or a real source file.

#include "fff.h"

#include "camera_info.h"
#include "conf.h"
#include "raw.h"
#include "file_counter.h"
#include "gui.h"

DEFINE_FFF_GLOBALS;

__attribute__((weak)) _cam_info camera_info;
__attribute__((weak)) _cam_sensor camera_sensor;
__attribute__((weak)) _cam_screen camera_screen;
__attribute__((weak)) Conf conf;

__attribute__((weak)) long get_target_file_num(void)
{
    return 0;
}

__attribute__((weak)) char *get_playback_image_number(void)
{
    return 0;
}

__attribute__((weak)) void gui_set_need_restore(void)
{
}

__attribute__((weak)) unsigned short get_raw_pixel(unsigned int x, unsigned int y)
{
    (void)x;
    (void)y;
    return 0;
}

// CHDK's direct-filesystem mkdir wrapper is not part of bare-metal rdimon.
__attribute__((weak)) long mkdir(const char *path)
{
    (void)path;
    return -1;
}

// Linker --wrap=free hook so tests can check that a path really frees memory.
int mock_free_calls;
void *mock_last_freed;
extern void __real_free(void *ptr);

void __wrap_free(void *ptr)
{
    mock_free_calls++;
    mock_last_freed = ptr;
    __real_free(ptr);
}
