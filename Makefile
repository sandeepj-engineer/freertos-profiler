# ============================================================
# Shell
# ============================================================
# bash + pipefail so that `$(CC) ... | tee log` below still fails the
# build when $(CC) fails, instead of only reflecting tee's exit status.

SHELL       := /bin/bash
.SHELLFLAGS := -o pipefail -c

# ============================================================
# Toolchain
# ============================================================

TOOLCHAIN ?= /home/ubuntu/dev/tools/arm-gnu-toolchain-15.3.rel1-x86_64-arm-none-eabi
TOOLBIN  := $(TOOLCHAIN)/bin

CC      := $(TOOLBIN)/arm-none-eabi-gcc
OBJCOPY := $(TOOLBIN)/arm-none-eabi-objcopy

# ============================================================
# Project
# ============================================================

TARGET      := firmware
CPPCHECK    := cppcheck
FORMAT      := clang-format-21
LDSCRIPT    := STM32F407VGTX_FLASH.ld

# ============================================================
# Source paths (sub-folders are searched automatically)
# ============================================================

SRC_PATHS := \
    codebase/app \
    core/src \
    core/startup \
	codebase/common/src \
	codebase/cortex_m4/src \
	codebase/drivers/src \
	codebase/config/src \
	codebase/platform/src \
	debug/swo

# ============================================================
# Header paths (sub-folders are searched automatically)
# ============================================================

INC_PATHS := \
    codebase/app \
	codebase/common/inc \
	codebase/cortex_m4/inc \
	codebase/device/inc/regs \
	codebase/device/inc \
	codebase/drivers/inc \
	codebase/config/inc \
	codebase/platform/inc

# ============================================================
# Discovery
# ============================================================
# Folders that don't exist are skipped.

SRC_DIRS := $(shell find $(wildcard $(SRC_PATHS)) -type d)
INC_DIRS := $(shell find $(wildcard $(INC_PATHS)) -type d)

C_SRCS := $(foreach d,$(SRC_DIRS),$(wildcard $d/*.c))
S_SRCS := $(foreach d,$(SRC_DIRS),$(wildcard $d/*.s))

INCLUDES := $(addprefix -I,$(INC_DIRS))

# NOTE: if main.c or the startup file call any HAL functions or SystemInit(),
# the relevant stm32f4xx_hal_*.c sources and system_stm32f4xx.c must be in
# one of the source paths, or the link step fails with "undefined reference".

# cppcheck and clang-format can't parse assembly, so only feed them C sources
CPPCHECK_SRCS := $(C_SRCS)
FORMAT_SRCS   := $(C_SRCS)

# ============================================================
# Output directories
# ============================================================

BUILD_DIR := _builds
BIN_DIR   := $(BUILD_DIR)/_bin
LOG_DIR   := $(BUILD_DIR)/_logs
OBJ_DIR   := $(BUILD_DIR)/_obj

ELF     := $(BIN_DIR)/$(TARGET).elf
FW_BIN  := $(BIN_DIR)/$(TARGET).bin
MAP     := $(BIN_DIR)/$(TARGET).map

# One object per source, mirroring the source tree under $(OBJ_DIR)
OBJS := $(addprefix $(OBJ_DIR)/, $(C_SRCS:.c=.o) $(S_SRCS:.s=.o))
DEPS := $(OBJS:.o=.d)

# ============================================================
# CPU / MCU Settings
# ============================================================

CPUFLAGS := \
    -mcpu=cortex-m4 \
    -mfpu=fpv4-sp-d16 \
    -mfloat-abi=hard \
    -mthumb

# ============================================================
# Compiler Flags
# ============================================================

DEFINES := \
    -DDEBUG \
    -DUSE_HAL_DRIVER \
    -DSTM32F407xx

# -MMD -MP: write a .d file next to each .o listing every header it
# included, so editing a header rebuilds only the files that use it.
CFLAGS := \
    $(CPUFLAGS) \
    -std=gnu11 \
    -g3 \
    -O0 \
    $(DEFINES) \
    -ffunction-sections \
    -fdata-sections \
    -fstack-usage \
    -Wall \
    -MMD -MP \
    $(INCLUDES)

# ============================================================
# Linker Flags
# ============================================================

LDFLAGS := \
    $(CPUFLAGS) \
    -T$(LDSCRIPT) \
    --specs=nano.specs \
    --specs=nosys.specs \
    -Wl,-Map=$(MAP) \
    -Wl,--gc-sections

# ============================================================
# Build Rules
# ============================================================

all: $(ELF) $(FW_BIN)

dirs:
	mkdir -p $(BIN_DIR) $(LOG_DIR) $(OBJ_DIR)

# Compile each C file to its own object. The Makefile is a prerequisite so
# changing flags/paths rebuilds everything. Header deps come from the .d files.
$(OBJ_DIR)/%.o: %.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Assembly startup file (run through the preprocessor)
$(OBJ_DIR)/%.o: %.s Makefile
	@mkdir -p $(dir $@)
	$(CC) $(CPUFLAGS) -g3 $(DEFINES) $(INCLUDES) -x assembler-with-cpp -MMD -MP -c $< -o $@

# Order-only prerequisite on `dirs` (the "| dirs") guarantees $(LOG_DIR)
# exists before the log redirection below runs, even if $(ELF) is built
# directly (e.g. `make _builds/_bin/firmware.elf`) or with `make -j`.
# The linker script is a prerequisite so editing it triggers a relink.
$(ELF): $(OBJS) $(LDSCRIPT) Makefile | dirs
	$(CC) $(OBJS) $(LDFLAGS) -o $@ \
	    2>&1 | tee $(LOG_DIR)/build.log

$(FW_BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

# Pull in the generated header dependencies (silently skipped on first build)
-include $(DEPS)

# If a recipe fails after writing its target, delete the half-written file
.DELETE_ON_ERROR:

# ============================================================
# Utilities
# ============================================================

clean:
	rm -rf $(BUILD_DIR)

print:
	@echo "ELF : $(ELF)"
	@echo "BIN : $(FW_BIN)"
	@echo "MAP : $(MAP)"

flash: all
	st-flash write $(FW_BIN) 0x08000000

# ============================================================
# Static Analysis
# ============================================================
# First pass: bug-relevant categories only, fails the build on findings.
# Second pass: style hints only, informational, never fails the build.

cppcheck:
	@$(CPPCHECK) --quiet --enable=warning,performance,portability \
	    --error-exitcode=1 \
	    --inline-suppr \
	    --suppress=missingIncludeSystem \
	    $(DEFINES) \
	    $(INCLUDES) \
	    $(CPPCHECK_SRCS)
	@$(CPPCHECK) --quiet --enable=style \
	    --inline-suppr \
	    --suppress=missingIncludeSystem \
	    --suppress=unusedFunction \
	    $(DEFINES) \
	    $(INCLUDES) \
	    $(CPPCHECK_SRCS)

format:
	@$(FORMAT) -i $(FORMAT_SRCS)

.PHONY: all dirs clean print flash cppcheck format