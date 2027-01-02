# Host-executed ARM unit tests for CHDK.
#
# Each tests/**/test_*.c is built into its own standalone ELF and run under
# QEMU user mode with ARM semihosting (rdimon.specs) for printf/exit codes.

TOP := ..

# PLATFORM is a mandatory input for build/test targets. test-all discovers
# platforms itself and clean does not need one.
ifeq ($(strip $(MAKECMDGOALS)),)
REQUIRE_PLATFORM := 1
else ifeq ($(filter test-all clean,$(MAKECMDGOALS)),)
REQUIRE_PLATFORM := 1
endif

ifeq ($(REQUIRE_PLATFORM),1)
  ifeq ($(strip $(PLATFORM)),)
  $(error PLATFORM is not set; pass PLATFORM=<camera>, e.g. make -C tests PLATFORM=m6)
  endif
endif

ifeq ($(strip $(PLATFORM)),)
  # Only platform-independent goals (test-all, clean) are being parsed.
  PLATFORMSUB :=
  CFLAGS :=
else
  PLATFORM_SUBS := $(notdir $(patsubst %/makefile.inc,%,$(wildcard $(TOP)/platform/$(PLATFORM)/sub/*/makefile.inc)))

  ifeq ($(words $(PLATFORM_SUBS)),0)
    $(error No firmware folder found under $(TOP)/platform/$(PLATFORM)/sub)
  endif

  ifeq ($(strip $(PLATFORMSUB)),)
    ifneq ($(words $(PLATFORM_SUBS)),1)
      $(error PLATFORM=$(PLATFORM) has multiple firmware folders ($(PLATFORM_SUBS)); pass PLATFORMSUB=<fw>)
    endif
    PLATFORMSUB := $(PLATFORM_SUBS)
  else ifeq ($(filter $(PLATFORMSUB),$(PLATFORM_SUBS)),)
    $(error PLATFORMSUB=$(PLATFORMSUB) not found for PLATFORM=$(PLATFORM); available: $(PLATFORM_SUBS))
  endif

  # Reuse CHDK's own build rules: camera makefile.inc, arm_rules.inc and
  # makefile_cam.inc define CC, CFLAGS and the target architecture.
  topdir := $(TOP)/
  include $(TOP)/makefile_cam.inc
endif

CC ?= arm-none-eabi-gcc

# Prefer a qemu-arm found in PATH (e.g. latest user-local build) over host
# qemu-arm-static; either works. -B avoids low-address mmap failures with
# strict mmap_min_addr on some hosts.
QEMU ?= $(shell command -v qemu-arm 2>/dev/null || command -v qemu-arm-static 2>/dev/null)
QEMU_FLAGS ?= -B 0x40000000
# Derive QEMU's CPU from the flags CHDK generated for this camera.
QEMU_CPU ?= $(if $(findstring -march=armv7-a,$(CFLAGS)),cortex-a9,$(if $(findstring -march=armv7-r,$(CFLAGS)),cortex-r5,arm926))

ifeq ($(QEMU),)
$(error qemu-arm/qemu-arm-static not found)
endif

BUILD_DIR := build/$(PLATFORM)-$(PLATFORMSUB)

TEST_CFLAGS := $(CFLAGS) -DUNIT_TEST -DUNITY_EXCLUDE_STDINT_H \
	-Iunity -Imocks -Iplatform/$(PLATFORM) \
	-ffunction-sections -fdata-sections -g

MOCK_SRCS := $(wildcard mocks/*.c) \
	$(wildcard platform/$(PLATFORM)/mock_*.c) \
	$(wildcard platform/$(PLATFORM)/sub/$(PLATFORMSUB)/mock_*.c)
MOCK_OBJS := $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(MOCK_SRCS))
UNITY_OBJ := $(BUILD_DIR)/obj/unity/unity.o

CORE_SRCS := $(wildcard core/test_*.c)
MODULE_SRCS := $(wildcard modules/test_*.c)
PLATFORM_SRCS := $(wildcard platform/$(PLATFORM)/test_*.c) \
	$(wildcard platform/$(PLATFORM)/sub/$(PLATFORMSUB)/test_*.c)

CORE_ELFS := $(patsubst %.c,$(BUILD_DIR)/%.elf,$(CORE_SRCS))
MODULE_ELFS := $(patsubst %.c,$(BUILD_DIR)/%.elf,$(MODULE_SRCS))
PLATFORM_ELFS := $(patsubst %.c,$(BUILD_DIR)/%.elf,$(PLATFORM_SRCS))

.PHONY: all test test-core test-modules test-platform test-all clean

all: test

define run_test_recipe
	@QEMU='$(QEMU)' QEMU_FLAGS='$(QEMU_FLAGS)' QEMU_CPU='$(QEMU_CPU)' \
	PLATFORM='$(PLATFORM)' PLATFORMSUB='$(PLATFORMSUB)' \
	bash run_tests.sh $(1)
endef

test: $(CORE_ELFS) $(MODULE_ELFS) $(PLATFORM_ELFS)
	$(call run_test_recipe,$(CORE_ELFS) $(MODULE_ELFS) $(PLATFORM_ELFS))

UNITY_ARCH_FLAGS := $(filter -m%,$(CFLAGS))
$(UNITY_OBJ): unity/unity.c unity/unity.h unity/unity_internals.h
	@mkdir -p $(dir $@)
	$(CC) $(UNITY_ARCH_FLAGS) -DUNIT_TEST -DUNITY_EXCLUDE_STDINT_H -Iunity -ffunction-sections -fdata-sections -g -O0 -c $< -o $@

# Use static pattern rules so CHDK's build_rules.inc generic %.o / %.elf
# implicit rules cannot take precedence.
$(MOCK_OBJS): $(BUILD_DIR)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(TEST_CFLAGS) -MMD -MP -MF $(@:.o=.d) -c $< -o $@

ALL_ELFS := $(CORE_ELFS) $(MODULE_ELFS) $(PLATFORM_ELFS)

# Every test_*.c has its own main(); mocks and Unity are compiled once and
# linked into each ELF so test executables remain isolated.
ifneq ($(ALL_ELFS),)
$(ALL_ELFS): $(BUILD_DIR)/%.elf: %.c $(MOCK_OBJS) $(UNITY_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(TEST_CFLAGS) -MMD -MP -MF $(@:.elf=.d) -Wl,--gc-sections -Wl,--wrap=free --specs=rdimon.specs $< $(MOCK_OBJS) $(UNITY_OBJ) -lm -o $@
endif

ALL_DEPS := $(patsubst %.o,%.d,$(MOCK_OBJS)) $(patsubst %.elf,%.d,$(ALL_ELFS))
-include $(ALL_DEPS)

test-core: $(CORE_ELFS)
	$(call run_test_recipe,$(CORE_ELFS))

test-modules: $(MODULE_ELFS)
	$(call run_test_recipe,$(MODULE_ELFS))

test-platform: $(PLATFORM_ELFS)
	$(call run_test_recipe,$(PLATFORM_ELFS))

# Runs every platform that has a tests/platform/<cam>/sub/<fw> tree.
test-all:
	@set -e; found=0; \
	for fwdir in platform/*/sub/*; do \
		[ -d "$$fwdir" ] || continue; \
		found=1; \
		cam=$$(basename $$(dirname $$(dirname "$$fwdir"))); \
		sub=$$(basename "$$fwdir"); \
		echo "=== test $$cam / $$sub ==="; \
		$(MAKE) test PLATFORM=$$cam PLATFORMSUB=$$sub; \
	done; \
	if [ "$$found" -eq 0 ]; then echo "No platform test trees found"; exit 1; fi

clean:
	rm -rf build
