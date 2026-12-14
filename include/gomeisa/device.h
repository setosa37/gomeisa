#ifndef _GOMEISA_DEVICE_H
#define _GOMEISA_DEVICE_H

#include "gomeisa/list.h"
#include "gomeisa/types.h"

/* from gomeisa/list.h
 * struct list_head
 */

/* from gomeisa/types.h
 * resource_size_t
 */

#define DEVICE_IORESOURCE_MEM 1
#define DEVICE_IORESOURCE_IRQ 2
#define DEVICE_IORESOURCE_PIO 4

struct device;
struct device_driver;

struct device_resource {
  resource_size_t start;
  resource_size_t end; /* start + size - 1 */
  uint32_t flags;
  const char *name;
};

struct device {
  struct device *parent;
  const char *name;
  struct device_driver *driver;

  uint32_t num_resources;
  struct device_resource *resource;

  void *platform_data; /* Not recommended to use; Use only for init options that *resource can't hold */
  void *private_data; /* For driver internal state; External modification is not recommended. */

  struct list_head list;
};

struct device_driver {
  const char *name;

  int (*probe)(struct device *);
  int (*remove)(struct device *);

  struct list_head list;
};

/* defined in kernel/device.c  */
int device_register(struct device *); 
int driver_register(struct device_driver *);
int device_unregister(struct device *);
int driver_unregister(struct device_driver *);

#endif /* _GOMEISA_DEVICE_H */
