#include "gomeisa/types.h"
#include "arch/boot.h"

/* from gomeisa/types.h:
 * paddr_t
 */

/* from arch/boot.h
 * boot_cpu_id
 * firmware_info_pa
 *
 * to assign them global so kernel/main.c can use
 */

/* assumed context:
 * setup's first arg is multiboot magic
 * setup's seconed arg is firmware_info_pa
 *
 * End State:
 * GDT/IDT is set
 * boot_cpu_id and firmware_info_pa is set
 */

/* Assign in .data section */
uint32_t boot_cpu_id = UINT32_MAX;
paddr_t firmware_info_pa = 0xdeadbeef;

extern void kmain(void); /* defined in kernel/main.c */

/* Called by arch/i386/boot.S with magic, mbi_pa */
void setup(uint32_t magic, paddr_t mbi_pa)
{
  if (magic == 0x2BADB002)
  {
    firmware_info_pa = mbi_pa;
  }
  boot_cpu_id = 0; /* by multiboot */

  /* TODO: GDT/IDT initialize */

  kmain();
}
