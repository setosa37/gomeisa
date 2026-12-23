#include <stdint.h>
#include "lib/fdt.h"
#include "gomeisa/util.h"

/* from lib/fdt.h
 * FDT_BEGIN_NODE
 * FDT_PROP
 * FDT_NOP
 * FDT_END_NODE
 * FDT_END
 */

/* from gomeisa/util.h
 * kstrcmp()
 * read_be32()
 */

#define FDT_ERR UINT32_MAX

uint32_t fdt_next_node(const void *fdt, uint32_t offset, uint32_t *depth)
{
  if (!fdt) { return FDT_ERR; }
  uint32_t token = read_be32((char *)fdt + offset);
  if (token != FDT_BEGIN_NODE) { return FDT_ERR; }

  offset += 4;
  while (*((char *)fdt + offset++) != '\0') {}
  offset = (offset + 3) & ~3;
  if (depth) { (*depth)++; }

  while (1)
  {
    token = read_be32((char *)fdt + offset);
    offset += 4;

    switch(token)
    {
    case FDT_PROP:
    {
      uint32_t len = read_be32((char *)fdt + offset);
      offset += len + 8;
      break;
    }
    case FDT_NOP:
      break;
    case FDT_BEGIN_NODE:
      return offset - 4;
    case FDT_END_NODE:
      if (depth)
      {
        if ((*depth) == 0) { return FDT_ERR; }
        (*depth)--;
      }
      break;
    case FDT_END:
      return FDT_ERR;
    default:
      return FDT_ERR;
    }

    offset = (offset + 3) & ~3;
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
