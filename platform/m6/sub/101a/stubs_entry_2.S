#include "stubs_asm.h"

#define NULL_SUB 0xE0020755

// from Ghidra; each address needs to add 1 THUMB bit
NHSTUB(DeleteDirectory_Fut,                 0xe0334fdd)
NHSTUB(DeleteFile_Fut,                      0xe0334f93)
NHSTUB(RenameFile_Fut,                      0xe0334f31)
NHSTUB(SetFileAttributes,                   0xe035f66f)
NHSTUB(SetFileTimeStamp,                    0xe035f627) // (name, modtime, actime), same code and arguments as the G7X II (0xe0374179)
NHSTUB(SetHPTimerAfterNow,                  0xe0178e05)
NHSTUB(exmem_ualloc,                        0xe00744f7)
NHSTUB(exmem_ufree,                         0xe0074553)
NHSTUB(reboot_fw_update,                    0xe039b733)
NHSTUB(GetImageFolder,                      0xe02e3031)
NHSTUB(post_msg_3_to_physw_releasesw,       0xe0070a3b)

IGNORE(EngDrvRead)
NHSTUB(EngDrvRead_FW,                       0xe05b1d13) // in wrappers

// ImgDDev.c: returns [0xfd58+0x28] | 0x40000000, the buffer the display device was last given
NHSTUB(GetActiveViewportBuffer,             0xe00c0ad9)

NHSTUB(GetLensCurrentFocalLength,           0xe03f4561)
NHSTUB(GetLensWideFocalLength,              0xe03f4573)

// cache maintenance called by the firmware boot code copied into boot.c (code_gen2 names the calls from these stubs)
NHSTUB(dcache_clean_by_mva,                 0xe036ba79)
NHSTUB(icache_branchpr_invalidate,          0xe036bb4d)

NHSTUB(ExpCtrlTool_StopContiAE,             0xe02938ff) // logs "StopContiAE"; starts with ldr r2,=0x85cc (ExpCtrl state), firmware calls 0xe02938fe
// not found by finsig; CHDK never calls it (only declared in lolevel.h)
NHSTUB(GetFocusLensSubjectDistanceFromLens, NULL_SUB)
// not MoveFocusLensWithDistance_FW (0xe03f3761), although it has the same code as the M3 MoveFocusLensToDistance:
// it is a debug eventproc whose semaphore [0x3d32c] only exists once its table (0xe0993a48) is registered
// (@0xe03f35e0), and on this body FocusLensController calls its completion callback at once without moving
// the lens. Called from CaptSeqTask (mftest.lua set_focus): ASSERT SystemIF::KerSem.c 354, 2026-12-14
NHSTUB(MoveFocusLensToDistance,             NULL_SUB)
// Restart is 0xe007601f (Shutdown.c), but like the G7X II it asserts unless the argument is 7 (firmware update),
// and reboot() calls _Restart(0) on Thumb firmware, so keep it disabled
NHSTUB(Restart,                             NULL_SUB)
// no on/off function found: DispCon_TurnOn/OffBackLight_FW and LcdCon_SetLcdBackLightBrightness_FW just return 0
NHSTUB(TurnOffBackLight,                    NULL_SUB)
NHSTUB(TurnOnBackLight,                     NULL_SUB)

// SetCurrentCaptureModeType_FW (0xe0369f1f) is run in the CtrlSrv task, see _SetCurrentCaptureModeType in lib.c
IGNORE(SetCurrentCaptureModeType)

// not found by finsig; created @0xe01bb946 ("FsIoNotifyTask", FsIoNotify.c)
DEF(task_FsIoNotifyTask,                    0xe01bb861)

// finsig puts strftime at 0xe035dd93, which is ScreenLock (it calls VTMLock); the real strftime matches the G7X II one (0xe0523b21)
NHSTUB(strftime,                            0xe044d0fd)

// VramTransferManager.c lock used by the firmware around transfer_src_overlay (e.g. @0xe035db30):
// lock: AcquireRecursiveLockStrictly on [0xc6ac+4], returns 0xd (bit 0 set) if the manager is not initialised -> skip
// unlock: releases the same lock
NHSTUB(VramTransferLock,                    0xe035da0d)
NHSTUB(VramTransferUnlock,                  0xe035d9fd)
