#include <stdint.h>
#include "lib/fdt.h"
#include "drivers/firmware/dtb.h"
#include "drivers/firmware/early.h"
#include "gomeisa/util.h"

/* from drivers/firmware/early.h
 * early_mem_type
 * early_mem_region
 * early_boot_info
 */

/* from gomeisa/util.h
 * read_be32()
 */

int dtb_early_scan(struct early_boot_info *early_boot_info, void *dtb_base)
{
  uint32_t magic = read_be32(dtb_base);
  if (magic != 0xd00dfeed) { return -1; }
  uint32_t total_size = read_be32((char *)dtb_base + 0x04);
  uint32_t off_dt_struct = read_be32((char *)dtb_base + 0x08);
  uint32_t off_dt_strings = read_be32((char *)dtb_base + 0x0C);
  uint32_t off_mem_rsvmap = read_be32((char *)dtb_base + 0x10);
}
