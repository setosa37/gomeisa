#include "gomeisa/types.h"
#include "arch/boot.h"
#include "asm/gdt_idt_tss.h"

/* from gomeisa/types.h:
 * paddr_t
 * vaddr_t
 */

/* from arch/boot.h
 * boot_cpu_id
 * firmware_info_pa
 *
 * to assign them global so kernel/main.c can use
 */

/* from asm/gdt_idt_tss.h
 * tss_init()
 * gdt_init()
 * gdt_load()
 * idt_init()
 * idt_load()
 */

/* assumed context:
 * setup's first arg is multiboot magic
 * setup's seconed arg is firmware_info_pa
 *
 * End State:
 * GDT/IDT is set
 * boot_cpu_id and firmware_info_pa is set
 */

/* Sentinel; Detect invalid values */
uint32_t boot_cpu_id = UINT32_MAX;
paddr_t firmware_info_pa = 0xdeadbeef;

extern void kmain(void); /* defined in kernel/main.c */
extern uint8_t __stack_top[]; /* defined in arch/i386/linker.lds.S */

/* Called by arch/i386/boot.S with magic, mbi_pa */
void setup(uint32_t magic, paddr_t mbi_pa)
{
  if (magic == 0x2BADB002)
  {
    firmware_info_pa = mbi_pa;
  }
  else
  {
    /* TODO: Panic here */
    while (1) { __asm__ volatile("cli; hlt"); }
  }
  boot_cpu_id = 0;

  tss_init((vaddr_t)__stack_top);
  gdt_init((uint16_t)boot_cpu_id);
  gdt_load((uint16_t)boot_cpu_id);
  idt_init();
  idt_load();

  kmain();
}
