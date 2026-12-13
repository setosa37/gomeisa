MAJOR_VERSION = 0
MINOR_VERSION = 0
PATCH_VERSION = 0
PRE_RELEASE = alpha1

# THIS IS STUB! TODO: make DEFINES configurable
CONFIGS := \
	ARCH_RV32 \
	CONFIG_PHYS_RAM_BASE=0x80000000 \
	CONFIG_UART_BASE=0x10000000 \
	CONFIG_KERNEL_STACK_SIZE=0x4000 \
	CONFIG_RV_M_MODE

KERNEL_NAME = kernel-$(MAJOR_VERSION).$(MINOR_VERSION).$(PATCH_VERSION)$(if $(PRE_RELEASE),-$(PRE_RELEASE))

# TODO: make CROSS_COMPILE more comfortable
CROSS_COMPILE ?= riscv64-elf-
ARCH ?= riscv32

CC := $(CROSS_COMPILE)gcc
CPP := $(CROSS_COMPILE)cpp
LD := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
SIZE := $(CROSS_COMPILE)size

# TODO: make QEMU configuration more comfortable
QEMU ?= qemu-system-riscv32

OUTPUT_DIR ?= build
KCONFIG_H := $(OUTPUT_DIR)/include/generated/kconfig.h

LDS_SRC := arch/$(ARCH)/linker.lds.S
LDS_GEN := $(OUTPUT_DIR)/linker.lds
TARGET_ELF := $(OUTPUT_DIR)/$(KERNEL_NAME).elf
TARGET_MAP := $(OUTPUT_DIR)/$(KERNEL_NAME).map
TARGET_BIN := $(OUTPUT_DIR)/$(KERNEL_NAME).bin

ASM_SRCS := $(filter-out $(LDS_SRC), $(wildcard arch/$(ARCH)/*.S))
C_SRCS   :=	$(wildcard arch/$(ARCH)/*.c) \
			$(wildcard kernel/*.c) \
			$(wildcard drivers/*/*.c) \
			$(wildcard lib/*.c)

OBJS := $(patsubst %.S,$(OUTPUT_DIR)/%.S.o,$(ASM_SRCS)) \
		$(patsubst %.c,$(OUTPUT_DIR)/%.c.o,$(C_SRCS))
DEPS := $(OBJS:.o=.d)

CPPFLAGS := -Iinclude -I$(OUTPUT_DIR)/include -include $(KCONFIG_H) -MMD -MP
# THIS IS STUB! TODO: make ARCHFLAGS, CFLAGS, ASFLAGS, LDFLAGS configurable
# THIS IS STUB! TODO: make RISC-V ARCHFLAGS don't force m option
ARCHFLAGS := -march=rv32imac_zicsr_zifencei -mabi=ilp32
CFLAGS := -std=c99 -ffreestanding -fno-builtin -fno-pic -nostdlib -Wall -Wextra $(ARCHFLAGS) $(CPPFLAGS)
ASFLAGS := $(ARCHFLAGS) $(CPPFLAGS)
LDFLAGS := -m elf32lriscv -T $(LDS_GEN) -Map=$(TARGET_MAP)

.PHONY: all clean disasm size

all: $(TARGET_ELF) $(TARGET_BIN)
# THIS IS STUB! TODO: make $(LDS_GEN) rule configurable
$(LDS_GEN): $(LDS_SRC) $(KCONFIG_H) | $(OUTPUT_DIR)
	$(CC) -E -P $(ARCHFLAGS) -Iinclude -I$(OUTPUT_DIR)/include -include $(KCONFIG_H) $< -o $@
$(OUTPUT_DIR)/%.S.o: %.S $(KCONFIG_H)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@
$(OUTPUT_DIR)/%.c.o: %.c $(KCONFIG_H)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(TARGET_ELF): $(OBJS) $(LDS_GEN)
	$(LD) $(LDFLAGS) $(OBJS) -o $@
	$(SIZE) $@
$(TARGET_BIN): $(TARGET_ELF)
	$(OBJCOPY) -O binary $< $@
$(KCONFIG_H): Makefile | $(OUTPUT_DIR)
	@mkdir -p $(dir $@)
	@echo "/* Auto generated kconfig header by Makefile */" > $@
	@echo "#ifndef __GENERATED_KCONFIG_H" >> $@
	@echo "#define __GENERATED_KCONFIG_H" >> $@
	@$(foreach cfg,$(CONFIGS), \
		echo "#define $(subst =, ,$(cfg))" >> $@;)
	@echo "#endif" >> $@

# STUB! TODO: make qemu run option configurable
run: $(TARGET_ELF)
	$(QEMU) -machine virt -m 128M -nographic -bios none -kernel $(TARGET_ELF)

disasm: $(TARGET_ELF)
	$(OBJDUMP) -d -S $< > $(OUTPUT_DIR)/$(KERNEL_NAME).asm
size: $(TARGET_ELF)
	$(SIZE) $<
clean:
	rm -rf $(OUTPUT_DIR)
$(OUTPUT_DIR):
	mkdir -p $@
-include $(DEPS)
