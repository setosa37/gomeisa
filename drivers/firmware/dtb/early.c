#include <stdint.h>
#include "lib/fdt.h"
#include "lib/string.h"
#include "gomeisa/util.h"
#include "gomeisa/types.h"
#include "drivers/firmware/dtb.h"
#include "kernel/boot_info.h"
#include "generated/kconfig.h"

/* from lib/fdt.h
 * fdt_header_init()
 * fdt_header
 * FDT_ERR
 */

/* from lib/string.h
 * strncpy()
 * strcmp()
 */

/* from gomeisa/util.h
 * min()
 * read_be32()
 */

/* from gomeisa/types.h
 * paddr_t
 */

/* from kernel/boot_info.h
 * mem_type
 * mem_region
 * early_boot_info
 */

/* from generated/kconfig.h
 * CONFIG_*
 */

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

void dtb_early_scan_chosen(const void *fdt, char *cmdline)
{
  uint32_t node = fdt_path_offset_namelen(fdt, "/chosen", sizeof("/chosen") - 1);
  uint32_t l;
  if (node == FDT_ERR) { return; }
  const char *p = fdt_get_property(fdt, node, "bootargs", &l);
  if (p != NULL && l > 0)
  {
    uint32_t copy_len = min(l, CONFIG_EARLY_CMDLINE_MAX_LEN - 1);
    strncpy(cmdline, p, copy_len);
    cmdline[copy_len] = '\0';
  }
  /* TODO: support CONFIG_CMDLINE */
}

