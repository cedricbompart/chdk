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
NHSTUB(GetLensTeleFocalLength,              0xe03f4585)
// EFLensApi: (char **name, unsigned char *length), the name from the lens, not NUL-terminated (RegistLensName_FW 0xe0412363)
NHSTUB(get_ef_lens_name,                    0xe02c4951)
// GainTable.c: (index) the sensor gain table in use, from the camera's calibration data
NHSTUB(get_gain_table,                      0xe0132c2b)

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

// SetCurrentCaptureModeType_FW is run in the CtrlSrv task, see _SetCurrentCaptureModeType in shooting.c
IGNORE(SetCurrentCaptureModeType)
NHSTUB(SetCurrentCaptureModeType_FW,        0xe0369f1f)
// posts {2, func, arg} to CtrlSrv (as EdetSBJTask does @0xe0417012); task_CtrlSrv (0xe035f893) calls func(arg) @0xe035f8b6
NHSTUB(PostCallToCtrlSrv,                   0xe035fe9f)
// returns [0xca44+0x1c]: set by the capture mode setter in rec (0xe036905e -> 0xe03687f6),
// cleared by the CptMod:SepEvnt handler (0xe03696f0) at the end of the change
NHSTUB(IsCaptureModeChanging,               0xe0369561)

// exposure overrides (sub/expo_override.c)
// PropertyCase.c: set a property in a property instance (inst, id, buf, size), as the capture function does
NHSTUB(PropCaseInstSet,                     0xe036b47b)
// ISO of the 1/3 stop band holding sv96 (table 0xe06b3c0c, ISO 10..64000)
NHSTUB(IsoFromSv96,                         0xe024e7cd)
// Sv96 of an ISO (sv96, sv96_2, a, b, iso); returns 0 if the ISO is in the table at 0xe06b3d44
NHSTUB(Sv96FromIso,                         0xe024e85b)
// Sensitive.c: builds the sensor gain from PROPCASE_ISO_MODE (sub_e02fad2c), analog part capped, rest to BrtCrct
NHSTUB(ApplyIsoModeGain,                    0xe02fb03f)
// (open_av96, close_av96) of the lens at its current zoom, from the cached lens status (0x20142c), memcpy only
NHSTUB(GetUsableAvRange,                    0xe0305cdd)

// not found by finsig; created @0xe01bb946 ("FsIoNotifyTask", FsIoNotify.c)
DEF(task_FsIoNotifyTask,                    0xe01bb861)

// finsig puts strftime at 0xe035dd93, which is ScreenLock (it calls VTMLock); the real strftime matches the G7X II one (0xe0523b21)
NHSTUB(strftime,                            0xe044d0fd)

// VramTransferManager.c lock used by the firmware around transfer_src_overlay (e.g. @0xe035db30):
// lock: AcquireRecursiveLockStrictly on [0xc6ac+4], returns 0xd (bit 0 set) if the manager is not initialised -> skip
// unlock: releases the same lock
NHSTUB(VramTransferLock,                    0xe035da0d)
NHSTUB(VramTransferUnlock,                  0xe035d9fd)
