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
        __kernel_start = .;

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
        
        .init : ALIGN(0x1000) {
                __init_start = .;

                KEEP(*(.init.text))
                . = ALIGN(4);

                __initparam_start = .;
                KEEP(*(.init.initparam1))
                __initparam1_end = .;
                KEEP(*(.init.initparam6))
                __initparam6_end = .;

                __initcall_start = .;
                KEEP(*(.init.initcall1))
                __initcall1_end = .;
                KEEP(*(.init.initcall6))
                __initcall_end = .;
        }
        . = ALIGN(0x1000);
        __init_end = .;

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

        __kernel_end = .;
}
