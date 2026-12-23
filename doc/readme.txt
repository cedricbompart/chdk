Index:
	01 - Introduction & Camera Specific Notes

	02 - Installation

	03 - FAQ

	04 - Links, Urls

	05 - GPL, License

	06 - uBASIC copyright notice


************************************


01 - Introduction

Hi, 

this is the small readme to CHDK. It provides just enough info to get you rolling, for more information use the links in the bottom.


CHDK is a firmware enhancement that operates on a number of Canon Cameras. CHDK gets loaded into your camera's memory upon bootup (either manually or automatically). It provides additional functionality beyond that currently provided by the native camera firmware.

CHDK is not a permanent firmware upgrade: you decide how it is loaded (manually or automatically) and you can always easily remove it. 

Main features:

    * Save images in RAW format
    * Ability to run "Scripts" to automate the camera
    * Live histogram (RGB, blended, luminance and for each RGB channel)
    * Zebra mode (blinking highlights and shadows to show over/under exposed areas)
    * An "always on" full range Battery indicator
    * Ability to turn off automatic dark-frame subtraction
    * a higher compression movie mode, and double the maximum video file size
    * exposure times as long as 65 seconds
    * exposure times as little as 1/10,000 of a second
    * ability to use the USB port for a remote trigger input 

Additional features:

    * a depth-of-field (DOF)-calculator
    * File browser
    * Text reader
    * Calendar
    * Some fun tools and games 

