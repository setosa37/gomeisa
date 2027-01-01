#ifndef _ARCH_I386_TRAP_H
#define _ARCH_I386_TRAP_H

#include <stdint.h>

struct trap_frame
{
  /* Segment Registers */
  uint16_t gs;
  uint16_t fs;
  uint16_t es;
  uint16_t ds;

  uint32_t edi;
  uint32_t esi;
  uint32_t ebp;
  uint32_t esp;
  uint32_t ebx;
  uint32_t edx;
  uint32_t ecx;
  uint32_t eax;

  uint32_t vec_no;
  uint32_t err_code;

  uint32_t eip;
  uint32_t cs;
  uint32_t eflags;

  /* For Cross Ring Trap Only! */
  uint32_t user_esp;
  uint32_t user_ss;
};

#endif
