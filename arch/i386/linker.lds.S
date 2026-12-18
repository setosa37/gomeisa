#include "generated/kconfig.h"

/* from generated/kconfig.h:
 * CONFIG_*
 */


/* This code generates linker.lds in compile time. */
OUTPUT_FORMAT("elf32-i386")
OUTPUT_ARCH("i386")
ENTRY(_start)

#ifndef CONFIG_MMU
#define LOAD_OFFSET CONFIG_PHYS_RAM_BASE
#endif

/* TODO: support MMU */

SECTIONS
{
        . = LOAD_OFFSET;

        .text : {
                KEEP(*(.multiboot))
                *(.text.boot)
                *(.text .text.*)
        }

        .rodata : {
                *(.rodata .rodata.*)
        }

        .data : {
                *(.data .data.*)
        }
        
        .initcall : ALIGN(4) {
                __initcall_start = .;
                KEEP(*(.initcall1.init))
                __initcall1_start = .;
                KEEP(*(.initcall6.init))
                __initcall_end = .;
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
