#include <stdint.h>
#include "gomeisa/util.h"
#include "lib/fdt.h"
#include "lib/string.h"

/* from gomeisa/util.h
 * read_be32()
 */
 
/* from lib/fdt.h
 * FDT_BEGIN_NODE
 * FDT_PROP
 * FDT_NOP
 * FDT_END_NODE
 * FDT_END
 * FDT_ERR
 * fdt_header
 * macro fdt_for_each_subnode()
 */

/* from lib/string.h
 * strcmp()
 * memchr()
 */

struct fdt_header fdt_header = {0};

void fdt_header_init(const void *fdt)
{
  fdt_header = (struct fdt_header){
    .magic = read_be32((const char *)fdt + 0x00),
    .totalsize = read_be32((const char *)fdt + 0x04),
    .off_dt_struct = read_be32((const char *)fdt + 0x08),
    .off_dt_strings = read_be32((const char *)fdt + 0x0C),
    .off_mem_rsvmap = read_be32((const char *)fdt + 0x10),
    .version = read_be32((const char *)fdt + 0x14),
    .last_comp_version = read_be32((const char *)fdt + 0x18),
    .boot_cpuid_phys = read_be32((const char *)fdt + 0x1C),
    .size_dt_strings = read_be32((const char *)fdt + 0x20),
    .size_dt_struct = read_be32((const char *)fdt + 0x24),
  };
}

static uint32_t fdt_advance_token(const void *fdt, uint32_t offset, uint32_t *newoffset)
{
  if (!fdt) { return FDT_END; }
  uint32_t token = read_be32((char *)fdt + offset);
  offset += 4;
  switch(token)
  {
  case FDT_BEGIN_NODE:
    while (*((char *)fdt + offset++) != '\0') {}
    break;
  case FDT_PROP:
  {
    uint32_t len = read_be32((char *)fdt + offset);
    offset += len + 8;
    break;
  }
  case FDT_END:
  case FDT_END_NODE:
  case FDT_NOP:
    break;
  default:
    return FDT_END;
  }
  *newoffset = (offset + 3) & ~3;
  return read_be32((char *)fdt + (*newoffset));
}

uint32_t fdt_next_node(const void *fdt, uint32_t offset, uint32_t *depth)
{
  if (!fdt) { return FDT_ERR; }
  uint32_t token = read_be32((char *)fdt + offset);
  if (token != FDT_BEGIN_NODE) { return FDT_ERR; }

  if (depth) { (*depth)++; }
  uint32_t newoffset;
  while (1)
  {
    token = fdt_advance_token(fdt, offset, &newoffset);
    offset = newoffset;

    switch(token)
    {
    case FDT_END_NODE:
      if (depth)
      {
        if (*depth) { (*depth)--; }
        else { return FDT_ERR; }
      }
    case FDT_PROP:
    case FDT_NOP:
      break;
    case FDT_BEGIN_NODE:
      return newoffset;
    case FDT_END:
    default:
      return FDT_ERR;
    }
  }
}

uint32_t fdt_next_subnode(const void *fdt, uint32_t offset)
{
	uint32_t depth = 1;
	do {
		offset = fdt_next_node(fdt, offset, &depth);
		if (offset == FDT_ERR || depth == 0)
			return FDT_ERR;
	} while (depth > 1);
	return offset;
}

uint32_t fdt_first_subnode(const void *fdt, uint32_t offset)
{
  uint32_t depth = 0;
  offset = fdt_next_node(fdt, offset, &depth);
  if (offset == FDT_ERR || depth != 1) { return FDT_ERR; }
  return offset;
}

const void *fdt_get_property(const void *fdt, uint32_t offset, const char *name, uint32_t *len)
{
  if (!fdt) { return NULL; }
  uint32_t token = read_be32((char *)fdt + offset);
  if (token != FDT_BEGIN_NODE) { return NULL; }

  uint32_t newoffset;
  while (1)
  {
    token = fdt_advance_token(fdt, offset, &newoffset);
    offset = newoffset;

    switch(token)
    {
    case FDT_PROP:
    {
      uint32_t nameoff = read_be32((const char *)fdt + offset + 8);
      if(strcmp(name, ((const char *)fdt + nameoff + fdt_header.off_dt_strings)) == 0)
      {
        if (len) { *len = read_be32((const char *)fdt + offset + 4); }
        return (const char *)fdt + offset + 12;
      }
      break;
    }
    case FDT_NOP:
      break;
    case FDT_BEGIN_NODE:
    case FDT_END_NODE:
    case FDT_END:
    default:
      return NULL;
    }
  }
}

uint32_t fdt_path_offset_subnode_namelen(const void *fdt, uint32_t parent_offset, const char *name, uint32_t namelen)
{
  uint32_t node;
  fdt_for_each_subnode(node, fdt, parent_offset)
  {
    const char *node_name = (const char *)fdt + node + 4;
    uint32_t node_namelen = strlen(node_name);
    if (node_namelen < namelen) { continue; }
    /* Use memcmp for performance */
    if (memcmp(node_name, name, namelen) != 0) { continue; }
    if (node_name[namelen] == '\0') { return node; }
    if (!memchr(node_name, '@', namelen) && node_name[namelen] == '@') { return node; }
  }
  return FDT_ERR;
}

uint32_t fdt_path_offset_namelen(const void *fdt, const char *name, uint32_t namelen)
{
  const char *p = name;
  const char *end = name + namelen;
  if (*p != '/') { return FDT_ERR; }

  uint32_t offset = fdt_header.off_dt_struct;
  while (p < end)
  {
    while (*p == '/')
    {
      if (++p == end) { return offset; }
    }
    const char *q = memchr(p, '/', end - p);
    if (!q) { q = end; }
    offset = fdt_path_offset_subnode_namelen(fdt, offset, p, q-p);
    if (offset == FDT_ERR) { return FDT_ERR; }
    p = q;
  }
  return offset;
}
