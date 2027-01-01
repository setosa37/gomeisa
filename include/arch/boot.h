#ifndef _ARCH_BOOT_H
#define _ARCH_BOOT_H

#include "gomeisa/types.h"

/* defined in arch/ARCH/setup.c, used in kernel/kmain.c */
extern uint32_t boot_cpu_id;
extern paddr_t firmware_info_pa;

#endif /* _ARCH_BOOT_H */
