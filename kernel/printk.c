#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include "gomeisa/list.h"
#include "lib/string.h"
#include "kernel/console.h"
#include "kernel/printk.h"
#include "generated/kconfig.h"

/* from gomeisa/list.h:
 * LIST_HEAD()
 * INIT_LIST_HEAD()
 * list_add()
 * list_del()
 * list_for_each_entry()
 */

/* from lib/string.h:
 * strcmp()
 */

/* from kernel/console.h:
 * struct console
 * struct console_entry
 * cons_pool
 * *cons_head
 * CONSOLE_FLAG_*
 */

/* from kernel/printk.h
 * printk_init()
 * printk_flush()
 * printk()
 * printk_console_get_list()
 * console_register()
 * console_unregister()
 * console_early_init()
 * console_init()
 * log_record_header
 */

/* from generated/kconfig.h:
 * CONFIG_*
 */

#ifndef CONFIG_LOG_BUF_SIZE_SHIFT
#define CONFIG_LOG_BUF_SIZE_SHIFT 12
#endif

#define __LOG_BUF_SIZE (1 << CONFIG_LOG_BUF_SIZE_SHIFT)
#define L_PINT_RET if (pint_ret < 0) { va_end(args); return -1; } n += pint_ret;

static LIST_HEAD(console_list);

static char __log_buf[__LOG_BUF_SIZE]; /* __log_buf is ring buffer */
static uint32_t log_head = 0; /* index to write */
static uint32_t log_full = 0; /* if log ring buffer is full */

static void emit_str(char *s, unsigned len)
{
  struct console *con;
  list_for_each_entry(con, &console_list, list)
  {
    if (!con || !(con->flags & CONSOLE_FLAG_ENABLED)) { continue; }
    if (con->write) { con->write(con, s, len); }
    else if (con->putc) /* write is undefined; fallback to putc */
    {
      for (unsigned i = 0; i < len; i++) { con->putc(con, s[i]); }
    }
  }
}

static void log_str(int log_level, char *s, unsigned len)
{
  for (unsigned i = 0; i < len; i++)
  {
    __log_buf[log_head] = s[i];
    log_head = (log_head+1)&(__LOG_BUF_SIZE-1);
    if (log_head == 0) { log_full = 1; }
  }
  emit_str(s, len);
}

static int printk_parser(char *, uint16_t, const char *, va_list);

void printk(int log_level, const char *fmt, ...)
{
  va_list ap;
  char buf[512];
  int n;
  
  va_start(ap, fmt);
  n = printk_parser(buf, sizeof(buf), fmt, ap);
  va_end(ap);

  if (n < 0) { return; }
  log_str(log_level, buf, n);
}

/* return writed bytes */
static int print_uint(char *buf, uint16_t buf_size, uint32_t val, uint16_t base, int is_upper)
{
  if (base < 2 || base > 16) { return -1; }
  if (buf_size == 0) { return 0; }
  const char *digit = is_upper ? "0123456789ABCDEF" : "0123456789abcdef";
  char tmp_buf[32];
  int i = 0; int n = 0;

  if (val == 0)
  {
    *buf = '0';
    return 1;
  }
  
  while (val > 0)
  {
    tmp_buf[i++] = digit[val % base];
    val /= base;
  }

  while (i > 0)
  {
    buf[n++] = tmp_buf[--i];
    if (n >= buf_size) { return n; }
  }
  return n;
}

static int print_int(char *buf, uint16_t buf_size, int32_t val)
{
  if (buf_size == 0) { return 0; }
  uint32_t uval;
  int n = 0;
  int pint_ret = 0;
  if (val < 0)
  {
    *buf = '-';
    uval = (uint32_t)(-(val+1)) + 1U;
    n = 1;
  }
  else { uval = (uint32_t)val; }
  pint_ret = print_uint(&buf[n], buf_size-n, uval, 10, 0);
  n += pint_ret;
  return n;
}

