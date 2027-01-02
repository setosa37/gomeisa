#include "kernel/boot_info.h"
#include "kernel/printk.h"
#include "gomeisa/types.h"
#include "drivers/firmware/dtb.h"
#include "drivers/firmware/mbi.h"
#include "drivers/firmware/boot.h"

/* from kernel/boot_info.h
 * struct early_boot_info
 */

/* from kernel/printk.h
 * pr_info()
 */

/* from gomeisa/types.h
 * paddr_t
 */

/* from drivers/firmware/dtb.h
 * dtb_early_scan()
 */

/* from drivers/firmware/mbi.h
 * multiboot1_mbi_early_scan()
 */

/* STUB */
#include "gomeisa/device.h"

/* STUB */
static struct device_resource early_uart_res[] =
 {
  {
#ifdef ARCH_RV32
   .start = 0x10000000,
   .end = 0x10000000 + 0x100 - 1,
   .flags = DEVICE_IORESOURCE_MEM,
#else
   .start = 0x3F8,
   .end = 0x3FF,
   .flags = DEVICE_IORESOURCE_PIO,
#endif
  }
 };

/* STUB */
static struct device early_uart_dev =
 {
  .name = "ns16550a",
  .num_resources = 1,
  .resource = early_uart_res,
 };

#define PAGE_SIZE 0x1000
#define PAGE_MASK 0x0FFF

#define INSERTION(arr, n, count, target)            \
do {                                                \
  uint32_t _i = (count);                            \
  while (_i --> (n)) { (arr)[_i + 1] = (arr)[_i]; } \
  (count)++; (arr)[(n)] = (target);                 \
} while (0)

#define REMOVE(arr, n, count)                             \
do {                                                      \
  if ((count)) {                                          \
    uint32_t _i = (n);                                    \
    while (++_i < (count)) { (arr)[_i - 1] = (arr)[_i]; } \
    (count)--;                                            \
  }                                                       \
} while (0)

void mem_region_insert_usable(struct mem_region *mem_regions, struct mem_region new_reg, uint16_t *region_count)
{
        uint32_t cur = 0;
      while (cur < *region_count && mem_regions[cur].base < new_reg.base) { cur++; }
      if(cur > 0)
      {
        uint64_t prev_end = (uint64_t)mem_regions[cur - 1].base + (uint64_t)mem_regions[cur - 1].size;
        if (prev_end >= new_reg.base)
        {
          uint64_t new_end = (uint64_t)new_reg.base + (uint64_t)new_reg.size;
          new_end = (prev_end > new_end) ? prev_end : new_end;
        if (new_end >= UINT32_MAX) { new_end = UINT32_MAX + 1ULL - PAGE_SIZE; }
          new_reg.base = mem_regions[cur - 1].base;
          new_reg.size = (uint32_t)(new_end - new_reg.base);
          cur--;
          REMOVE(mem_regions, cur, *region_count);
        }
      }

      while (cur < *region_count)
      {
        uint64_t new_end = (uint64_t)new_reg.base + (uint64_t)new_reg.size;
        if (new_end < mem_regions[cur].base) { break; }
        uint64_t next_end = (uint64_t)mem_regions[cur].base + (uint64_t)mem_regions[cur].size;
        new_end = (next_end > new_end) ? next_end : new_end;
        if (new_end >= UINT32_MAX) { new_end = UINT32_MAX + 1ULL - PAGE_SIZE; }
        new_reg.size = (uint32_t)(new_end - new_reg.base);
        REMOVE(mem_regions, cur, *region_count);
      }
      
      while (*region_count >= CONFIG_EARLY_MEM_REGION_MAX_COUNT)
      {
        uint64_t min_size = new_reg.size;
        int32_t min_idx = -1;
        for (uint32_t i = 0; i < *region_count; i++)
        {
          if (mem_regions[i].size < min_size)
          {
            min_size = mem_regions[i].size;
            min_idx = (int32_t)i;
          }
        }
        
        if (min_idx >= 0)
        {
          REMOVE(mem_regions, min_idx, *region_count);
          if ((uint32_t)min_idx < cur) { cur--; }
        }
        else { goto REGION_DROP; }
      }

      INSERTION(mem_regions, cur, *region_count, new_reg);
      REGION_DROP:;
}

