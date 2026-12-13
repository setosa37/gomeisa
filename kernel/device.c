#include <stddef.h>
#include "gomeisa/device.h"
#include "gomeisa/util.h"
#include "gomeisa/list.h"
#include "generated/kconfig.h"

/* from gomeisa/device.h:
 * struct device
 * struct device_driver
 */

/* from gomeisa/util.h:
 * kstrcmp()
 */

/* from gomeisa/list.h:
 * LIST_HEAD()
 * INIT_LIST_HEAD()
 * macro list_add()
 * macro list_for_each_entry()
 */

/* from generated/kconfig.h:
 * CONFIG_*
 */

static LIST_HEAD(device_list);
static LIST_HEAD(driver_list);

static int device_match(struct device *dev, struct device_driver *drv)
{
  /* TODO: extend device_match to use vendor id, etc */
  return (kstrcmp(dev->name, drv->name) == 0);
}

static int device_bind(struct device *dev, struct device_driver *drv)
{
  dev->driver = drv;
  if (drv->probe)
  {
    int ret = drv->probe(dev);
    if (ret != 0)
    {
      dev->driver = NULL;
      return ret;
    }
  }
  return 0;
}

int driver_register(struct device_driver *drv)
{
  if (!drv || !drv->name) { return -1; }
  INIT_LIST_HEAD(&drv->list);
  list_add(&drv->list, &driver_list);

  struct device *dev;
  list_for_each_entry(dev, &device_list, list)
  {
    if (!dev->driver && device_match(dev, drv))
    {
      device_bind(dev, drv);
    }
  }
  
  return 0;
}

int device_register(struct device *dev)
{
  if (!dev || !dev->name) { return -1; }
  INIT_LIST_HEAD(&dev->list);
  list_add(&dev->list, &device_list);
  dev->driver = NULL;
  
  struct device_driver *drv;
  list_for_each_entry(drv, &driver_list, list)
  {
    if (device_match(dev, drv) && device_bind(dev, drv) == 0) { break; }
  }
  
  return 0;
}
