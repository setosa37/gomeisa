#include "generated/kconfig.h"

/* from arch/i386/linker.lds:
 * __bss_start
 * __bss_end
 * __stack_top
 */

.set MULTIBOOT_MAGIC, 0x1BADB002
.set MULTIBOOT_FLAGS, 0x00000003
.set MULTIBOOT_CHECKSUM, -(MULTIBOOT_MAGIC + MULTIBOOT_FLAGS)

.section .multiboot, "a" /* allocatable */
.align 4
        .long MULTIBOOT_MAGIC
        .long MULTIBOOT_FLAGS
        .long MULTIBOOT_CHECKSUM

.section .text.boot, "ax" /* allocatable, executable */
.global _start
.type _start, @function
.extern setup /* defined in arch/i386/setup.c */

/* assumed context:
 * only this core is awake (by multiboot1)
 * core is in Ring 0 Protected Mode (by multiboot1)
 * MMU is off (by multiboot1)
 * %eax is multiboot magic
 * %ebx is firmware_info_pa
 */

_start:
        cli /* prevent interrupt while booting */
        cld /* for rep */

        /* stack initialize */
        movl $__stack_top, %esp
        xorl %ebp, %ebp
        
        /* Stack Alignment :D */
        andl $-16, %esp
        subl $8, %esp

        pushl %ebx
        pushl %eax

        /* rep stosl:
         * start at edi, for ecx times, store dword eax to edi
         */
        movl $__bss_start, %edi
        movl $__bss_end, %ecx
        subl %edi, %ecx
        shrl $2, %ecx
        xorl %eax, %eax
        rep stosl

        call setup /* defined in arch/i386/setup.c */
halt:
        hlt
        jmp halt
