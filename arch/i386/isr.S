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
        movw $0x10, %ds
        movw $0x10, %es
        movw $0x10, %fs
        movw $0x10, %gs

        /* Stack Alignment :D */
        movl %esp, %ebx
        andl $-16, %esp
        subl $12, %esp
        pushl %ebx
        
        call trap_handler /* defined in arch/i386/trap.c */

        /* %ebx should be preserved by i386 ABI */
        movl %ebx, %esp

        popl %gs
        popl %fs
        popl %es
        popl %ds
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


/* ISR generator */
.macro ISR_AUTO num
.if (\num == 8) || (\num == 10) || (\num == 11) || (\num == 12) || \
    (\num == 13) || (\num == 14) || (\num == 17) || (\num == 21)
    ISR_ERR \num
.else
    ISR_NOERR \num
.endif
.endm

.section .text
.set i, 0
.rept 256
    ISR_AUTO \i
    .set i, i + 1
.endr

/* make isr table */
.section .rodata
.global isr_table
isr_table:
.set i, 0
.rept 256
    .long isr_\i
    .set i, i + 1
.endr

/* explicit end .rodata section */
.section .text
