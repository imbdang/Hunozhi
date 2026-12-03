
SDK_PATH ?= ../sdk

ROOT_DIR := $(SDK_PATH)
BUILD_DIR := build

include $(SDK_PATH)/utils/common_head.mk

# partition=max: m_asr/trace.c (debug log) reads library statics by their
# .lto_priv.0 names, which only exist when LTO splits a static from its users.
LTO_OPTION := -flto -flto-partition=max

SECONDARY_FLASH := ../firmware/user_code/[0]code.bin
SECONDARY_LIST := $(BUILD_DIR)/$(PROJECT_NAME).lst


LIBS := -lm

include $(SDK_PATH)/utils/common_flags.mk

C_FLAGS += -DCI_CONFIG_FILE=\"app_config.h\"
# C_FLAGS += -DCORE_ID=0 -Werror

TS := $(shell echo $(patsubst ^+*, ,$(subst T, ,$(shell echo `date -Iseconds`))) | head -c19)
C_FLAGS += -DCOMPILE_TIME="\"$(TS)\""

# enum only cost 1 byte
C_FLAGS += -fshort-enums
S_FLAGS += -I../../user -I$(SDK_PATH)/components -I$(SDK_PATH)/driver/ci13lc_chip_driver/inc
LD_FLAGS += -march=rv32imafc -mabi=ilp32f -mcmodel=medlow -msmall-data-limit=8 -msave-restore -mfdiv $(O_OPTION) -fmessage-length=0	$(LTO_OPTION)
LD_FLAGS += -fsigned-char -ffunction-sections -fdata-sections -fno-common -fno-delete-null-pointer-checks -fno-unroll-loops
LD_FLAGS += -T "ci13lc.lds" -nostartfiles -Xlinker --gc-sections -Wl,-Map,"$(BUILD_DIR)/$(PROJECT_NAME).map" --specs=nano.specs #-Wl,-no-relax

include $(SDK_PATH)/utils/romlib_api.mk

LD_FLAGS += -L$(SDK_PATH)/$(LIBS_PATH) -L$(SDK_PATH)/components/freertos/portable/GCC
LD_FLAGS += -L$(SDK_PATH)/components/asr/decoder -L$(SDK_PATH)/utils

all: secondary-outputs

# Convenience: clean + build in one command (replaces the CI-Tool build button).
# Run from a terminal that has the toolchain on PATH (the VSCode integrated
# terminal does, via .vscode/settings.json), or use vendor\project_file\build.bat.
.PHONY: rebuild
rebuild:
	$(MAKE) clean
	$(MAKE) all



ifneq ($(MAKECMDGOALS), clean)
-include $(BUILD_DIR)/source_file.mk
endif



$(BUILD_DIR)/$(PROJECT_NAME).elf: $(OBJS) $(USER_OBJS) build/source_file.mk $(LIB_FILES) ci13lc.lds
	@echo 'Building target: $@'
	@echo 'Invoking: GNU RISC-V Cross C++ Linker'
	$(CC_PREFIX)$(LD) $(LD_FLAGS) -o "$(BUILD_DIR)/$(PROJECT_NAME).elf" $(OBJS) $(USER_OBJS) $(LIBS)
	@echo 'Finished building target: $@'
	@echo ' '

# FORCE: always regenerate. A code.bin with a future mtime (clock/timezone skew)
# would otherwise look newer than the ELF and stale code would be packed.
$(SECONDARY_FLASH): $(BUILD_DIR)/$(PROJECT_NAME).elf FORCE
	@echo 'Invoking: GNU RISC-V Cross Create Flash Image'
	@mkdir -p ../firmware/user_code && $(CC_PREFIX)$(OC) -O binary "$(BUILD_DIR)/$(PROJECT_NAME).elf"  $(SECONDARY_FLASH)
	@$(SDK_PATH)/tools/ci-tool-kit merge user-file -i ../firmware/user_code > /dev/null
	@py=$$(command -v python || command -v python3); \
	if [ -n "$$py" ]; then "$$py" ../tools/check_flash.py ../firmware; \
	else echo "check_flash: python not found, flash layout not checked"; fi
	@echo 'Finished building: $@'
	@echo ' '

$(BUILD_DIR)/$(PROJECT_NAME).lst: $(BUILD_DIR)/$(PROJECT_NAME).elf
	@echo 'Invoking: GNU RISC-V Cross Create Listing'
	$(CC_PREFIX)$(OD) --demangle --disassemble --reloc --wide "$(BUILD_DIR)/$(PROJECT_NAME).elf" > "$(BUILD_DIR)/$(PROJECT_NAME).lst"
	$(CC_PREFIX)$(SIZE) --format=berkeley "$(BUILD_DIR)/$(PROJECT_NAME).elf"
	@echo 'Finished building: $@'
	@echo ' '



secondary-outputs: $(SECONDARY_FLASH) $(SECONDARY_LIST)

.PHONY: FORCE
FORCE:


include $(SDK_PATH)/utils/common_tail.mk

.PHONY: build/objs/main.o
