#ifndef _DRIVERS_FIRMWARE_EARLY_H
#define _DRIVERS_FIRMWARE_EARLY_H

#include <stddef.h>
#include <stdint.h>
#include "generated/kconfig.h"

/* from generated/kconfig.h
 * CONFIG_*
 */

enum mem_type
{
  MEM_USABLE=0,
  MEM_RECLAIMABLE,
  MEM_RESERVED,
};

struct mem_region
{
  uint32_t base;
  uint32_t size;
  uint8_t memtype;
};

struct early_boot_info
{
  struct mem_region mem_regions[CONFIG_EARLY_MEM_REGION_MAX_COUNT];
  uint16_t num_mem_regions;

  char cmdline[CONFIG_EARLY_CMDLINE_MAX_LEN];
};

enum firmware_info_type
{
  FIRMWARE_INFO_ACPI=0,
  FIRMWARE_INFO_DTB,
};

#endif
