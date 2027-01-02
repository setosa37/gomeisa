#include <stdint.h>
#include "lib/fdt.h"
#include "lib/string.h"
#include "gomeisa/util.h"
#include "gomeisa/types.h"
#include "drivers/firmware/dtb.h"
#include "drivers/firmware/boot.h"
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

/* from drivers/firmware/boot.h
 * mem_region_insert()
 * reserve_self_and_table()
 */

/* from kernel/boot_info.h
 * enum mem_type
 * struct mem_region
 * struct early_boot_info
 * struct mem_reservation_table
 */

/* from generated/kconfig.h
 * CONFIG_*
 */

#define PAGE_SIZE 0x1000
#define PAGE_MASK 0x0FFF
 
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

void dtb_early_scan_usable_memory(const void *fdt, struct mem_region *mem_regions, uint32_t addr_cells, uint32_t size_cells, uint32_t root_node, uint16_t *region_count)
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

      mem_region_insert(mem_regions, mem_region, region_count);
    }
  }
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
    addr =  addr             & ~(uint64_t)PAGE_MASK;
    end  = (end + PAGE_MASK) & ~(uint64_t)PAGE_MASK;

    if (end - addr > UINT32_MAX) { /* STUB: Panic here */ continue; }

    struct mem_region mem_region =
    {
      .base = (uint32_t)addr,
      .size = (uint32_t)(end - addr),
      .memtype = MEM_RESERVED,
    };
    
    mem_region_insert(mem_regions, mem_region, region_count);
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
      addr =  addr             & ~(uint64_t)PAGE_MASK;
      end  = (end + PAGE_MASK) & ~(uint64_t)PAGE_MASK;
      
      if (end - addr > UINT32_MAX) { /* STUB: Panic here */ continue; }

      struct mem_region mem_region =
      {
        .base = (uint32_t)addr,
        .size = (uint32_t)(end - addr),
        .memtype = MEM_RESERVED,
      };

      mem_region_insert(mem_regions, mem_region, region_count);
    }
  }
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

  struct mem_reservation_table fdt_reservation =
  {
    .base = (uint64_t)(uintptr_t)fdt,
    .size = (uint64_t)fdt_header.totalsize,
    .memtype = MEM_RECLAIMABLE,
    .next = NULL,
  };
  reserve_self_and_tables(mem_regions, num_mem_regions, &fdt_reservation);
}

int dtb_early_scan(struct early_boot_info *early_boot_info, const void *dtb_base)
{
  fdt_header_init(dtb_base);
  if (fdt_header.magic != 0xd00dfeed) { return -1; }
  dtb_early_scan_chosen(dtb_base, early_boot_info->cmdline);
  dtb_early_scan_memory(dtb_base, early_boot_info->mem_regions, &early_boot_info->num_mem_regions);
  return 0;
}
