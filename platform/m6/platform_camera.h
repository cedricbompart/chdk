/**
 * platform_camera.h
 *
 * This file contains the various settings values specific to this camera.
 * This file is referenced via the 'include/camera.h' file and should not be loaded directly.
 *
 * If adding a new settings value put a suitable default in 'include/camera.h',
 * along with documentation on what the setting does and how to determine the correct value.
 * If the setting should not have a default value then add it in 'include/camera.h'
 * using the '#undef' directive along with appropriate documentation.
 *
 * Override any default values with your camera specific values in this file. Try and avoid
 * having override values that are the same as the default value.
 *
 * When overriding a setting value there are two cases:
 *   1. If removing the value, because it does not apply to your camera, use the '#undef' directive.
 *   2. If changing the value it is best to use an '#undef' directive to remove the default value
 * followed by a '#define' to set the new value.
 *
 * When porting CHDK to a new camera, check the documentation in 'include/camera.h'
 * for information on each setting. If the default values are correct for your camera then
 * don't override them again in here.
 */

// from signature finder
#define CAM_DRYOS                         1
#define CAM_DRYOS_2_3_R39                 1 // Defined for cameras with DryOS version R39 or higher
#define CAM_DRYOS_2_3_R47                 1 // Defined for cameras with DryOS version R47 or higher
#define CAM_DRYOS_2_3_R59                 1 // Defined for cameras with DryOS version R59 or higher
#define CAM_ILC                           1 // Camera has interchangeable lens
#define CAM_HAS_WIFI                      1 // Firmware has wifi support
#undef  CAM_UNCACHED_BIT
#define CAM_UNCACHED_BIT                  0x40000000 // Found @0xe01e8654
#undef  CAM_HAS_ND_FILTER                 // Camera does not have an ND filter

// handwritten
// propset 11, checked against the GM1.01A firmware (propset 12 is shifted by +1 from PROPCASE_METERING_MODE on):
//   finsig: AV 23, BV 40, DELTA_SV 87, FLASH_ADJUST_MODE 130, FLASH_FIRE 131, ORIENTATION_SENSOR 231, SV_MARKET 259, TV 276
//   "GetPropertyFromCase Error [x]" reads: SHOOTING_MODE 56, QUALITY 65, DIGITAL_ZOOM_POSITION 104, ISO_MODE 158,
//   RESOLUTION 230, USER_TV 278, WB_MODE 283, ASPECT_RATIO 311, USER_AV 29
//   SHOOTING_STATE 363 is set from the capture state @0xe003ce22
#define CAM_PROPSET                       11
#define CAM_HAS_CMOS                      1

// sensor geometry from the GM1.01A firmware:
//   0xe0757edc: 6288 4056 (sensor) 6024 4021 (effective) 264 36 (effective origin)
//   0xe075c7d8: 6288 4056, rect (0,36)-(6287,4055)
// raw buffers are 0x2a989a0 bytes apart (raw_buffer_table), enough for 6288 x 4056 x 14 bit
#define CAM_RAW_ROWPIX                    6288
#define CAM_RAW_ROWS                      4056
#define CAM_JPEG_WIDTH                    6000
#define CAM_JPEG_HEIGHT                   4000
#define CAM_ACTIVE_AREA_X1                264
#define CAM_ACTIVE_AREA_Y1                36
#define CAM_ACTIVE_AREA_X2                6288
#define CAM_ACTIVE_AREA_Y2                4056
// JPEG area from the CR2 SensorInfo (maker note 0xe0): 276,48 - 6275,4047
#define CAM_CROP_ORIGIN_X                 12
#define CAM_CROP_ORIGIN_Y                 12
#undef  CAM_SENSOR_BITS_PER_PIXEL
#define CAM_SENSOR_BITS_PER_PIXEL         14
#define CAM_DNG_LENS_INFO                 { 0,1,0,1,0,1,0,1 } // focal range filled per shot (update_dng_lens_info)
#define cam_CFAPattern                    0x02010100
#define cam_CalibrationIlluminant1        17 // Standard light A
#define cam_CalibrationIlluminant2        21 // D65

// Adobe DNG converter profile, shared with the EOS M5 and M100 (same 24 MP sensor).
// CAM_COLORMATRIX2 (D65) checked against LibRaw's Adobe table for this camera:
//   { 8532,-701,-1167,-4095,11879,2508,-797,2424,7010 }
// CAM_COLORMATRIX1 and the forward matrices are taken from the same profile (M100 port), not independently checked
#define CAM_COLORMATRIX1 \
 9094, 10000, -1794, 10000,  -591, 10000, \
-4192, 10000, 11372, 10000,  3236, 10000, \
 -569, 10000,  1747, 10000,  8061, 10000
#define CAM_COLORMATRIX2 \
 8532, 10000,  -701, 10000, -1167, 10000, \
