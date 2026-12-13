#include <stddef.h>
#include <stdint.h>
#include "gomeisa/device.h"
#include "gomeisa/init.h"
#include "kernel/console.h"
#include "kernel/printk.h"

#define UART_THR 0x00
#define UART_IER 0x01
#define UART_FCR 0x02
#define UART_LCR 0x03
#define UART_LSR 0x05

#define UART_LCR_8N1 0x03
#define UART_FCR_FIFO_EN 0x01
#define UART_FCR_FIFO_CLR 0x06
#define UART_LSR_THRE 0x20


/* from gomeisa/device.h:
 * struct device
 * struct device_driver
 * DEVICE_IORESOURCE_MEM
 * driver_register()
 */

/* from gomeisa/init.h:
 * macro device_initcall()
 */

/* from kernel/console.h:
 * struct console
 * CONSOLE_FLAG_*
 */

/* from kernel/printk.h:
 * console_register(struct console *)
 */

/* to unpack console/device private data pointer */
struct ns16550a_priv
{
    uintptr_t base;
};

/* This driver should work in early boot
 * TODO: extend this to use kmalloc()
 */
static struct ns16550a_priv early_uart_priv;

/* to hint compiler */
static inline volatile uint8_t *uart_reg(uintptr_t base, uintptr_t offset)
{
    return (volatile uint8_t *)(base + offset);
}

static void ns16550a_con_init(struct console *con, char *options)
{
  (void)options;
  uintptr_t base = 0;
  if (!con) { return; }
  struct ns16550a_priv *priv = (struct ns16550a_priv *)con->data;
  if (!priv || priv->base == 0) { return; }
  base = priv->base;
  *uart_reg(base, UART_IER) = 0x00;
  *uart_reg(base, UART_LCR) = UART_LCR_8N1;
  *uart_reg(base, UART_FCR) = UART_FCR_FIFO_EN | UART_FCR_FIFO_CLR;
}

static void ns16550a_con_putc(struct console *con, char c)
{
  struct ns16550a_priv *priv = (struct ns16550a_priv *)con->data;
  if (!priv || priv->base == 0) { return; }

  if (c == '\n')
  {
    /* THRE register polling */
    while ((*uart_reg(priv->base, UART_LSR) & UART_LSR_THRE) == 0) { ; }
    /* \n -> \r\n */
    *uart_reg(priv->base, UART_THR) = '\r';
  }
  /* THRE register polling */
  while ((*uart_reg(priv->base, UART_LSR) & UART_LSR_THRE) == 0) { ; }
  *uart_reg(priv->base, UART_THR) = (uint8_t)c;
}

static struct console ns16550a_con =
{
  .name = "ns16550a",
  .init = ns16550a_con_init,
  .putc = ns16550a_con_putc,
  .write = NULL,
  .flags = 0,
  .data = NULL,
};

static int ns16550a_probe(struct device *dev)
{
  if (!dev || !dev->resource) { return -1; }

  uintptr_t base = 0;
  for (uint32_t i = 0; i < dev->num_resources; i++)
  {
    if (dev->resource[i].flags == DEVICE_IORESOURCE_MEM)
    {
      base = dev->resource[i].start;
      break;
    }
  }

  if (base == 0) { return -1; }

/* early boot only
 * --------------- */
  early_uart_priv.base = base;
  dev->private_data = &early_uart_priv;
  ns16550a_con.data = &early_uart_priv;
/* --------------- */
  /* TODO: make kmalloc driver path */

  console_register(&ns16550a_con);
  return 0;
}

static struct device_driver ns16550a_driver =
{
  .name = "ns16550a",
  .probe = ns16550a_probe,
  .remove = NULL,
};

static int ns16550a_driver_init(void)
{
  return driver_register(&ns16550a_driver);
}
early_initcall(ns16550a_driver_init);
