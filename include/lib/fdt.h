#ifndef _LIB_FDT_H
#define _LIB_FDT_H

#include <stdint.h>

#define FDT_BEGIN_NODE 0x00000001
#define FDT_END_NODE 0x00000002
#define FDT_PROP 0x00000003
#define FDT_NOP 0x00000004
#define FDT_END 0x00000009

/* defined in lib/fdt.c */
uint32_t fdt_next_node(const void *, uint32_t, uint32_t *);
uint32_t fdt_next_subnode(const void *, uint32_t);
uint32_t fdt_first_subnode(const void *, uint32_t);

#define fdt_for_each_subnode(node, fdt, parent) \
	for (node = fdt_first_subnode(fdt, parent); node >= 0; node = fdt_next_subnode(fdt, node))

#endif