static int printk_parser(char *buf, uint16_t buf_size, const char *fmt, va_list ap)
{
  int n = 0;
  int pint_ret = 0;
  va_list args;
  va_copy(args, ap);

  for (; *fmt != '\0' && n < buf_size; fmt++)
  {
    if (*fmt != '%')
    {
      buf[n] = *fmt;
      n++;
      continue;
    }

    /* format handle */
    fmt++;
    if (*fmt == '\0') { break; }
    switch(*fmt)
    {
    case 'c':
      buf[n] = (char)va_arg(args, int);
      n++;
      continue;
    case 's':
    {
      const char *s = va_arg(args, const char *);
      if (!s) { s = "(null)"; }
      while (*s)
      {
        buf[n] = *s++;
        n++;
        if (n >= buf_size) { break; }
      }
      break;
    }
    case 'd':
    case 'i':
      pint_ret = print_int(&buf[n], buf_size-n, va_arg(args, int32_t));
      L_PINT_RET
      break;
    case 'u':
      pint_ret = print_uint(&buf[n], buf_size-n, va_arg(args, uint32_t), 10, 0);
      L_PINT_RET
      break;
    case 'x':
      pint_ret = print_uint(&buf[n], buf_size-n, va_arg(args, uint32_t), 16, 0);
      L_PINT_RET
      break;
    case 'X':
      pint_ret = print_uint(&buf[n], buf_size-n, va_arg(args, uint32_t), 16, 1);
      L_PINT_RET
      break;
    case 'p':
    {
      uintptr_t ptr = (uintptr_t)va_arg(args, void *);
      buf[n] = '0';
      n++;
      if (n >= buf_size) { break; }
      buf[n] = 'x';
      n++;
      pint_ret = print_uint(&buf[n], buf_size-n, (uint32_t)ptr, 16, 0);
      L_PINT_RET
      break;
    }
    case '%':
      buf[n] = '%';
      n++;
      break;
    default:
      buf[n] = '%';
      n++;
      if (n >= buf_size) { break; }
      buf[n] = *fmt;
      n++;
      break;
    } /* switch block */
  }
  
  va_end(args);
  return n;
}

void printk_init(void)
{
  log_head = 0;
  log_full = 0;
}

void printk_flush(struct console *drv)
{
  /* drv is console driver struct */
  if (!drv) { return; }

  if (drv->write)
  {
    if (log_full)
    {
      drv->write(drv, &__log_buf[log_head], __LOG_BUF_SIZE - log_head);
      drv->write(drv, __log_buf, log_head);
    }
    else { drv->write(drv, __log_buf, log_head); }
  }
  else if (drv->putc)/* write is undefined; fallback to putc */
  {
    uint32_t start = log_full ? log_head : 0;
    uint32_t count = log_full ? __LOG_BUF_SIZE : log_head;
    for (uint32_t i = 0; i < count; i++)
    {
      drv->putc(drv, __log_buf[(start+i) & (__LOG_BUF_SIZE-1)]);
    }
  }
}

int console_register(struct console *con)
{
  if (!con) { return -1; }
  if (con->flags & CONSOLE_FLAG_ENABLED) { con->flags &= ~CONSOLE_FLAG_ENABLED; }

  struct console *cur;
  list_for_each_entry(cur, &console_list, list)
  {
    if (cur == con || strcmp(cur->name, con->name) == 0) { return 0; }
  }

  INIT_LIST_HEAD(&con->list);
  list_add(&con->list, &console_list);

  return 0;  
}

int console_unregister(struct console *con)
{
  if (!con) { return -1; }
  list_del(&con->list);

  return 0;
}

void console_early_init(void)
{
  struct console *con;
  list_for_each_entry(con, &console_list, list)
  {
    if (!con) { continue; }
    if (con->init) { con->init(con, NULL); }
    con->flags |= CONSOLE_FLAG_ENABLED | CONSOLE_FLAG_BOOT;
    printk_flush(con); /* early_init console always print previous printk log */
  }
}

void console_init(const char *options)
{
  (void)options;
  /* TODO: Reflect DTB/ACPI/cmdline options */
  /* con->init() */
  /* console_initialized = 1; */
}
