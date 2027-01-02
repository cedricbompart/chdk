# EOS M6 (GM1.01A) port development notes

Developer reference for the M6 port; not included in release zips.
User-facing release notes live in `platform/m6/notes.txt`.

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
- DNG black level: read from Canon's per-shot optical-black values, so
  it matches the CR2 ColorData of the same shot. The four 2x2 CFA
  positions get their own BlackLevel values (BlackLevelRepeatDim 2x2),
  covering the R/B-vs-G difference of up to about 10 at
  ISO 12800/25600. A 48-frame dark-frame run (ISO 100-25600, 1/100 and
  4 s) matched ColorData exactly from ISO 320 to ISO 25600, including
  the heated ISO 25600 4 s frames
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
  and DNG show the aperture actually used. With a lens without contacts
  Av is left to Canon (override disabled)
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
- capture modes: scene (Landscape, Portrait, Self Portrait, Close-up,
  Panning, Food, HDR Backlight Control, Sports, Handheld Night Scene),
  creative filters (Fish-eye, Miniature, Toy camera, Soft focus, HDR Art,
  Water painting, Art bold, Grainy B/W) and movie modes (Standard, Manual,
  Time-lapse) can be selected and report the expected Canon mode; all still
  modes save a valid DNG except HDR, Handheld Night Scene, HDR Backlight
  Control and Hybrid Auto, where CHDK raw is disabled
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
- keys and dials: physical AF-frame, AE-lock, INFO/display, M-Fn and Movie
  keys, and both dials, are detected and blocked from Canon while CHDK
  overrides keys; outbound menu open/close, cursor up/down and the other
  keys work from scripts; the rear dial (EDial, around the shutter) changes
  menu tabs and the front dial (SubEDial) moves the menu entry
- filewrite task hook (CAM_HAS_FILEWRITETASK_HOOK): JPG, CR2 and RAW+JPG
  file saves, remote-capture discard of JPG and RAW+JPG, and recovery
  after a discard all work; mode/exposure/image-format restore after the
  camera test passes
- test scripts: hdr.lua, ubtest.bas, mftest.lua, fmath.lua, hooktest.lua,
  setmode.lua, vidtest.lua

known issues:
- the CHDK overlay flickers in record mode, because it still uses the
  YUV overlay (CAM_DRAW_YUV) instead of the RGBA overlay
- no focus control
- the first frame of a CHDK ISO override keeps the black level of the
  ISO set before it (about 2048 from ISO 320 up, 511 up to ISO 250).
  The DNG black level records that pedestal, so the image is right, but
  that frame has about 0.15 stop less highlight headroom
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
- Av bracketing with a manual lens (no contacts)
- lens range at other zoom positions (18-55)
- long exposure noise reduction (dark frame) control
- movie settings, FI2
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
black_level.c          per-shot DNG black levels from Canon's
                       optical-black words (fallback CAM_BLACK_LEVEL)
main.c, wrappers.c     focal length, battery, lens and focus wrappers

Black level:
  Canon keeps the shot's optical-black levels at 0x0015d258 (OrbbenMan.c
  data): word 0 = G1, word 1 = R, word 2 = B, word 3 = G2; only the low
  16 bits are used. The capture firmware updates them before the raw
  hook and blocks in the hook while CHDK processes the raw, so the
  values are stable when CHDK reads them. black_level.c reads the four
  words once, checks each is in CAM_BLACK_LEVEL/2 .. CAM_WHITE_LEVEL/4
  (255..4095 on the M6), and fills the 2x2 DNG levels in R, G1, G2, B
  order. The scalar black level is their half-up mean. If a value is
  missing or out of range, it returns 0 and core uses the fixed
  CAM_BLACK_LEVEL (511). The old masked-border estimate was removed: it
  matched CR2 closely on short exposures but read 20-38 counts high on
  heated ISO 25600 4 s frames.

Capture modes:
  Firmware mode list 0xe09d7ee8 has 29 u16 entries (plus 0xffff), with
  metadata pointers at 0xe09d7f24. Names are from the mode index tables
  0xe068a79c (47 entries) and 0xe068aa38 (movie, 13 entries), name arrays
  0xe068a918/0xe068a9d8 and 0xe068aaa4/0xe068aac0/0xe068aadc, text IDs
  resolved by StrMan sub_e034754e against the English resources at
  0xe17c0000 (IDs 0x2e, 0x4d, 0x6c). The mode-dial event mapping
  sub_e0368e9e gives C1/C2 as 0x104f/0x1050; these are custom modes and
  are left out of CHDK's modemap. The 27 entries in modemap are the 7
  base modes plus 17 scene/creative-filter modes and 3 movie modes.
  MODE_HDR_BACKLIGHT (end of include/modelist.h) is 16461 (HDR Backlight
  Control); MODE_HDR is 8776 (High Dynamic Range creative filter).
  MODE_DISABLE_RAW is set on 8776, 16954 (Handheld Night Scene), 16461 and
  Hybrid Auto (33298): those modes do not produce DNG; all other new
  modes do.

Exposure overrides by scenario (all in sub/expo_override.c):
  scenario                         Tv          Av            ISO
  single shot, script              works       works         works
  single shot, menu override       works       works         works (fixed or Auto)
  burst, menu override             works       works         works (fixed or Auto)
  burst, bracketing                works       works         works (fixed or Auto,
                                                             also in P)
  EXIF, CR2 and DNG of each frame  works       works         works
  manual lens (no contacts)        -           blocked       -
Av is clamped to the lens range; a lens without contacts keeps Canon's Av,
and Av bracketing is ignored too. DNG lens tags are zero/empty for them,
like Canon's files; DNG FNumber still reports Canon's internal f/1.8.
A script `set_av96(v, SET_NOW)` with such a lens is undone at the next shot
start (get_av96()/OSD may show the scripted value until then). CHDK Auto
ISO with min shutter Auto is skipped when the focal length is unknown; fixed
min shutters work.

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
