#include "kernel/boot_info.h"
#include "gomeisa/util.h"
#include "drivers/firmware/boot.h"
#include "drivers/firmware/mbi.h"
#include "lib/string.h"
#include "generated/kconfig.h"

/* from kernel/boot_info.h
 * struct early_boot_info
 * struct mem_region
 * enum mem_type
 */

/* from gomeisa/util.h
 * min()
 */

/* from drivers/firmware/boot.h
 * mem_region_insert()
 * reserve_self_and_table()
 */

/* from drivers/firmware/mbi.h
 * struct multiboot1_info
 * struct multiboot1_mmap_entry
 */

/* from lib/string.h
 * strlen()
 * strncpy()
 * memset()
 */

/* from generated/kconfig.h
 * CONFIG_*
 */

#define PAGE_SIZE 0x1000
#define PAGE_MASK 0x0FFF

void multiboot1_mbi_early_scan_usable_memory(const struct multiboot1_info *mbi, struct mem_region *mem_regions, uint16_t *region_count)
{
  if ((mbi->flags & (1 << 6)) && mbi->mmap_addr != 0 && mbi->mmap_length != 0)
  {
    uintptr_t curr = (uintptr_t)mbi->mmap_addr;
    uintptr_t goal = (uintptr_t)mbi->mmap_addr + (uintptr_t)mbi->mmap_length;
    /* First Pass */
    for (const struct multiboot1_mmap_entry *entry = (const struct multiboot1_mmap_entry *)curr;
         curr < goal;
         curr += entry->size + sizeof(entry->size))
    {
      entry = (const struct multiboot1_mmap_entry *)curr;
      if (entry->type != 1) { continue; }
      uint64_t addr = entry->addr;
      uint64_t size = entry->len;
      if (size == 0 || addr > UINT64_MAX - size) { continue; }
      uint64_t end = addr + size;
      
      if (addr > UINT32_MAX) { continue; }
      if (end > UINT32_MAX) { end = UINT32_MAX + 1ULL; }
      addr = (addr + PAGE_MASK) & ~(uint64_t)PAGE_MASK;
      end  =  end               & ~(uint64_t)PAGE_MASK;
      
      if (end <= addr) { continue; }
      if (end - addr > UINT32_MAX) { end -= PAGE_SIZE; }

      struct mem_region mem_region =
      {
        .base = (uint32_t)addr,
        .size = (uint32_t)(end - addr),
        .memtype = MEM_USABLE,
      };

      mem_region_insert(mem_regions, mem_region, region_count);
    }

    /* Second Pass */
    curr = (uintptr_t)mbi->mmap_addr;
    for (const struct multiboot1_mmap_entry *entry = (const struct multiboot1_mmap_entry *)curr;
         curr < goal;
         curr += entry->size + sizeof(entry->size))
    {
      entry = (const struct multiboot1_mmap_entry *)curr;
      enum mem_type mem_type;
      if      (entry->type == 1) { continue; }
      else if (entry->type == 3) { mem_type = MEM_RECLAIMABLE; }
      else                       { mem_type = MEM_RESERVED; }
      uint64_t addr = entry->addr;
      uint64_t size = entry->len;
      if (size == 0 || addr > UINT64_MAX - size) { continue; }
      uint64_t end = addr + size;
      
      if (addr > UINT32_MAX) { continue; }
      if (end > UINT32_MAX) { /* STUB: Panic here */ continue; }
      if (mem_type == MEM_RESERVED)
      {
        addr =  addr              & ~(uint64_t)PAGE_MASK;
        end  = (end + PAGE_MASK)  & ~(uint64_t)PAGE_MASK;
      }
      
      if (end - addr > UINT32_MAX) { end -= PAGE_SIZE; }

      struct mem_region mem_region =
      {
        .base = (uint32_t)addr,
        .size = (uint32_t)(end - addr),
        .memtype = mem_type,
      };

      mem_region_insert(mem_regions, mem_region, region_count);
    }
  }
}

#define MEM_RESERVATION_TABLE_MAX_COUNT 16

/* Last entry is implicit {0} end */
static struct mem_reservation_table mem_rsv_tbl[MEM_RESERVATION_TABLE_MAX_COUNT+1] = {0};

void multiboot1_mbi_early_scan(struct early_boot_info *early_boot_info, const void *mbi_base)
{
  uint16_t rsv_tbl_cnt = 0;
  memset(mem_rsv_tbl, 0, sizeof(mem_rsv_tbl));
  const struct multiboot1_info *mbi = (const struct multiboot1_info *)mbi_base;

  do {
    if (rsv_tbl_cnt >= MEM_RESERVATION_TABLE_MAX_COUNT) { /* STUB: Panic here */ break; }
    mem_rsv_tbl[rsv_tbl_cnt].base    = (uint64_t)(uintptr_t)mbi_base;
    mem_rsv_tbl[rsv_tbl_cnt].size    = (uint64_t)sizeof(struct multiboot1_info);
    mem_rsv_tbl[rsv_tbl_cnt].memtype = MEM_RECLAIMABLE;
    mem_rsv_tbl[rsv_tbl_cnt].next    = &mem_rsv_tbl[rsv_tbl_cnt + 1];
    rsv_tbl_cnt++;
  } while (0);

  
  if ((mbi->flags & (1 << 2)) && mbi->cmdline)
  {
    const char *mbi_cmdline = (const char *)(uintptr_t)mbi->cmdline;
    uint32_t copy_len = min(strlen(mbi_cmdline), CONFIG_EARLY_CMDLINE_MAX_LEN - 1);
    strncpy(early_boot_info->cmdline, mbi_cmdline, copy_len);
    early_boot_info->cmdline[copy_len] = '\0';
    do {
      if (rsv_tbl_cnt >= MEM_RESERVATION_TABLE_MAX_COUNT) { /* STUB: Panic here */ break; }
      mem_rsv_tbl[rsv_tbl_cnt].base    = (uint64_t)(uintptr_t)mbi->cmdline;
      mem_rsv_tbl[rsv_tbl_cnt].size    = (uint64_t)strlen((const char *)(uintptr_t)mbi->cmdline) + 1;
      mem_rsv_tbl[rsv_tbl_cnt].memtype = MEM_RECLAIMABLE;
      mem_rsv_tbl[rsv_tbl_cnt].next    = &mem_rsv_tbl[rsv_tbl_cnt + 1];
      rsv_tbl_cnt++;
    } while (0);
  }

  /* TODO: add module reservation */
  multiboot1_mbi_early_scan_usable_memory(mbi, early_boot_info->mem_regions, &early_boot_info->num_mem_regions);
  reserve_self_and_tables(early_boot_info->mem_regions, &early_boot_info->num_mem_regions, mem_rsv_tbl);
}
