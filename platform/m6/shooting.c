#include "platform.h"

// ISO, Tv and Av tables generated from the firmware
const ApertureSize aperture_sizes_table[] = {
    {  4,    0, "1.0"   },
    {  5,   32, "1.1"   },
    {  6,   64, "1.2"   },
    {  7,   96, "1.4"   },
    {  8,  128, "1.6"   },
    {  9,  160, "1.8"   },
    { 10,  192, "2.0"   },
    { 11,  224, "2.2"   },
    { 12,  256, "2.5"   },
    { 13,  288, "2.8"   },
    { 14,  320, "3.2"   },
    { 15,  352, "3.5"   },
    { 16,  384, "4.0"   },
    { 17,  416, "4.5"   },
    { 18,  448, "5.0"   },
    { 19,  480, "5.6"   },
    { 20,  512, "6.3"   },
    { 21,  544, "7.1"   },
    { 22,  576, "8.0"   },
    { 23,  608, "9.0"   },
    { 24,  640, "10.0"  },
    { 25,  672, "11.0"  },
    { 26,  704, "13.0"  },
    { 27,  736, "14.0"  },
    { 28,  768, "16.0"  },
    { 29,  800, "18.0"  },
    { 30,  832, "20.0"  },
    { 31,  864, "22.0"  },
    { 32,  896, "25.0"  },
    { 33,  928, "29.0"  },
    { 34,  960, "32.0"  },
    { 35,  992, "36.0"  },
    { 36, 1024, "40.0"  },
};

const ShutterSpeed shutter_speeds_table[] = {
    { -24, -768, "250"   , 250000000 },
    { -23, -736, "200"   , 200000000 },
    { -22, -704, "160"   , 160000000 },
    { -21, -672, "125"   , 125000000 },
    { -20, -640, "100"   , 100000000 },
    { -19, -608, "80"    ,  80000000 },
    { -18, -576, "60"    ,  60000000 },
    { -17, -544, "50"    ,  50000000 },
    { -16, -512, "40"    ,  40000000 },
    { -15, -480, "30"    ,  30000000 },
    { -14, -448, "25"    ,  25000000 },
    { -13, -416, "20"    ,  20000000 },
    { -12, -384, "15"    ,  15000000 },
    { -11, -352, "13"    ,  13000000 },
    { -10, -320, "10"    ,  10000000 },
    {  -9, -288, "8"     ,   8000000 },
    {  -8, -256, "6"     ,   6000000 },
    {  -7, -224, "5"     ,   5000000 },
    {  -6, -192, "4"     ,   4000000 },
    {  -5, -160, "3.2"   ,   3200000 },
    {  -4, -128, "2.5"   ,   2500000 },
    {  -3,  -96, "2"     ,   2000000 },
    {  -2,  -64, "1.6"   ,   1600000 },
    {  -1,  -32, "1.3"   ,   1300000 },
    {   0,    0, "1"     ,   1000000 },
    {   1,   32, "0.8"   ,    800000 },
    {   2,   64, "0.6"   ,    600000 },
    {   3,   96, "0.5"   ,    500000 },
    {   4,  128, "0.4"   ,    400000 },
    {   5,  160, "0.3"   ,    300000 },
    {   6,  192, "1/4"   ,    250000 },
    {   7,  224, "1/5"   ,    200000 },
    {   8,  256, "1/6"   ,    166667 },
    {   9,  288, "1/8"   ,    125000 },
    {  10,  320, "1/10"  ,    100000 },
    {  11,  352, "1/13"  ,     76923 },
    {  12,  384, "1/15"  ,     66667 },
    {  13,  416, "1/20"  ,     50000 },
    {  14,  448, "1/25"  ,     40000 },
    {  15,  480, "1/30"  ,     33333 },
    {  16,  512, "1/40"  ,     25000 },
    {  17,  544, "1/50"  ,     20000 },
    {  18,  576, "1/60"  ,     16667 },
    {  19,  608, "1/80"  ,     12500 },
    {  20,  640, "1/100" ,     10000 },
    {  21,  672, "1/125" ,      8000 },
    {  22,  704, "1/160" ,      6250 },
    {  23,  736, "1/200" ,      5000 },
    {  24,  768, "1/250" ,      4000 },
    {  25,  800, "1/320" ,      3125 },
    {  26,  832, "1/400" ,      2500 },
    {  27,  864, "1/500" ,      2000 },
    {  28,  896, "1/640" ,      1563 },
    {  29,  928, "1/800" ,      1250 },
    {  30,  960, "1/1000",      1000 },
    {  31,  992, "1/1250",       800 },
    {  32, 1024, "1/1600",       625 },
    {  33, 1056, "1/2000",       500 },
    {  34, 1088, "1/2500",       400 },
    {  35, 1120, "1/3200",       313 },
    {  36, 1152, "1/4000",       250 },
};

