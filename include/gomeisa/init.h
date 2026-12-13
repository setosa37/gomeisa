typedef int (*initcall_t)(void);

#define __define_initcall(_fn, _id) \
  static initcall_t __initcall_##_fn##_id \
  __attribute__((__used__, __section__(".initcall" #_id ".init"))) = _fn

#define early_initcall(fn) __define_initcall(fn, 1)
#define device_initcall(fn) __define_initcall(fn, 6)
