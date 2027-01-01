#ifndef _DRIVERS_FIRMWARE_DTB_H
#define _DRIVERS_FIRMWARE_DTB_H

#include "kernel/boot_info.h"

/* from kernel/boot_info.h
 * struct early_boot_info
 */

/* defined in drivers/firmware/dtb/early.c */
int dtb_early_scan(struct early_boot_info *, const void *);

#endif
