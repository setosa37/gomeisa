#ifndef _GOMEISA_UTIL_H
#define _GOMEISA_UTIL_H

#include <stddef.h>
#include <stdint.h>

static inline uint32_t read_be32(const void *addr)
{
  const uint8_t *p = (const uint8_t *)addr;
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | ((uint32_t)p[3]);
}

static inline int min(int a, int b) { return (a < b) ? a : b; }
static inline int max(int a, int b) { return (a > b) ? a : b; }


#endif
