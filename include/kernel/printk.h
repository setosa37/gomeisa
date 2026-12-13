#ifndef _KERNEL_PRINTK_H
#define _KERNEL_PRINTK_H

#include "kernel/console.h"

/* defined in kernel/printk.c */
void printk_init(void);
void printk_flush(struct console *);
void printk(const char *, ...);

/* defined in kernel/printk.c */
struct console_entry *printk_console_get_list(void);

/* defined in kernel/printk.c */
int console_register(struct console *);
int console_unregister(struct console *);
void console_early_init(void);
void console_init(const char *);

#endif /* _KERNEL_PRINTK_H */
