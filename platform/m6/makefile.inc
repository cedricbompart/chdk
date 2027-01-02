THUMB_FW=1
ARMV7A=1

PLATFORMID=12997 # from lsusb
PLATFORMOS=dryos
PLATFORMOSVER=59
DIGIC = 70

# values for ARAM, as on the G7X II (same values in this firmware):
# AdditionAgentRAM_FW @0xe03a5183 loads to 0x006ce000 and limits the size to 0x22000;
# finsig misses them because this firmware compares the size as 64 bit
ARAM_HEAP_START=0x006ce000
ARAM_HEAP_SIZE=0x00022000

# Force ARAM on, but don't load CHDK in ARAM, because size is marginal for core (as on the G7X II)
override OPT_ARAM_MALLOC=1
override OPT_CHDK_IN_ARAM=

# No EXMEM heap (unlike the G7X II): a 4 MB pool 0 block taken at startup breaks the firmware's
# EXMEM_PIPELINE (type 0x13) placement check -> ASSERT ExMemMan.c line 1267 (0x4f3, @0xe00746d0) on half press

MEMBASEADDR=0x8000
ROMBASEADDR=0xE0000000

MAXRAMADDR = 0x3fffffff
# the firmware leaves the first page unmapped (NULL pointer guard)
MINRAMADDR = 0x1000

NEED_ENCODED_DISKBOOT=19
KEYSYS=d7
FI2FLAGS=W

# next line is for the compatibility check, as comment
# PLATFORMID @ 0xe1f20270
# below 2 commented lines are used by tools/compatbuilder.sh
# BLINK_LED_CONTROL=5
# BLINK_LED_GPIO=0xD20801E0

# draw YUV directly into the firmware bitmap buffers, as the 2022 overlays did
# (trunk defaults DIGIC 6+ to RGBA, but this port has no RGBA layer hook yet)
CAM_DRAW_YUV=1

# DIGIC 7 has a dual-issue Cortex-A9: tune for it and let GCC run the second
# instruction scheduling pass (-fno-schedule-insns2 is only a legacy workaround).
# arm_rules.inc clears CFLAGS after makefile.inc is included, so pass it via
# PLATFORM_CFLAGS, which arm_rules.inc appends.
PLATFORM_CFLAGS+=-mtune=cortex-a9
OPT_SCHEDULE_INSNS2=1
PLATFORM_OBJS=black_level.o
