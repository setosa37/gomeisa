MAJOR_VERSION = 0
MINOR_VERSION = 0
PATCH_VERSION = 0
PRE_RELEASE = alpha1
KERNEL_NAME = kernel-$(MAJOR_VERSION).$(MINOR_VERSION).$(PATCH_VERSION)$(if $(PRE_RELEASE),-$(PRE_RELEASE))

# TODO: make DEFINES configuration more comfortable
CONFIGS ?= \
	ARCH_RV32 \
	CONFIG_PHYS_RAM_BASE=0x80000000 \
	CONFIG_UART_BASE=0x10000000 \
	CONFIG_KERNEL_STACK_SIZE=0x4000 \
	CONFIG_RV_M_MODE

ARCH ?= riscv32
# TODO: make CROSS_COMPILE configuration more comfortable
CROSS_COMPILE ?= riscv64-elf-
# TODO: make QEMU configuration more comfortable
QEMU ?= qemu-system-$(ARCH)
CC := $(CROSS_COMPILE)gcc
CPP := $(CROSS_COMPILE)cpp
LD := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
SIZE := $(CROSS_COMPILE)size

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

WNO_UNUSED ?= 1
WNO_FLAGS := $(if $(filter 1,$(WNO_UNUSED)),-Wno-unused-function -Wno-unused-parameter)

INCLUDEFLAGS := -Iinclude -Iarch/$(ARCH)/include -I$(OUTPUT_DIR)/include -include $(KCONFIG_H)
CPPFLAGS := $(INCLUDEFLAGS) -MMD -MP
# TODO: make ARCHFLAGS, CFLAGS, LDMACHINE, QEMUFLAGS configuration more comfortable
# TODO: make RISC-V ARCHFLAGS don't force m option
ARCHFLAGS ?= -march=rv32imac_zicsr_zifencei -mabi=ilp32
LDMACHINE ?= elf32lriscv
CFLAGS ?= -fno-pic
QEMUFLAGS ?= virt -m 128M -nographic -bios none -kernel
LDFLAGS := -m $(LDMACHINE) -T $(LDS_GEN) -Map=$(TARGET_MAP)
ASFLAGS := $(ARCHFLAGS) $(CPPFLAGS)
KCFLAGS := -std=c99 -nostdlib -ffreestanding -fno-builtin -Wall -Wextra -Werror $(WNO_FLAGS) $(CFLAGS) $(ARCHFLAGS) $(CPPFLAGS)

.PHONY: all clean disasm size run

all: $(TARGET_ELF) $(TARGET_BIN)
$(LDS_GEN): $(LDS_SRC) $(KCONFIG_H) | $(OUTPUT_DIR)
	$(CC) -E -P $(ARCHFLAGS) $(INCLUDEFLAGS) $< -o $@
$(OUTPUT_DIR)/%.S.o: %.S $(KCONFIG_H)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@
$(OUTPUT_DIR)/%.c.o: %.c $(KCONFIG_H)
	@mkdir -p $(dir $@)
	$(CC) $(KCFLAGS) -c $< -o $@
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
run: $(TARGET_ELF)
	$(QEMU) -machine $(QEMUFLAGS) $(TARGET_ELF)
disasm: $(TARGET_ELF)
	$(OBJDUMP) -d -S $< > $(OUTPUT_DIR)/$(KERNEL_NAME).asm
size: $(TARGET_ELF)
	$(SIZE) $<
clean:
	rm -rf $(OUTPUT_DIR)
$(OUTPUT_DIR):
	mkdir -p $@
-include $(DEPS)
