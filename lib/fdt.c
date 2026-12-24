#include <stdint.h>
#include "lib/fdt.h"
#include "gomeisa/util.h"

/* from lib/fdt.h
 * FDT_BEGIN_NODE
 * FDT_PROP
 * FDT_NOP
 * FDT_END_NODE
 * FDT_END
 * FDT_ERR
 */

/* from gomeisa/util.h
 * kstrcmp()
 * read_be32()
 */

uint32_t fdt_next_token(const void *fdt, uint32_t offset, uint32_t *newoffset)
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
    token = fdt_next_token(fdt, offset, &newoffset);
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
  uint32_t off_dt_strings = read_be32((char *)fdt + 0x0C);

  uint32_t newoffset;
  while (1)
  {
    token = fdt_next_token(fdt, offset, &newoffset);
    offset = newoffset;

    switch(token)
    {
    case FDT_PROP:
    {
      uint32_t nameoff = read_be32((const char *)fdt + offset + 8);
      if(kstrcmp(name, ((const char *)fdt + nameoff + off_dt_strings)) == 0)
      {
        *len = read_be32((const char *)fdt + offset + 4);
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
