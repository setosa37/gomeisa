#ifndef _DRIVERS_FIRMWARE_BOOT_H
#define _DRIVERS_FIRMWARE_BOOT_H

#include "gomeisa/types.h"
#include "kernel/boot_info.h"

/* from gomeisa/types.h
 * paddr_t
 */

/* from kernel/boot_info.h
 * enum firmware_info_type
 */

/* defined in drivers/firmware/boot.c */
void firmware_parse_early(paddr_t, enum firmware_info_type);

/* defined in drivers/firmware/boot.c */
extern struct early_boot_info early_boot_info;

#endif