void dtb_early_scan_usable_memory(const char *fdt, struct mem_region *mem_regions, uint32_t addr_cells, uint32_t size_cells, uint32_t root_node, uint16_t *region_count)
{
  uint32_t node;
  fdt_for_each_subnode(node, fdt, root_node)
  {
    const char *type = fdt_get_property(fdt, node, "device_type", NULL);
    if (!type || strcmp(type, "memory")) { continue; }

    uint32_t l;
    const uint32_t *reg = fdt_get_property(fdt, node, "reg", &l);
    if (!reg) { continue; }
    
    uint32_t entry_count;
    entry_count = (l >> 2) / (addr_cells + size_cells);

    /* Use Insertion Sort and Sequential Search because of simplicity and stability*/
    while (entry_count --> 0)
    {
      uint32_t prop = entry_count * (addr_cells + size_cells);

      uint64_t addr = 0, size = 0, end;
      for (uint32_t i = 0; i < addr_cells; i++)
      {
        addr = (addr << 32) | read_be32((const uint32_t *)reg + prop + i);
      }
      for (uint32_t i = 0; i < size_cells; i++)
      {
        size = (size << 32) | read_be32((const uint32_t *)reg + prop + addr_cells + i);
      }

      if (size == 0 || addr > UINT64_MAX - size) { continue; }
      end = addr + size;
      
      if (addr > UINT32_MAX) { continue; }
      if (end  > UINT32_MAX) { end = UINT32_MAX + 1ULL; }
      addr = (addr + PAGE_MASK) & ~(uint64_t)PAGE_MASK;
      end  =  end               & ~(uint64_t)PAGE_MASK;

      if (end <= addr) { continue; }
      if (end -  addr > UINT32_MAX) { end -= PAGE_SIZE;} /* To put in uint32_t */

      struct mem_region mem_region = {
        .base = (uint32_t)addr,
        .size = (uint32_t)(end - addr),
        .memtype = MEM_USABLE,
      };
      
      uint32_t cur = 0;
      while (cur < *region_count && mem_regions[cur].base < mem_region.base) { cur++; }
      if(cur > 0)
      {
        uint64_t prev_end = (uint64_t)mem_regions[cur - 1].base + (uint64_t)mem_regions[cur - 1].size;
        if (prev_end >= mem_region.base)
        {
          uint64_t new_end = (uint64_t)mem_region.base + (uint64_t)mem_region.size;
          new_end = (prev_end > new_end) ? prev_end : new_end;
        if (new_end >= UINT32_MAX) { new_end = UINT32_MAX + 1ULL - PAGE_SIZE; }
          mem_region.base = mem_regions[cur - 1].base;
          mem_region.size = (uint32_t)(new_end - mem_region.base);
          cur--;
          REMOVE(mem_regions, cur, *region_count);
        }
      }

      while (cur < *region_count)
      {
        uint64_t new_end = (uint64_t)mem_region.base + (uint64_t)mem_region.size;
        if (new_end < mem_regions[cur].base) { break; }
        uint64_t next_end = (uint64_t)mem_regions[cur].base + (uint64_t)mem_regions[cur].size;
        new_end = (next_end > new_end) ? next_end : new_end;
        if (new_end >= UINT32_MAX) { new_end = UINT32_MAX + 1ULL - PAGE_SIZE; }
        mem_region.size = (uint32_t)(new_end - mem_region.base);
        REMOVE(mem_regions, cur, *region_count);
      }
      
      while (*region_count >= CONFIG_EARLY_MEM_REGION_MAX_COUNT)
      {
        uint64_t min_size = mem_region.size;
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

      INSERTION(mem_regions, cur, *region_count, mem_region);
      REGION_DROP:;
    }
  }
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

void dtb_early_scan_rsvmap(const void *fdt, struct mem_region *mem_regions, uint16_t *region_count)
{
  struct rsvmap_struct
  {
    uint32_t upper_addr;
    uint32_t lower_addr;
    uint32_t upper_size;
    uint32_t lower_size;
  };
  const struct rsvmap_struct *rsvmap = (const struct rsvmap_struct *)((const char *)fdt + fdt_header.off_mem_rsvmap);
  
  for (uint32_t idx = 0; 1; idx++)
  {
    uint64_t addr, size, end;
    addr = ((uint64_t)read_be32(&rsvmap[idx].upper_addr) << 32) | (uint64_t)read_be32(&rsvmap[idx].lower_addr);
    size = ((uint64_t)read_be32(&rsvmap[idx].upper_size) << 32) | (uint64_t)read_be32(&rsvmap[idx].lower_size);
    if (addr == 0 && size == 0) { return; }

    if (size == 0) { continue; }
    if (addr > UINT64_MAX - size) { continue; }
    if (addr > UINT32_MAX) { continue; }
    end = addr + size;
    
    if (end  > UINT32_MAX) { end = UINT32_MAX + 1ULL; }
    addr = addr              & ~(uint64_t)PAGE_MASK;
    end  = (end + PAGE_MASK) & ~(uint64_t)PAGE_MASK;

    if (end - addr > UINT32_MAX) { /* STUB: Panic here */ continue; }

    struct mem_region mem_region =
    {
      .base = (uint32_t)addr,
      .size = (uint32_t)(end - addr),
      .memtype = MEM_RESERVED,
    };
    
    mem_region_insert_above_usable(mem_regions, mem_region, region_count);
  }
}

void dtb_early_scan_reserved_memory(const void *fdt, struct mem_region *mem_regions, uint32_t addr_cells, uint32_t size_cells, uint16_t *region_count)
{
  uint32_t rsv_root = fdt_path_offset_namelen(fdt, "/reserved-memory", sizeof("/reserved-memory") - 1);
  if (rsv_root == FDT_ERR) { return; }
  const char *cell;
  cell = fdt_get_property(fdt, rsv_root, "#address-cells", NULL);
  if (cell) { addr_cells = read_be32(cell); }
  cell = fdt_get_property(fdt, rsv_root, "#size-cells", NULL);
  if (cell) { size_cells = read_be32(cell); }

  uint32_t node, l;
  fdt_for_each_subnode(node, fdt, rsv_root)
  {
    const char *status = fdt_get_property(fdt, node, "status", &l);
    if (status)
    {
      if (l <= 0 || status[l - 1] != '\0' ||
        (strcmp(status, "okay") != 0 && strcmp(status, "ok") != 0)) { continue; };
    }
    const uint32_t *reg = fdt_get_property(fdt, node, "reg", &l);
    if (!reg) { continue; }

    uint32_t entry_count;
    entry_count = (l >> 2) / (addr_cells + size_cells);

    while (entry_count --> 0)
    {
      uint32_t prop = entry_count * (addr_cells + size_cells);

      uint64_t addr = 0, size = 0, end;
      for (uint32_t i = 0; i < addr_cells; i++)
      {
        addr = (addr << 32) | read_be32((const uint32_t *)reg + prop + i);
      }
      for (uint32_t i = 0; i < size_cells; i++)
      {
        size = (size << 32) | read_be32((const uint32_t *)reg + prop + addr_cells + i);
      }

      if (size == 0 || addr > UINT64_MAX - size) { continue; }
      end = addr + size;

      if (addr > UINT32_MAX) { continue; }
      if (end  > UINT32_MAX) { end = UINT32_MAX + 1ULL; }
      addr = addr              & ~(uint64_t)PAGE_MASK;
      end  = (end + PAGE_MASK) & ~(uint64_t)PAGE_MASK;
      
      if (end - addr > UINT32_MAX) { /* STUB: Panic here */ continue; }

      struct mem_region mem_region =
      {
        .base = (uint32_t)addr,
        .size = (uint32_t)(end - addr),
        .memtype = MEM_RESERVED,
      };

      mem_region_insert_above_usable(mem_regions, mem_region, region_count);
    }
  }
}

void dtb_early_reserve_self_and_fdt(const void *fdt, struct mem_region *mem_regions, uint16_t *region_count)
{
    /* defined in arch/ARCH/linker.lds.S */
    extern char __kernel_start[];
    extern char __kernel_end[];
    
    uint64_t addr = (uint64_t)(uintptr_t)__kernel_start, end = (uint64_t)(uintptr_t)__kernel_end;
    uint64_t size = end - addr;
    
    do {
    if (size == 0 || addr > UINT64_MAX - size) { break; }
    end = addr + size;

    if (addr > UINT32_MAX) { break; }
    if (end  > UINT32_MAX) { end = UINT32_MAX + 1ULL; }

    addr = addr              & ~(uint64_t)PAGE_MASK;
    end  = (end + PAGE_MASK) & ~(uint64_t)PAGE_MASK;
    
    if (end - addr > UINT32_MAX) { /* STUB: Panic here */ break; }
    struct mem_region mem_region =
    {
      .base = (uint32_t)addr,
      .size = (uint32_t)(end - addr),
      .memtype = MEM_RESERVED,
    };
    
    mem_region_insert_above_usable(mem_regions, mem_region, region_count);
    } while (0);

    addr = (uint32_t)fdt; size = fdt_header.totalsize;
    if (size == 0 || addr > UINT64_MAX - size) { return; }
    end = addr + size;

    if (addr > UINT32_MAX) { return; }
    if (end  > UINT32_MAX) { end = UINT32_MAX + 1ULL; }
    if (end - addr > UINT32_MAX) { /* STUB: Panic here */ return; }
    struct mem_region mem_region =
    {
      .base = (uint32_t)addr,
      .size = (uint32_t)(end - addr),
      .memtype = MEM_RECLAIMABLE,
    };
    
    mem_region_insert_above_usable(mem_regions, mem_region, region_count);
}

void dtb_early_scan_memory(const void *fdt, struct mem_region *mem_regions, uint16_t *num_mem_regions)
{
  uint32_t root_node = fdt_header.off_dt_struct;

  uint32_t addr_cells = 2, size_cells = 1;
  const char *cell;
  cell = fdt_get_property(fdt, root_node, "#address-cells", NULL);
  if (cell) { addr_cells = read_be32(cell); }
  cell = fdt_get_property(fdt, root_node, "#size-cells", NULL);
  if (cell) { size_cells = read_be32(cell); }

  if (addr_cells + size_cells == 0) { return; } /* STUB: Panic here */
  
  dtb_early_scan_usable_memory(fdt, mem_regions, addr_cells, size_cells, root_node, num_mem_regions);
  dtb_early_scan_rsvmap(fdt, mem_regions, num_mem_regions);
  dtb_early_scan_reserved_memory(fdt, mem_regions, addr_cells, size_cells, num_mem_regions);
  dtb_early_reserve_self_and_fdt(fdt, mem_regions, num_mem_regions);
}

int dtb_early_scan(struct early_boot_info *early_boot_info, const void *dtb_base)
{
  fdt_header_init(dtb_base);
  if (fdt_header.magic != 0xd00dfeed) { return -1; }
  dtb_early_scan_chosen(dtb_base, early_boot_info->cmdline);
  dtb_early_scan_memory(dtb_base, early_boot_info->mem_regions, &early_boot_info->num_mem_regions);
  return 0;
}
