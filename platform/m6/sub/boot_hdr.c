#include "lolevel.h"
#include "platform.h"
#include "core.h"
#include "dryos31.h"

#include "camera_info.h"

const char * const new_sa = &_end;

// Forward declarations
extern void task_CaptSeq();
extern void task_ExpDrv();
extern void task_InitFileModules();
extern void task_FsIoNotifyTask();

/*----------------------------------------------------------------------
    CreateTask_spytask

    Called from task_Startup_my, after the firmware has stored the startup mode
    (sub_e007006e, called from the physw init in task_Startup) and created the PhySw task.
-----------------------------------------------------------------------*/
// startup mode flags, filled by sub_e007006e at 0x9ea0+0x10
#define STARTUP_MODE (*(int*)0x9eb0)

/*
    Closing the battery/card door (and probably attaching the lens) boots the firmware without
    switching the camera on: the green LED blinks. Starting CHDK in that boot stops it from completing,
    and the camera then no longer switches on. Switching the camera on afterwards continues the same
    boot, so the startup word still says "door".
    The firmware creates SsStartupTask only when the camera is actually switched on: at once on a
    normal power-on or when the door is closed with the power switch on, and only at switch-on after
    a door boot (task logs, 2026-12-08). So for those wake sources, CHDK starts when SsStartupTask
    is created (on_task_created, called from CreateTask_my).
*/
static volatile int power_on_seen;    // SsStartupTask has been created
static int power_on_sem;         // given when it is

void on_task_created(const char *name)
{
    if (!power_on_seen && name && strcmp(name, "SsStartupTask") == 0) {
        power_on_seen = 1;
        if (power_on_sem) _GiveSemaphore(power_on_sem);
    }
}

static void spytask_on_power_on(long ua, long ub, long uc, long ud, long ue, long uf)
{
    (void)ua; (void)ub; (void)uc; (void)ud; (void)ue; (void)uf;
    while (!power_on_seen)
        _TakeSemaphore(power_on_sem, 1000);
    core_spytask();
}

void CreateTask_spytask()
{
    // Startup word values (sub_e007006e maps the wake-up source bits from the sub-CPU, command 0x81):
    //   source bit 4, lens on/off:          0x400000  (M100: 0x80000)
    //   source bit 6, battery (+card) door: 0x1000000 (M100: 0x200000)
    //   source bit 7, card door:            not tested (one door for battery and card; M100: 0x400000)
    //   other values: 0x8000000 on/off button, 0x10000000 playback, 0x4000000 wifi button
    // The M100 maps the same source bits to other flags (sub_e00511e6 -> 0x9cbc).
    switch (STARTUP_MODE) {
    case 0x400000:
    case 0x1000000: {
        // woken by the lens or the battery/card door: start CHDK once the camera is switched on
        extern int _CreateBinarySemaphore(char *name, int init);
        power_on_sem = _CreateBinarySemaphore("SpyPowerOn", 0);
        _CreateTask("SpyTask", 0x19, 0x2000, spytask_on_power_on, 0);
        return;
    }
    }
    _CreateTask("SpyTask", 0x19, 0x2000, core_spytask, 0);
}

/*************************************************************/
// Create task overrides
void __attribute__((naked,noinline)) CreateTask_my() {
    asm volatile (
            "    push.w  {r0-r5, ip, lr}\n"       // r0 = task name
            "    bl      on_task_created\n"        // start CHDK on SsStartupTask after a door/lens wake
            "    pop.w   {r0-r5, ip, lr}\n"
            "    push   {r0}\n"
            //R3 = Pointer to task function to create

            "    ldr     r0, =task_CaptSeq\n"       // DryOS original code function ptr.
            "    cmp     r0, r3\n"                  // is the given taskptr equal to our searched function?
            "    itt     eq\n"                      // EQ block
            "    ldreq   r3, =capt_seq_task\n"      // if so replace with our task function base ptr.
            "    beq     exitHook\n"                // below compares not necessary if this check has found something.

            "    ldr     r0, =task_ExpDrv\n"
            "    cmp     r0, r3\n"
            "    itt     eq\n"
            "    ldreq   r3, =exp_drv_task\n"
            "    beq     exitHook\n"

            "    ldr     r0, =task_FileWrite\n"
            "    cmp     r0, r3\n"
            "    itt     eq\n"
            "    ldreq   r3, =filewritetask\n"
            "    beq     exitHook\n"

            "    ldr     r0, =task_FsIoNotifyTask\n"
            "    cmp     r0, r3\n"
            "    itt     eq\n"
            "    ldreq   r3, =task_FsIoNotifyTask_my\n"
            "    beq     exitHook\n"

            "    ldr     r0, =task_InitFileModules\n"
            "    cmp     r0, r3\n"
            "    it      eq\n"
            "    ldreq   r3, =init_file_modules_task\n"

            "exitHook:\n"
            // restore overwritten register(s)
            "    pop    {r0}\n"
            // Execute overwritten instructions from original code, then jump to firmware
            // capdis -f=chdk -jfw -stubs -s=CreateTask -c=4 PRIMARY.BIN 0xe0000000
            // the patch overwrites 10 bytes, hook_CreateTask (0xdffc93a2) is not word aligned
            "    push    {r1, r2, r3, r4, r5, r6, r7, lr}\n"
            "    mov     r4, r3\n"
            "    mov.w   r3, #0x1000\n"
            "    ldr     r5, [sp, #0x20]\n"
            "    ldr.w   pc, =0xdffc93ad\n" // Continue in firmware
    );
}

/*----------------------------------------------------------------------*/

// Fix for IO crashes, as on the G7X II (platform/g7x2/sub/boot_hdr.c)
// While a PTP session is active, FsIoNotify passes file create/delete events to FileMan.c callbacks
// (registered @0xe05055d0, removed from PtpFromCobj.c), which expect Canon image file names in A/DCIM.
// Called from task_FsIoNotifyTask_my with the message; returns 1 to skip it.
// Message layout: short name at msg+4, long name pointer at msg+0x6c (G7X II: +0x5c),
// the firmware frees the long name after the callbacks (@0xe01bb84a), so we must free it when skipping.
int check_fsio_skip(char* msg)
{
    // Short file name (< 32 chars)
    char* name = msg + 4;
    // Long file name (will be 0 if not allocated)
    char* long_name = *((char**)(msg+0x6c));
    if (long_name != 0) name = long_name;
    int l = strlen(name);

    // Only applies to files in A/DCIM folders with filename xxx_nnnn.ext, and ext is not JPG or CR2.
    int skip = (l >= 9) && (strncmp(name,"A/DCIM",6) == 0) && (name[l-9] == '_')
            && (strncmp(name+l-4, ".JPG", 4) != 0) && (strncmp(name+l-4, ".CR2", 4) != 0);

    // If we tell FsIoNotify to skip processing message, then we need to free the long name memory buffer
    if (skip && (long_name != 0))
        free(long_name);

    return skip;
}

/*----------------------------------------------------------------------
    boot()

    Main entry point for the CHDK code
-----------------------------------------------------------------------*/