void mem_region_insert_above_usable(struct mem_region *mem_regions, struct mem_region new_reg, uint16_t *region_count)
{
  if (new_reg.size == 0) { return; }
  while (*region_count > CONFIG_EARLY_MEM_REGION_MAX_COUNT - 2)
  {
    uint64_t min_size = UINT64_MAX;
    uint32_t min_idx, usable_count = 0;
    for (uint32_t i = 0; i < *region_count; i++)
    {
      if (mem_regions[i].memtype == MEM_USABLE)
      {
        if (mem_regions[i].size < min_size)
        {
          min_size = mem_regions[i].size;
          min_idx = i;
        }
        usable_count++;
      }
    }
    if (usable_count > 1) { REMOVE(mem_regions, min_idx, *region_count); }
    else { /* STUB: Panic here */ return; }
  }

  uint64_t r_start = new_reg.base;
  uint64_t r_end = r_start + new_reg.size;
  uint32_t cur = 0;

  while (cur < *region_count)
  {
    uint64_t c_start = mem_regions[cur].base;
    uint64_t c_end   = c_start + mem_regions[cur].size;

    if (c_end < r_start)
    {
      cur++;
      continue;
    }
    if (c_start > r_end) { break; }

    if (mem_regions[cur].memtype == new_reg.memtype)
    {
      if (c_start < r_start) { r_start = c_start; }
      if (c_end   > r_end  ) { r_end   = c_end  ; }
      REMOVE(mem_regions, cur, *region_count);
      continue;
    }

    if (c_end == r_start)
    {
      cur++;
      continue;
    }
    if (c_start == r_end) { goto MAIN_BREAK; }

    int state = (!!(c_start < r_start) << 1) | !!(c_end > r_end);
    if (mem_regions[cur].memtype < new_reg.memtype)
    {
      switch (state)
      {
      case 0:
        REMOVE(mem_regions, cur, *region_count);
        break;
      case 1:
        mem_regions[cur].base = (uint32_t)r_end;
        mem_regions[cur].size = (uint32_t)(c_end - r_end);
        goto MAIN_BREAK;
      case 2:
        mem_regions[cur].size = (uint32_t)(r_start - c_start);
        cur++;
        break;
      case 3: {
        struct mem_region right_reg =
        {
          .base = (uint32_t)r_end,
          .size = (uint32_t)(c_end - r_end),
          .memtype = mem_regions[cur].memtype,
        };
        mem_regions[cur].size = (uint32_t)(r_start - c_start);
        cur++;
        INSERTION(mem_regions, cur, *region_count, right_reg);
        goto MAIN_BREAK;
      }
      }
    }
    else
    {
      switch (state)
      {
      case 0: {
        struct mem_region left_reg =
        {
          .base = (uint32_t)r_start,
          .size = (uint32_t)(c_start - r_start),
          .memtype = new_reg.memtype,
        };
        mem_region_insert_above_usable(mem_regions, left_reg, region_count);
        r_start = c_end;
        cur = 0;
        break;
      }
      case 1:
        r_end = c_start;
        goto MAIN_BREAK;
      case 2:
        r_start = c_end;
        cur++;
        break;
      case 3:
        return;
      }
    }
  }
  MAIN_BREAK:;

  if (r_end <= r_start) { return; }
  if (r_end - r_start > UINT32_MAX) { /* STUB: Panic here */ return; }

  new_reg.base = (uint32_t)r_start;
  new_reg.size = (uint32_t)(r_end - r_start);
  INSERTION(mem_regions, cur, *region_count, new_reg);
}

void mem_region_insert(struct mem_region *mem_regions, struct mem_region new_reg, uint16_t *region_count)
{
  if (new_reg.memtype == MEM_USABLE) { mem_region_insert_usable(mem_regions, new_reg, region_count); }
  else if (new_reg.memtype > MEM_USABLE) { mem_region_insert_above_usable(mem_regions, new_reg, region_count); }  
}

void reserve_self_and_tables(struct mem_region *mem_regions, uint16_t *region_count, const struct mem_reservation_table *table)
{
  /* defined in arch/ARCH/linker.lds.S */
  extern char __kernel_start[];
  extern char __kernel_end[];
    
  do {
  uint64_t addr = (uint64_t)(uintptr_t)__kernel_start, end = (uint64_t)(uintptr_t)__kernel_end;
  uint64_t size = end - addr;
  if (size == 0 || addr > UINT64_MAX - size) { break; }
  end = addr + size;

  if (addr > UINT32_MAX) { break; }
  if (end  > UINT32_MAX) { end = UINT32_MAX + 1ULL; }
  addr =  addr             & ~(uint64_t)PAGE_MASK;
  end  = (end + PAGE_MASK) & ~(uint64_t)PAGE_MASK;
  
  if (end - addr > UINT32_MAX) { /* STUB: Panic here */ break; }
  struct mem_region mem_region =
  {
    .base = (uint32_t)addr,
    .size = (uint32_t)(end - addr),
    .memtype = MEM_RESERVED,
  };
  
  mem_region_insert(mem_regions, mem_region, region_count);
  } while (0);

  for (; table; table = table->next)
  {
    uint64_t addr = table->base;
    uint64_t size = table->size;
    if (size == 0 || addr > UINT64_MAX - size) { continue; }
    uint64_t end = addr + size;

    if (addr > UINT32_MAX) { continue; }
    if (end  > UINT32_MAX) { /* STUB: Panic here */ continue; }
    if (table->memtype == MEM_RESERVED)
    {
      addr =  addr             & ~(uint64_t)PAGE_MASK;
      end  = (end + PAGE_MASK) & ~(uint64_t)PAGE_MASK;
    }
    if (end - addr > UINT32_MAX) { /* STUB: Panic here */ continue; }
    struct mem_region mem_region =
    {
      .base = (uint32_t)addr,
      .size = (uint32_t)(end - addr),
      .memtype = table->memtype,
    };

    mem_region_insert(mem_regions, mem_region, region_count);
  }
}

struct early_boot_info early_boot_info = {0};
 
void firmware_parse_early(paddr_t firmware_info_pa, enum firmware_info_type firmware_info_type)
{
  switch(firmware_info_type)
  {
    case FIRMWARE_INFO_ACPI:
      multiboot1_mbi_early_scan(&early_boot_info, (const void *)firmware_info_pa);
      pr_info("cmdline : %s\n", early_boot_info.cmdline);
      device_register(&early_uart_dev);
      break;
    case FIRMWARE_INFO_DTB:
      dtb_early_scan(&early_boot_info, (const void *)firmware_info_pa);
      pr_info("cmdline : %s\n", early_boot_info.cmdline);
      /* STUB */
      device_register(&early_uart_dev);
      break;
  }
}


