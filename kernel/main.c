#include "arch/boot.h"
#include "kernel/printk.h"
#include "kernel/boot_info.h"
#include "drivers/firmware/boot.h"
#include "gomeisa/init.h"
#include "gomeisa/types.h"
#include "gomeisa/version.h"

/* from arch/boot.h
 * boot_cpu_id
 * firmware_info_pa
 */

/* from kernel/printk.h
 * printk_init()
 * pr_notice()
 * console_register()
 * console_early_init()
 * console_init()
 */

/* from kernel/boot_info.h
 * enum firmware_info_type
 */

/* from drivers/firmware/boot.h
 * firmware_parse_early()
 */

/* from gomeisa/init.h
 * initcall_t
 */

/* from gomeisa/types.h
 * paddr_t
 */

/* from gomeisa/version.h
 * kernel_banner
 */

/* assumed context:
 * boot_cpu_id, firmware_info_pa are set
 * interrupt is disabled
 */

/* STUB */
static void cmdline_parse_early(void) {}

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
  pr_notice("\n%s\n", kernel_banner);
  pr_notice("Boot CPU id : %u\n", boot_cpu_id);
  pr_notice("Firmware Info Physical Address : %x\n", firmware_info_pa);

  /* STUB */
  #ifdef ARCH_RV32
  enum firmware_info_type firmware_info_type = FIRMWARE_INFO_DTB;
  #else
  enum firmware_info_type firmware_info_type = FIRMWARE_INFO_ACPI;
  #endif

  firmware_parse_early(firmware_info_pa, firmware_info_type);
  cmdline_parse_early();
  
  do_early_initcalls();

  console_early_init();
#ifdef ARCH_RV32
  pr_notice("[TEST] RV32 illegal instruction\n");
  __asm__ volatile(".word 0x00000000");
  pr_notice("[TEST] Returned from trap! :D\n");
  while (1) { __asm__ volatile("wfi"); }
#else
  pr_notice("[TEST] i386 Breakpoint Trap\n");
  __asm__ volatile("int $3");
  pr_notice("[TEST] Returned from Breakpoint Trap! :D\n");
  while (1) { __asm__ volatile("cli; hlt"); }
#endif
}
