#ifndef _LIB_STRING_H
#define _LIB_STRING_H

#include <stddef.h>

/* defined in lib/string.c */
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
size_t strlen(const char *);
char *strncpy(char *, const char *, size_t);
int memcmp(const void *, const void *, size_t);
void *memchr(const void *, int, size_t);
void *memcpy(void *, const void *, size_t);
void *memset(void *, int, size_t);
void *memmove(void *, const void *, size_t);

#endif
