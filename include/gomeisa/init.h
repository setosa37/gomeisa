#ifndef _GOMEISA_INIT_H
#define _GOMEISA_INIT_H

#define __init __attribute__((section(".init.text")))

typedef int (*initcall_t)(void);

#define __define_initcall(_fn, _id) \
  static initcall_t __initcall_##_fn##_id \
  __attribute__((__used__, __section__(".init.initcall" #_id))) = _fn

#define early_initcall(fn) __define_initcall(fn, 1)
#define device_initcall(fn) __define_initcall(fn, 6)

typedef int (*initparam_t)(void);

#define __define_initparam(_fn, _id) \
  static initparam_t __initparam_##_fn##_id \
  __attribute__((__used__, __section__(".init.initparam" #_id))) = _fn

#define early_initparam(fn) __define_initparam(fn, 1)
#define device_initparam(fn) __define_initparam(fn, 6)

#endif
