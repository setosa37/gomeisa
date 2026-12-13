#ifndef _KERNEL_CONSOLE_H
#define _KERNEL_CONSOLE_H

#include <stddef.h>
#include <stdint.h>
#include "gomeisa/list.h"

/* from gomeisa/list.h:
 * struct list_head
 */

#define CONSOLE_FLAG_ENABLED 1 /* This console is enabled */
#define CONSOLE_FLAG_BOOT 2 /* This console is early console that will be unregistered */
#define CONSOLE_FLAG_PRINTBUFFER 4 /* This console prints past ring buffer content in init() */
#define CONSOLE_FLAG_CONSDEV 8 /* This console is main console device */
#define CONSOLE_FLAG_BRL 16 /* This console is braille device */

#ifndef CONFIG_LOG_CONSOLE_MAX_COUNT
#define CONFIG_LOG_CONSOLE_MAX_COUNT 3
#endif

struct console
{
  char name[16];
  void (*init)(struct console *, char *);
  void (*putc)(struct console *, const char);
  void (*write)(struct console *, const char *, unsigned);
  short flags;
  void *data; /* for console private data; deviceless console also can use */
  struct list_head list;
};

#endif /* _KERNEL_CONSOLE_H */
