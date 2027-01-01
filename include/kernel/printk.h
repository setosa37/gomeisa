#ifndef _KERNEL_PRINTK_H
#define _KERNEL_PRINTK_H

#include <stdint.h>
#include "kernel/console.h"

struct log_record_header
{
  uint32_t timestamp_ms;
  uint16_t text_len;
  uint8_t level;
  uint8_t flags;
};

/* defined in kernel/printk.c */
void printk_init(void);
void printk_flush(struct console *);
void printk(int, const char *, ...);

#define PR_PREFIX ""

#define pr_emerg(fmt, ...) printk(0, PR_PREFIX fmt, ##__VA_ARGS__)
#define pr_alert(fmt, ...) printk(1, PR_PREFIX fmt, ##__VA_ARGS__)
#define pr_crit(fmt, ...) printk(2, PR_PREFIX fmt, ##__VA_ARGS__)
#define pr_err(fmt, ...) printk(3, PR_PREFIX fmt, ##__VA_ARGS__)
#define pr_warn(fmt, ...) printk(4, PR_PREFIX fmt, ##__VA_ARGS__)
#define pr_notice(fmt, ...) printk(5, PR_PREFIX fmt, ##__VA_ARGS__)
#define pr_info(fmt, ...) printk(6, PR_PREFIX fmt, ##__VA_ARGS__)

static inline void no_printk(int log_level, const char *fmt, ...) { return; }

#ifdef CONFIG_DEBUG
#define pr_debug(fmt, ...) printk(7, PR_PREFIX fmt, ##__VA_ARGS__)
#else
#define pr_debug(fmt, ...) no_printk(7, PR_PREFIX fmt, ##__VA_ARGS__)
#endif

/* defined in kernel/printk.c */
struct console_entry *printk_console_get_list(void);

/* defined in kernel/printk.c */
int console_register(struct console *);
int console_unregister(struct console *);
void console_early_init(void);
void console_init(const char *);

#endif /* _KERNEL_PRINTK_H */
