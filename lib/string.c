#include <stddef.h>
#include <stdint.h>
#include "lib/string.h"

int strcmp(const char *s1, const char *s2)
{
  if (s1 == s2) { return 0; }
  if (!s1) { return -1; }
  if (!s2) { return 1; }

  while (*s1 && (*s1 == *s2))
  {
    s1++;
    s2++;
  }

  return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
  if (n == 0 || s1 == s2) { return 0; }
  if (!s1) { return -1; }
  if (!s2) { return 1; }

  while (n && *s1 && (*s1 == *s2))
  {
    s1++;
    s2++;
    n--;
  }

  if (n == 0) { return 0; }
  return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

size_t strlen(const char *str)
{
  size_t len = 0;
  while (str[len] != '\0') { len++; }
  return len;
}

char *strncpy(char *dest, const char *src, size_t n)
{
  char *orig = dest;
  while (n > 0 && *src)
  {
    *dest++ = *src++;
    n--;
  }
  while (n --> 0) { *dest++ = 0; }
  return orig;
}

int memcmp(const void *s1, const void *s2, size_t n)
{
  if (n == 0 || s1 == s2) { return 0; }
  if (!s1) { return -1; }
  if (!s2) { return 1; }

  const unsigned char *c1 = (const unsigned char *)s1;
  const unsigned char *c2 = (const unsigned char *)s2;
  while (n --> 0)
  {
    if (*c1 != *c2) { return *c1 - *c2; }
    c1++;
    c2++;
  }

  return 0;
}

void *memchr(const void *s, int c, size_t n)
{
  const unsigned char *ptr = (const unsigned char *)s;
  while (n--)
  {
    if (*ptr == (unsigned char)c) { return (void *)ptr; }
    ptr++;
  }
  return NULL;
}

void *memcpy(void *dest, const void *src, size_t count)
{
  char *d = (char *)dest;
  const char *s = (const char *)src;
  for (size_t i = 0; i < count; i++) { d[count] = s[count]; }
  return dest;
}

void *memset(void *dest, int c, size_t n)
{
  unsigned char *d = (unsigned char *)dest;
  unsigned char s = (unsigned char)c;
  while (n --> 0) { d[n] = s; }
  return dest;
}

void *memmove(void *dest, const void *src, size_t count)
{
  if (dest == src) { return dest; }
  char *d = (char *)dest;
  const char *s = (const char *)src;
  if ((uintptr_t)s < (uintptr_t)d && (uintptr_t)d < (uintptr_t)s + count)
  {
    while (count --> 0) { d[count] = s[count]; }
  }
  else
  {
    for (size_t i = 0; i < count; i++) { d[i] = s[i]; }
  }
  return dest;
}
