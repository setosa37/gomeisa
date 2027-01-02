#ifndef _ASM_I386_GDT_IDT_TSS_H
#define _ASM_I386_GDT_IDT_TSS_H

#include "gomeisa/types.h"

/* from gomeisa/types.h
 * vaddr_t
 */

/* defined in arch/i386/gdt_idt_tss.c */
void tss_init(vaddr_t);
void gdt_init(uint16_t);
void gdt_load(uint16_t);
void idt_init(void);
void idt_load(void);
static inline void tss_set_esp(uint16_t, vaddr_t);

#endif
