#ifndef _ASM_I386_IO_H
#define _ASM_I386_IO_H

#include "gomeisa/types.h"

/* from gomeisa/types.h:
 * vaddr_t
 */

static inline uint8_t _readb(vaddr_t addr)
{
    return *(volatile uint8_t *)addr;
}

static inline void _writeb(vaddr_t addr, uint8_t val)
{
    *(volatile uint8_t *)addr = val;
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t val;
    __asm__ volatile ("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

#define ARCH_HAS_PIO 1

#endif
