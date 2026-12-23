#include "arch/boot.h"
#include "kernel/printk.h"
#include "gomeisa/init.h"
#include "gomeisa/types.h"

/* from arch/boot.h:
 * boot_cpu_id
 * firmware_info_pa
 */

/* from kernel/printk.h:
 * printk_init()
 * printk()
 * console_register()
 * console_early_init()
 * console_init()
 */

/* from gomeisa/init.h:
 * initcall_t
 */

/* from gomeisa/types.h:
 * paddr_t
 */

/* assumed context:
 * boot_cpu_id, firmware_info_pa are set
 * interrupt is disabled
 */

/* STUB */
static void cmdline_parse_early(void) {}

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

/* STUB */
static void firmware_parse_early(void)
{
 device_register(&early_uart_dev);
}

/* defined in arch/ARCH/linker.lds.S */
extern initcall_t __initcall_start[];
extern initcall_t __initcall1_end[];

/* defined in arch/ARCH/setup.c */
extern uint32_t boot_cpu_id;
extern paddr_t firmware_info_pa;

void do_early_initcalls(void)
{
 for (initcall_t *fn = __initcall_start; fn < __initcall1_end; fn++) { (*fn)(); }
}

/* Called by arch/ARCH/setup.c */
void kmain(void)
{
  printk_init();
  printk("\n Gomeisa\n");
  printk(" Boot CPU id : %u\n", boot_cpu_id);
  printk(" Firmware Info Physical Address : %x\n\n", firmware_info_pa);

  firmware_parse_early();
  cmdline_parse_early();
  
  do_early_initcalls();

  console_early_init();
#ifdef ARCH_RV32
  printk("[TEST] RV32 illegal instruction\n");
  __asm__ volatile(".word 0x00000000");
  printk("[TEST] Returned from trap! :D\n");
  while (1) { __asm__ volatile("wfi"); }
#else
  printk("[TEST] i386 Breakpoint Trap\n");
  __asm__ volatile("int $3");
  printk("[TEST] Returned from Breakpoint Trap! :D\n");
  while (1) { __asm__ volatile("cli; hlt"); }
#endif
}
