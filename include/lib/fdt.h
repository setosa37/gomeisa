#ifndef _LIB_FDT_H
#define _LIB_FDT_H

#include <stdint.h>

#define FDT_BEGIN_NODE 0x00000001
#define FDT_END_NODE 0x00000002
#define FDT_PROP 0x00000003
#define FDT_NOP 0x00000004
#define FDT_END 0x00000009

#define FDT_ERR UINT32_MAX

struct fdt_header
{
    uint32_t magic;
    uint32_t totalsize;
    uint32_t off_dt_struct;
    uint32_t off_dt_strings;
    uint32_t off_mem_rsvmap;
    uint32_t version;
    uint32_t last_comp_version;
    uint32_t boot_cpuid_phys;
    uint32_t size_dt_strings;
    uint32_t size_dt_struct;
};
extern struct fdt_header fdt_header; /* defined in lib/fdt.c */

/* defined in lib/fdt.c */
void fdt_header_init(const void *);
uint32_t fdt_next_node(const void *, uint32_t, uint32_t *);
uint32_t fdt_next_subnode(const void *, uint32_t);
uint32_t fdt_first_subnode(const void *, uint32_t);
const void *fdt_get_property(const void *, uint32_t, const char *, uint32_t *);
uint32_t fdt_path_offset_namelen(const void *, const char *, uint32_t);

#define fdt_for_each_subnode(node, fdt, parent) \
	for (node = fdt_first_subnode(fdt, parent); node != FDT_ERR; node = fdt_next_subnode(fdt, node))

#endif
