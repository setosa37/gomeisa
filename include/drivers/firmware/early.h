#ifndef _DRIVERS_FIRMWARE_EARLY_H
#define _DRIVERS_FIRMWARE_EARLY_H

#include <stddef.h>
#include <stdint.h>
#include "generated/kconfig.h"

/* from generated/kconfig.h
 * CONFIG_*
 */

enum early_mem_type
{
  EARLY_MEM_USABLE=1,
  EARLY_MEM_RESERVED,
  EARLY_MEM_ACPI_RECLAIMABLE,
};

struct early_mem_region
{
  uint32_t base;
  uint32_t size;
  enum early_mem_type memtype;
};

struct early_boot_info
{
  struct early_mem_region mem_regions[CONFIG_EARLY_MEM_REGION_MAX_COUNT];
  uint16_t num_mem_regions;

  char cmdline[CONFIG_EARLY_CMDLINE_MAX_LEN];
};

#endif