Why would I want to use CHDK?

    * To get Raw file capability on cameras that don't have that ability
    * To get the ability to use scripts
    * to be able to know the battery status at all times (not just when it's about to run out of power)
    * you want or need any of the other enhancement features that CHDK provides 

What are scripts? Scripts are Lua or uBASIC language programs that give you the ability to control the operation of the camera under program control. They have been used to add or extend the native capability of the camera: more flexible intervalometers, extended-range exposure compensation, extended bracketing ability, lightning photography, etc. See the script pages for more details.


*** Build Information ***
CHDK for m6 fw:101a PID:12997 
build:1.7.0-0 date:Thu, 17 Dec 2026 14:51:48 +0000

*** Camera specific notes ***
---- EOS M6 ----
processor:    DIGIC 7 (Cortex A9)
architecture: ARMv7-a
sensor:       22.3mm x 14.9mm CMOS, 6288 x 4056 pixels (raw)
aspect ratio: 3:2
image size:   6000 x 4000
raw:          14 bit
iso:          100-25600 (H: 51200)
interface:    micro USB, WiFi, Bluetooth, NFC
port:         micro HDMI, 3.5mm stereo jack (microphone), hot shoe
battery:      LP-E17

firmware:     1.0.1 (GM1.01A) only
alt key:      WiFi button

---- Tested (GM1.01A, EF-M 18-55mm) ----
works:
- startup with the power button, including the first start after
  closing the battery/card door or changing the lens
- ROM crash log: Misc -> Debug parameters -> Save ROM crash log
- DNG saving: camera name, black level, active area, crop
  (matches the Canon JPEG area), CFA pattern and colour checked;
  the raw data is identical to the Canon CR2 of the same shot
- DNG black level: measured from the masked border on every shot,
  within about 2 of the dark frame level up to ISO 12800 and 4 at
  ISO 25600 (511 at ISO 100-250, 2048 from ISO 320, falling to about
  2025 at ISO 25600; dark frames at 1/100 and 4 s)
- DNG together with Canon RAW (turn off RAW Exceptions ->
  Disable Raw @ Canon RAW)
- burst DNG: 10 frames in Continuous L, about 0.7 fps
- Tv override: 1/500 and 80 s (extended range beyond 64 s), also
  recorded in the JPEG EXIF
- Tv, Av and ISO bracketing in Continuous L: the JPEG EXIF, CR2 and
  DNG show each frame's exposure. ISO bracketing works with a fixed or
  an Auto ISO, and the ISO setting is back afterwards
- Av and ISO overrides from the CHDK menu, and a script Av, in P mode:
  single shot and Continuous L, with a fixed or an Auto ISO; the JPEG
  EXIF, CR2 and DNG show the override, and the first frame of a burst
  has the same brightness as the following ones
- CHDK ISO below 100 is raised to 100, the lowest ISO Canon offers
  (CAM_MIN_ISO_OVERRIDE): below it the sensor stays at ISO 100 while
  the EXIF and DNG would say the lower value
- CHDK Av is clamped to the lens's aperture range at its current zoom
  (EF-M 18-55mm at 18 mm: f/3.7 to f/22), so the image and its EXIF
  and DNG show the aperture actually used. Lenses without contacts are
  not clamped
- DNG white level: set on every shot from Canon's own digital gain
  trim, so it matches where the raw clips: 13508 at ISO 320 and 640,
  13262 at ISO 1250, 16383 at ISO 400, 800, 1600, 3200 and 12800. At ISO
  100-250 the greens clip early, so it is 15600 (RawTherapee's level)
  and 12573 at ISO 160
- RAW histogram: counts the over-exposed pixels against the shot's
  white level, and the darkest bucket no longer spills into the next
  channel at ISO 100-250
- DNG lens tags from the fitted lens: LensInfo has its focal range
  (f-numbers 0, as in Canon's files) and LensModel its name, the same
  as in the CR2
- DNG white balance (AsShotNeutral) with a WB preset: the same as the
  CR2's
- non Canon files in A/DCIM: creating a file in the Canon image folder
  with fopen/fwrite, shooting, removing it, shooting again, then
  playback; no crash
- SD card: Canon runs a UHS-I card at speed_id 9 (195 MHz, SDR104),
  the highest the firmware allows; Benchmark Write (RAW) 82237 KB/s
  on a SanDisk Extreme Pro 64 GB
- memory browser, with MINRAMADDR = 0x1000
- live histogram
- zebra
- edge overlay, live and frozen
- USB remote, single switch type: plugging in and unplugging the
  cable of a USB battery pack shoots
- Playback key in ALT mode: switches between play and record, and CHDK
  stays in ALT mode
- test scripts: hdr.lua, ubtest.bas, mftest.lua, fmath.lua, hooktest.lua,
  setmode.lua, vidtest.lua

known issues:
- the CHDK overlay flickers in record mode, because it still uses the
  YUV overlay (CAM_DRAW_YUV) instead of the RGBA overlay
- no focus control
- the first frame of a CHDK ISO override keeps the black level of the
  ISO set before it (about 2048 from ISO 320 up, 511 up to ISO 250).
  The DNG black level is measured, so the image is right, but
  that frame has about 0.15 stop less highlight headroom
- at ISO 12800 and 25600 the red and blue channels have a black level
  up to about 10 lower than the greens; the DNG has one value for all
  four (about 6% of the noise at those ISOs)
- with Auto WB the DNG white balance can differ from the CR2's by up to
  about 7%: Canon refines its Auto WB from the image after CHDK has
  taken it for the DNG, and only the CR2 gets the refined value
- no DNG in Hybrid Auto: with DNG saving on, the DNGs and the digest
  movie get in each other's way (DNGs missing or cut short, or no
  digest movie), so CHDK raw is off in that mode
- set_capture_mode returns before the mode has changed (it takes up to
  1 s); scripts that need the new mode must wait for capmode.get(), and
  a change requested during another change is ignored

not tested yet:
- Av clamp with a manual lens (no contacts) and at other zoom positions
- long exposure noise reduction (dark frame) control
- dials and other keys, movie modes and settings, FI2
- PTP (chdkptp), edge detection and zebra on an HDMI display

---- Where things are in the port ----
sub/101a/code_gen.txt  recipe for the copied firmware code (boot.c and
                       capt_seq.c are generated from it; edit the
                       recipe and the *_hdr.c files, never the output)
sub/boot_hdr.c         startup: CreateTask hook and the tasks it
                       replaces, start after a door or lens wake,
                       FsIoNotify fix for non Canon files in A/DCIM
sub/capt_seq_hdr.c     capture sequence: raw buffer address, and the
                       register-saving wrappers of the capture hooks
sub/expo_override.c    Tv, Av and ISO overrides and bracketing, EXIF
                       and DNG of each frame (overview at the top)
sub/101a/stubs_entry_2.S  firmware functions found by hand, with the
                       evidence for each
kbd.c                  keys and shutter (from the release switch GPIOs)
shooting.c             ISO/Tv/Av tables (generated from Canon's own
                       lists in the firmware), capture mode list,
                       set_capture_mode through CtrlSrv
lib.c                  display, overlay, viewport sizes, LEDs, raw
                       buffer fallback
main.c, wrappers.c     focal length, battery, lens and focus wrappers

Exposure overrides by scenario (all in sub/expo_override.c):
  scenario                         Tv          Av            ISO
  single shot, script              works       works         works
  single shot, menu override       works       works         works (fixed or Auto)
  burst, menu override             works       works         works (fixed or Auto)
  burst, bracketing                works       works         works (fixed or Auto,
                                                             also in P)
  EXIF, CR2 and DNG of each frame  works       works         works
  manual lens (no contacts)        -           not tested    -
Av is clamped to the lens range; a lens without contacts is not clamped.

---- Memory browser and MMU ----
Memory map, from the MMU tables at runtime (GM1.01A):

  0x00000000-0x00000fff  fault: NULL pointer guard, any access is a
                         data abort
  0x00001000-0x3fffffff  normal, cached, RW, PA = VA: the 1 GB of RAM
  0x40000000-0xbfffffff  normal, non-cacheable, RW, PA = VA: the
                         uncached view of RAM (mirrored by the memory
                         controller at 0x40000000), plus the Zico area
                         from 0x80000000
  0xc0000000-0xdeffffff  device, XN, with gaps: I/O registers (L2 cache
                         controller at 0xc1100000, GPIOs at 0xd2.. and
                         0xd5..)
  0xdf000000-0xdfffffff  normal, cached, RW: TCM, fast on-chip memory
                         holding the boot code copied to 0xdffc4900
  0xe0000000-0xe7ffffff  normal, cached, read-only: ROM, firmware code
                         and the MMU tables
  0xe8000000-            strongly ordered or read-only: other flash and
                         boot areas

The MMU tables are in ROM (TTBR1 0xe0000000, TTBR0 0xe0004800 for core
0 and 0xe0004880 for core 1), and the first MB uses an L2 table in ROM
(0xe0004400), so the firmware fixes this layout. Hence MINRAMADDR =
0x1000 and MAXRAMADDR = 0x3fffffff.

MINRAMADDR keeps the memory browser and the memory dump from reading
the first page.
********************************

02 - Installation

To install CHDK on your Canon P&S camera,  you need to know the model number and firmware version of your cameras in order to get the right version of CHDK for your camera  Details on how to determine this can be found here :

http://chdk.fandom.com/wiki/Downloads


Once you have the correct CHDK installation file for your camera,  you need to prepare and load your camera's SD card with CHDK.  The best method for doing this depends on how you intend to use your camera and the date your particular carmera was released.  Details can be found here :

http://chdk.fandom.com/wiki/Prepare_your_SD_card

Once you have correctly loaded CHDK,  you can refer to the following section for instructions on how to use CHDK.

****************************************

03 - FAQ

1. What is CHDK?

    CHDK is not just one thing! The term CHDK refers to free software currently available for many (but not all) Canon PowerShot compact digital cameras that you can load onto your camera's memory card to give your camera greatly enhanced capabilities. 

2. Am I likely to be interested in CHDK?

    The enhanced capabilities that CHDK provides are most likely to be of interest to experienced photographers - if you believe that your Canon PowerShot camera already has more features than you will ever need, you probably won't be interested in CHDK. 

3. Is CHDK safe to use?

    Yes CHDK is experimental and has risks, but with tens of thousands of happy users it can generally be considered safe. CHDK doesn't make any actual changes to your camera. If you delete the CHDK software from your memory card, or if you choose not to activate the CHDK software on the card (or remove and replace the batteries), then the camera will behave absolutely normally - nothing has been (or ever is) changed, so the warranty is not affected. 

4. How does CHDK work?

    CHDK makes use of the microprocessor that controls the camera (every digital camera contains a microprocessor) to act as a programmable computer that provides the extra capabilities. 

5. What extra capabilities does CHDK provide?

    The current set of extra capabilities fall into six categories:

        a. Enhanced ways of recording images - you can capture still pictures in RAW format (as well as JPEG), and for video images you can have increased recording time and length (1 hour or 2 GB), and a greatly increased range of compression options. 
        b. Additional data displays on the LCD screen - histogram, battery life indicator, depth of field, and many more. 
        c. Additional photographic settings that are not available on the camera by itself - longer exposure times (up to 65 seconds), faster shutter speeds (1/25,000 sec, and faster in some cases), automatic bracketing of exposure, etc. 
        d. The ability for the camera to run programs ('scripts', written in a micro-version of the BASIC language) stored on the memory card - these programs allow you to set the camera to perform a sequence of operations under the control of the program. For example, a camera can be programmed to take multiple pictures for focus bracketing, or take a picture when it detects that something in the field of view moves or changes brightness. 
        e. The ability to take a picture, or start a program on the memory card, by sending a signal into the USB port - you can use the USB cable to take a picture remotely. 
        f. The ability to do a number of other more useful (and fun) things, such as act as a mini file browser for the memory card, let you play games on the LCD screen, etc. 

6. What else should I know?

    Developers around the world are continuing to add new features to CHDK. Because the idea of using the camera's microprocessor is so flexible, various developers have made different versions of CHDK, and new features continue to be developed - for example, one version of CHDK has features assist in taking stereo photographs, and even allows two cameras to be synchronized to take pictures at the same time (with an accuracy of better than 0.1 milliseconds, providing they are the same camera model). 

The best place to find out more about CHDK is to follow the CHDK wiki  ( http://chdk.fandom.com/wiki/CHDK ) and CHDK user forum ( http://chdk.setepontos.com/ ).




********************************

04 - URLs, Links


For more information visit the following links:

CHDK Forum :                    http://chdk.setepontos.com/index.php

CHDK Wiki:                      http://chdk.fandom.com/wiki/CHDK
CHDK Wiki FAQ:                  http://chdk.fandom.com/wiki/FAQ

CHDK Features :                 http://chdk.fandom.com/wiki/CHDK_User_Manual#Introduction
CHDK in Brief :                 http://chdk.fandom.com/wiki/CHDK_in_Brief
CHDK User Quick Start Guide :   http://chdk.fandom.com/wiki/CHDK_User_Quick_Start_Guide.pdf
CHDK User Manual :              http://chdk.fandom.com/wiki/CHDK_User_Manual
CHDK for Dummies :              http://chdk.fandom.com/wiki/CHDK_for_Dummies
CHDK Installation Guide :       http://chdk.fandom.com/wiki/File:CHDK_Installation_Guide.pdf

One Page Users Guide :          http://chdk.fandom.com/wiki/One_Page_Ultra-Quick_Users_Guide

Prepare Your SD Card :          http://chdk.fandom.com/wiki/Prepare_your_SD_card




*********************************

05 - GPL


/*
 * This file is part of CHDK.
 * Copyright (C) 2008 The CHDK Team
 * CHDK - CHDK Wiki
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA,
 * 02110-1301  USA
 */

*********************************

06 - uBASIC copyright notice

CHDK contains a modified version of Adam Dunkels uBASIC. 

The following notice applies to the original uBASIC code:

Copyright (c) 2006, Adam Dunkels
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.
3. Neither the name of the author nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
SUCH DAMAGE.