-4095, 10000, 11879, 10000,  2508, 10000, \
 -797, 10000,  2424, 10000,  7010, 10000
#define CAM_FORWARDMATRIX1 \
 5697, 10000,  2334, 10000,  1612, 10000, \
 3657, 10000,  5804, 10000,   539, 10000, \
 2058, 10000,    13, 10000,  6180, 10000
#define CAM_FORWARDMATRIX2 \
 5414, 10000,  1739, 10000,  2490, 10000, \
 3056, 10000,  6134, 10000,   809, 10000, \
 1400, 10000,    23, 10000,  6828, 10000

// "real" to "market" ISO conversion: identity, as on all DIGIC 6/7 ports (G7X II, M3, M10, M100)
// the firmware ISO list (ISO 50..25600 @0xe1173048) has no offset table; verify on camera (PROPCASE_SV vs SV_MARKET)
#define SV96_MARKET_OFFSET                0
#define ISO_MARKET_TO_REAL_MULT           1
#define ISO_MARKET_TO_REAL_SHIFT          0
#define ISO_MARKET_TO_REAL_ROUND          0
#define ISO_REAL_TO_MARKET_MULT           1
#define ISO_REAL_TO_MARKET_SHIFT          0
#define ISO_REAL_TO_MARKET_ROUND          0
// lowest ISO of Canon's menu (iso_table, from the firmware)
#define CAM_MIN_ISO_OVERRIDE              100

#define CAM_HAS_DISPLAY_REFRESH_FLAG      1 // 'display_needs_refresh' variable is available to trigger CHDK UI update
#define MKDIR_RETURN_ONE_ON_SUCCESS       1 // MakeDirectory_Fut (0xe035f6df) returns 1 on success, 0 on fail
#define DRAW_ON_ACTIVE_BITMAP_BUFFER_ONLY 1
#undef  CAM_BITMAP_WIDTH
#undef  CAM_BITMAP_HEIGHT
#undef  CAM_SCREEN_WIDTH
#undef  CAM_SCREEN_HEIGHT
#define CAM_BITMAP_WIDTH                  736
#define CAM_BITMAP_HEIGHT                 480
#define CAM_SCREEN_WIDTH                  720
#define CAM_SCREEN_HEIGHT                 480

#define CAM_HAS_CANON_RAW                 1
#define CAM_HAS_FILEWRITETASK_HOOK        1
// fixed ALT button: WiFi only, so the Playback button keeps the standard Canon play mode
#undef  CAM_DEFAULT_ALT_BUTTON
#define CAM_DEFAULT_ALT_BUTTON            KEY_WIFI
#define CAM_HAS_VIDEO_BUTTON              1
#undef  CAM_HAS_ERASE_BUTTON
#undef  CAM_USE_ZOOM_FOR_MF
#define CAM_HAS_JOGDIAL                   1

#undef  CAM_KEY_PRESS_DELAY
#define CAM_KEY_PRESS_DELAY               60

#define CAM_3ARG_DebugAssert              1
#define CAM_FILE_COUNTER_IS_VAR           1
#define PARAM_CAMERA_NAME                 3 // FlashParamsTable @0xe09d82c4: 2 = "Canon" (6 bytes), 3 = model name (32 bytes), as on the G7X II
#define CAM_DATE_FOLDER_NAMING            0x80
#define CAM_QUALITY_OVERRIDE              1
#define CAM_CALC_BLACK_LEVEL              1 // camera_black_level (black_level.c): Canon's per-shot OB words at 0x15d258
#define CAM_CALC_WHITE_LEVEL              1 // camera_white_level (main.c): from Canon's digital gain trim
#define CAM_SHOW_OSD_IN_SHOOT_MENU        1
#undef  CAM_AV_OVERRIDE_IRIS_FIX          // MoveIrisWithAv asserts (KerSem.c 314): its semaphore [0x3d344] exists only after the Mecha.Create eventproc
#define CAM_DRIVE_MODE_FROM_TIMER_MODE    1

#undef  CAM_CAN_UNLOCK_OPTICAL_ZOOM_IN_VIDEO
#undef  CAM_CHDK_HAS_EXT_VIDEO_MENU
#undef  CAM_VIDEO_CONTROL
#define CAM_SIMPLE_MOVIE_STATUS           1
#define CAM_IS_VID_REC_WORKS              1

#undef  CAM_AF_LED
#define CAM_AF_LED                        1

#undef  CAM_CIRCLE_OF_CONFUSION
#define CAM_CIRCLE_OF_CONFUSION           19 // APSC - CoC value for camera/sensor (see http://www.dofmaster.com/digital_coc.html)

#define CAM_SD_OVER_IN_AF                 1
#define CAM_SD_OVER_IN_MF                 1

#undef  CAM_USB_EVENTID
#define CAM_USB_EVENTID                   0x302 // Levent ID for USB control
