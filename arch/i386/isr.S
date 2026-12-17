.extern trap_handler /* defined in arch/i386/trap.c */
.global isr_common
isr_common:
        pushal
        pushw %ds
        pushw %es
        pushw %fs
        pushw %gs

        /* GDT setting
         * 0x10 is GDT Kernel Data Section Selector
         */
        movw $0x10, %ax
        movw %ax, %ds
        movw %ax, %es
        movw %ax, %fs
        movw %ax, %gs

        /* Stack Alignment :D */
        movl %esp, %ebx
        andl $-16, %esp
        subl $12, %esp
        pushl %ebx
        
        call trap_handler /* defined in arch/i386/trap.c */

        /* %ebx should be preserved by i386 ABI */
        movl %ebx, %esp

        popw %gs
        popw %fs
        popw %es
        popw %ds
        popal

        addl $8, %esp
        iret

/* ISR generator macro
 * Some Traps pushes their code before jump to ISR :b
 */
.macro ISR_ERR num
.global isr_\num
isr_\num:
        pushl $\num
        jmp isr_common
.endm

.macro ISR_NOERR num
.global isr_\num
isr_\num:
        pushl $0
        pushl $\num
        jmp isr_common
.endm

.altmacro

/* ISR generator */
.macro ISR_AUTO num
.if (\num == 8) || (\num == 10) || (\num == 11) || (\num == 12) || (\num == 13) || (\num == 14) || (\num == 17) || (\num == 21)
            ISR_ERR \num
.else
        ISR_NOERR \num
.endif
.endm

.section .text
.set i, 0
.rept 256
        ISR_AUTO %i
        .set i, i + 1
.endr

/* make isr table */
.section .rodata

.macro MAKE_ISR_TABLE i
        .long isr_\i
.endm

.global isr_table
isr_table:
.set i, 0
.rept 256
        MAKE_ISR_TABLE %i
        .set i, i + 1
.endr

.noaltmacro

/* explicit end .rodata section */
.section .text
