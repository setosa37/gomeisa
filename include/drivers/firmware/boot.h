#ifndef _DRIVERS_FIRMWARE_BOOT_H
#define _DRIVERS_FIRMWARE_BOOT_H

#include "gomeisa/types.h"
#include "kernel/boot_info.h"

/* from gomeisa/types.h
 * paddr_t
 */

/* from kernel/boot_info.h
 * enum firmware_info_type
 * enum mem_type
 */

struct mem_reservation_table
{
  uint64_t base;
  uint64_t size;
  enum mem_type memtype;
  struct mem_reservation_table *next;
};

/* defined in drivers/firmware/boot.c */
void firmware_parse_early(paddr_t, enum firmware_info_type);
void mem_region_insert(struct mem_region *, struct mem_region, uint16_t *);
void reserve_self_and_tables(struct mem_region *, uint16_t *, const struct mem_reservation_table *);

/* defined in drivers/firmware/boot.c */
extern struct early_boot_info early_boot_info;

#endif
