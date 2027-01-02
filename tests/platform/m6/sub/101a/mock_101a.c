// M6 firmware 1.01A (GM1.01A) weak firmware stubs for unit tests.
// These stand in for symbols normally resolved through stubs_entry/stubs_min.

#include "main.h"

__attribute__((weak)) int _GetLensCurrentFocalLength(void)
{
    return 18;
}

__attribute__((weak)) int _GetLensWideFocalLength(void)
{
    return 18;
}

__attribute__((weak)) int _GetLensTeleFocalLength(void)
{
    return 55;
}

__attribute__((weak)) void _get_ef_lens_name(char **name, unsigned char *length)
{
    static char lens_name[] = "EF-M 18-55mm";
    if (name)
        *name = lens_name;
    if (length)
        *length = sizeof(lens_name) - 1;
}

__attribute__((weak)) short *_get_gain_table(int index)
{
    // M6 gain table step-0 upper edge at short index 0x7e / 2 + 1 = 64 is 48.
    static short table[80] = { [64] = 48 };
    (void)index;
    return table;
}

// stubs_min.S maps degeen_gain to a firmware address; tests use a small
// aligned placeholder so platform code that references it can be linked.
__attribute__((weak)) degeen_gain_t degeen_gain;

// Linker symbols referenced by platform/m6/main.c startup().
__attribute__((weak)) long link_bss_start;
__attribute__((weak)) long link_bss_end;

__attribute__((weak)) void boot(void)
{
}
