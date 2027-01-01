#include "gomeisa/types.h"
#include "arch/boot.h"

/* from gomeisa/types.h:
 * paddr_t
 */

/* from arch/boot.h:
 * boot_cpu_id
 * firmware_info_pa
 *
 * to assign them global so kernel/main.c can use
 */

/* assumed context:
 * a0 - hartid is first parameter hartid
 * a1 - DTB address is second parameter dtb_pa
 * Core is S-Mode
 */

/* Sentinel; Detect invalid values */
uint32_t boot_cpu_id = UINT32_MAX;
paddr_t firmware_info_pa = 0xdeadbeef;

extern void kmain(void); /* defined in kernel/main.c */
extern void trap_entry(void); /* defined in arch/riscv32/trap.S */

/* End State:
 * S-Mode Trap Handler is set
 * boot_cpu_id and firmware_info_pa is set
 * sie, sip are 0
 */

/* Called by arch/riscv32/boot.S with hartid, dtb_pa */
void setup(uint32_t hartid, paddr_t dtb_pa)
{
  boot_cpu_id = hartid;
  firmware_info_pa = dtb_pa;

  __asm__ volatile("csrw sie, zero");
  __asm__ volatile("csrw sip, zero");
  __asm__ volatile("csrw stvec, %0" : : "r"(trap_entry));

  kmain();
}
