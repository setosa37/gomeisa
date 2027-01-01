#include "kernel/boot_info.h"
#include "kernel/printk.h"
#include "gomeisa/types.h"
#include "drivers/firmware/dtb.h"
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

struct early_boot_info early_boot_info = {0};
 
void firmware_parse_early(paddr_t firmware_info_pa, enum firmware_info_type firmware_info_type)
{
  switch(firmware_info_type)
  {
    case FIRMWARE_INFO_ACPI:
      /* STUB */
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
