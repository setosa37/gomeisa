#ifndef _GOMEISA_UTIL_H
#define _GOMEISA_UTIL_H

#include "gomeisa/types.h"


/* defined in lib/string.c */
int kstrcmp(const char *, const char *);
int kstrncmp(const char *, const char *, size_t);

static inline uint32_t read_be32(const void *addr)
{
  const uint8_t *p = (const uint8_t *)addr;
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | ((uint32_t)p[3]);
}


#endif
