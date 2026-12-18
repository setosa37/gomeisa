#include "generated/kconfig.h"

/* from generated/kconfig.h:
 * CONFIG_*
 */

/* This code generates linker.lds in compile time. */
OUTPUT_ARCH(riscv)
ENTRY(_start)

#ifndef CONFIG_MMU
 
#ifdef CONFIG_RV_M_MODE
#define LOAD_OFFSET CONFIG_PHYS_RAM_BASE
#else /* CONFIG_RV_M_MODE */
/* for OpenSBI jump offset */
#define LOAD_OFFSET (CONFIG_PHYS_RAM_BASE+0x400000)
#endif /* CONFIG_RV_M_MODE */

#else /* CONFIG_MMU */

/* TODO: support MMU */

#endif /* CONFIG_MMU */

SECTIONS
{
        . = LOAD_OFFSET;

        .text : {
                *(.text.boot)
                *(.text .text.*)
        }
        
        .initcall : ALIGN(4) {
                __initcall_start = .;
                KEEP(*(.initcall1.init))
                __initcall1_end = .;
                KEEP(*(.initcall6.init))
                __initcall_end = .;
        }

        .rodata : {
                *(.rodata .rodata.*)
        }

        .data : {
                *(.data .data.*)
        }

        . = ALIGN(16);
        __bss_start = .;
        .bss : {
                *(.bss .bss.*)
                *(COMMON)
        }
        . = ALIGN(16);
        __bss_end = .;

        . = ALIGN(16);
        . += CONFIG_KERNEL_STACK_SIZE;
        __stack_top = .;
}
