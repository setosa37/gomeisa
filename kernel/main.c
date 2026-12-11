#include "arch/boot.h"

/* from arch/boot.h:
 * boot_cpu_id
 * dtb_early_pa
 */

/* assumed context:
 * boot_cpu_id, dtb_early_pa are set
 */

/* Called by arch/ * /setup.c */
void kmain(void)
{
  /* STUB */
  while(1)
  {
    __asm__ volatile("wfi");
  }
}