const ISOTable iso_table[] = {
    {  0,     0, " Auto", -1 },
    {  1,   100, "100"  , -1 },
    {  2,   125, "125"  , -1 },
    {  3,   160, "160"  , -1 },
    {  4,   200, "200"  , -1 },
    {  5,   250, "250"  , -1 },
    {  6,   320, "320"  , -1 },
    {  7,   400, "400"  , -1 },
    {  8,   500, "500"  , -1 },
    {  9,   640, "640"  , -1 },
    { 10,   800, "800"  , -1 },
    { 11,  1000, "1000" , -1 },
    { 12,  1250, "1250" , -1 },
    { 13,  1600, "1600" , -1 },
    { 14,  2000, "2000" , -1 },
    { 15,  2500, "2500" , -1 },
    { 16,  3200, "3200" , -1 },
    { 17,  4000, "4000" , -1 },
    { 18,  5000, "5000" , -1 },
    { 19,  6400, "6400" , -1 },
    { 20,  8000, "8000" , -1 },
    { 21, 10000, "10000", -1 },
    { 22, 12800, "12800", -1 },
    { 23, 16000, "16000", -1 },
    { 24, 20000, "20000", -1 },
    { 25, 25600, "25600", -1 },
};

// Values from the firmware capture mode list (0xe09d7ee8, 29 entries).
// C1 and C2 (4175, 4176) are custom modes, not supported by modemap.
const CapturemodeMap modemap[] = {
{ MODE_M                    ,32770 }, //
{ MODE_AV                   ,32771 }, //
{ MODE_TV                   ,32772 }, //
{ MODE_P                    ,32773 }, //
{ MODE_CREATIVE_EFFECT      ,33289 }, // creative assist
{ MODE_HYBRID_AUTO | MODE_DISABLE_RAW          ,33298 }, // like movie digest
{ MODE_AUTO                 ,32768 }, // scene intelligent auto
{ MODE_LANDSCAPE            ,16405 }, // landscape
{ MODE_PORTRAIT             ,16406 }, // portrait
{ MODE_SELFIE               ,16422 }, // self portrait
{ MODE_CLOSEUP              ,16423 }, // close-up
{ MODE_PANNING              ,16424 }, // panning
{ MODE_FOOD                 ,16425 }, // food
{ MODE_HDR_BACKLIGHT | MODE_DISABLE_RAW ,16461 }, // HDR backlight control
{ MODE_SPORTS               ,16904 }, // sports
{ MODE_NIGHT_SCENE | MODE_DISABLE_RAW ,16954 }, // handheld night scene
{ MODE_FISHEYE              ,8760 }, // fish-eye effect
{ MODE_MINIATURE            ,8761 }, // miniature effect
{ MODE_TOY_CAMERA           ,8764 }, // toy camera effect
{ MODE_SOFTFOCUS            ,8766 }, // soft focus
{ MODE_HDR | MODE_DISABLE_RAW ,8776 }, // high dynamic range (HDR art)
{ MODE_WATERPAINTING        ,8777 }, // water painting
{ MODE_ART_BOLD             ,8778 }, // art bold effect
{ MODE_MONOCHROME           ,8779 }, // grainy B/W
{ MODE_VIDEO_STD            ,2645 }, // standard movie (auto exposure)
{ MODE_VIDEO_M              ,2653 }, // manual movie
{ MODE_VIDEO_TIME_LAPSE     ,2655 }, // time-lapse movie
};

#include "../generic/shooting.c"

long get_file_next_counter() {
    return get_file_counter();
}

long get_target_file_num() {
    return get_exposure_counter();
}

#if defined(CAM_DATE_FOLDER_NAMING)
void get_target_dir_name(char *out)
{
    if (!out) {
        return;
    }
    extern void _GetImageFolder(char*,int,int,int);
    _GetImageFolder(out,get_file_next_counter(),CAM_DATE_FOLDER_NAMING,time(NULL));
}
#else
long get_target_dir_num()
{
    return 0;
}
#endif

/*
 * Capture mode changes (set_capture_mode)
 *
 * SetCurrentCaptureModeType_FW runs in the CtrlSrv task instead of the caller's task (the kbd task,
 * which replaces PhySw). Called from there, set_capture_mode hung inside the firmware mode change
 * (ModChgPre) when a change came while the previous one was still being finished; CtrlSrv then stopped
 * and its message pool ran out (ASSERT CtrlSrv.c 1104), or the LiveImage.c pool did (data abort in
 * SsgPeriodTask). CtrlSrv runs the firmware's own mode change steps, so a request queued there runs
 * after the steps already queued.
 * This makes set_capture_mode asynchronous: it returns before the mode has changed, and a request
 * made while a change is in progress is dropped.
 * The UI drops shutter events sent while a change runs, so kbd.c holds CHDK presses while
 * capture_mode_busy().
 */
extern void _SetCurrentCaptureModeType_FW(int mode);
extern void _PostCallToCtrlSrv(void (*func)(int), int arg);
extern int _IsCaptureModeChanging(void);

static volatile unsigned capmode_posted, capmode_done;  // written only by the kbd task / CtrlSrv

static void set_capture_mode_ctrlsrv(int mode) {
    _SetCurrentCaptureModeType_FW(mode);
    capmode_done++;
}

void _SetCurrentCaptureModeType(int mode) {
    capmode_posted++;
    _PostCallToCtrlSrv(set_capture_mode_ctrlsrv, mode);
}

// a requested capture mode change is still queued in CtrlSrv or in progress in the firmware
int capture_mode_busy(void) {
    return capmode_posted != capmode_done || _IsCaptureModeChanging();
}
