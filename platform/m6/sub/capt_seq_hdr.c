#include "lolevel.h"
#include "platform.h"
#include "core.h"

#define USE_STUBS_NRFLAG 1
#define NR_AUTO (-1)

#include "../../../generic/capt_seq.c"

// Tv, Av and ISO overrides: the C side of the hooks below, see the overview at its top
#include "../expo_override.c"

char *current_raw_addr;

// called from the main capture function (sub_e004d9da_my) just before the raw hook
// shot = shot info; sub_e00520dc stores the CaptMemMan buffer address of the shot at +0x40 (@0xe005211a)
// also puts CHDK exposure overrides into the EXIF copy of this shot (fix_exif_overrides)
void capt_seq_raw_addr_init(char **shot)
{
    if ((unsigned)shot < 0x1000) {
        current_raw_addr = NULL;
        return;
    }
    current_raw_addr = *(shot + 0x40/4);
    fix_exif_overrides(shot);
}

void clear_current_raw_addr(void)
{
    current_raw_addr = NULL;
}

// Hooks called from the copied firmware code (code_gen.txt) where r0-r3, ip and lr still hold live
// values: save every register around the C body.

// main capture function: CHDK raw hook
void __attribute__((naked,noinline)) capt_seq_raw_hook(void)
{
    asm volatile(
        "    push.w  {r0-r12,lr}\n"
        "    bl      capt_seq_raw_hook_c\n"
        "    pop.w   {r0-r12,pc}\n"
    );
}

// capt_seq_task, shot start: CHDK exposure override
void __attribute__((naked,noinline)) capt_seq_expo_override(void)
{
    asm volatile(
        "    push.w  {r0-r12,lr}\n"
        "    bl      capt_seq_expo_override_c\n"
        "    pop.w   {r0-r12,pc}\n"
    );
}
