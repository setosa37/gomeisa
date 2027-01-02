#include "gomeisa/types.h"
#include "generated/kconfig.h"
#include "asm/gdt_idt_tss.h"

/* from gomeisa/types.h
 * vaddr_t
 */

/* from generated/kconfig.h
 * CONFIG_*
 */

#define GDT_NULL_IDX 0
#define GDT_KERNEL_CODE_IDX 1
#define GDT_KERNEL_DATA_IDX 2
#define GDT_USER_CODE_IDX 3
#define GDT_USER_DATA_IDX 4
#define GDT_TSS_IDX 5

#define GDT_KERNEL_CS 0x08
#define GDT_KERNEL_DS 0x10
#define GDT_USER_CS 0x1B
#define GDT_USER_DS 0x23
#define GDT_TSS 0x28

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed));

struct gdt_ptr
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

struct idt_entry
{
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} __attribute__((packed));

struct idt_ptr
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

struct tss_entry {
    uint32_t prev_tss;
    uint32_t esp0;
    uint32_t ss0;
    uint32_t unused[22];
    uint16_t trap;
    uint16_t iomap_base;
} __attribute__((packed));

/* to alloc gdt, tss per core */
static struct tss_entry tss[CONFIG_CORE_MAX_COUNT];
static struct gdt_entry gdt[CONFIG_CORE_MAX_COUNT][6];
static struct idt_entry idt[256];

/* intialize all tss - run once */
void tss_init(vaddr_t kernel_esp)
{
    for (uint16_t i = 0; i < CONFIG_CORE_MAX_COUNT; i++)
    {
        for (uint16_t j = 0; j < sizeof(tss[0]); j++)
        {
            ((uint8_t*)&tss[i])[j] = 0;
        }

        tss[i].ss0 = GDT_KERNEL_DS;
        tss[i].esp0 = (uint32_t)kernel_esp;
        tss[i].iomap_base = sizeof(tss[0]); 
    }
}

static inline void gdt_gate(uint16_t core_id, uint16_t idx, uint8_t access, uint8_t granularity, uint16_t limit_low, uint32_t base)
{
    gdt[core_id][idx].limit_low = limit_low;
    gdt[core_id][idx].base_low = base & 0xFFFF;
    gdt[core_id][idx].base_middle = (base >> 16) & 0xFF;
    gdt[core_id][idx].access = access;
    gdt[core_id][idx].granularity = granularity;
    gdt[core_id][idx].base_high = (base >> 24) & 0xFF;
}

void gdt_init(uint16_t core_id)
{
    for (uint16_t i = 0; i < sizeof(gdt[core_id][GDT_NULL_IDX]); i++)
    {
        ((uint8_t*)&gdt[core_id][GDT_NULL_IDX])[i] = 0;
    }
    
    gdt_gate(core_id, GDT_KERNEL_CODE_IDX, 0x9A, 0xCF, 0xFFFF, 0);
    gdt_gate(core_id, GDT_KERNEL_DATA_IDX, 0x92, 0xCF, 0xFFFF, 0);
    gdt_gate(core_id, GDT_USER_CODE_IDX, 0xFA, 0xCF, 0xFFFF, 0);
    gdt_gate(core_id, GDT_USER_DATA_IDX, 0xF2, 0xCF, 0xFFFF, 0);
    gdt_gate(core_id, GDT_TSS_IDX, 0x89, 0x00, sizeof(struct tss_entry) - 1, (uint32_t)&tss[core_id]);
}

void gdt_load(uint16_t core_id)
{
    struct gdt_ptr gdtr;
    gdtr.base = (uint32_t)&gdt[core_id][0];
    gdtr.limit = sizeof(gdt[core_id]) - 1;

    __asm__ volatile
    (
        "lgdt (%0)\n\t"
        "mov %1, %%ax\n\t"
        "mov %%ax, %%ds\n\t"
        "mov %%ax, %%es\n\t"
        "mov %%ax, %%fs\n\t"
        "mov %%ax, %%gs\n\t"
        "mov %%ax, %%ss\n\t"
        "pushl %2\n\t"
        "pushl $1f\n\t"
        "lret\n\t"
        "1:\n\t"
        :
        : "r"(&gdtr), "i"(GDT_KERNEL_DS), "i"(GDT_KERNEL_CS)
        : "eax", "memory"
    );

    __asm__ volatile("ltr %0" : : "r"((uint16_t)GDT_TSS));
}

static inline void tss_set_esp(uint16_t core_id, vaddr_t kernel_esp)
{
    tss[core_id].esp0 = (uint32_t)kernel_esp;
}

static inline void idt_gate(uint8_t idx, uint16_t selector, vaddr_t handler, uint8_t type_attr)
{
    idt[idx].offset_low = (uint32_t)handler & 0xFFFF;
    idt[idx].selector = selector;
    idt[idx].zero = 0;
    idt[idx].type_attr = type_attr;
    idt[idx].offset_high = ((uint32_t)handler >> 16) & 0xFFFF;
}

extern uint32_t isr_table[256]; /* defined in arch/i386/isr.S */

void idt_load()
{
    struct idt_ptr idtr =
    {
        .base = (uint32_t)&idt[0],
        .limit = sizeof(idt) - 1,
    };
    __asm__ volatile (
        "lidt (%0)"
        :
        : "r"(&idtr)
        : "memory"
    );
}

void idt_init(void)
{
    for (uint16_t i = 0; i < 256; i++)
    {
        idt_gate((uint8_t)i, GDT_KERNEL_CS, (vaddr_t)isr_table[i], 0x8E);
    }

    struct idt_ptr idtr;
    idtr.limit = sizeof(idt) - 1;
    idtr.base = (uint32_t)&idt[0];

    __asm__ volatile("lidt (%0)" : : "r"(&idtr));
}
