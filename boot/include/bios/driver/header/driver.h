#pragma once

#include <stdint.h>

extern struct driver *__driver_start[];
extern struct driver *__driver_end[];

struct device;
struct driver;

typedef enum {
    DEV_NONE = 0,
    DEV_ROOT,
    DEV_BLK,
    DEV_FB,
    DEV_CON,
    DEV_FS
} dev_type;

typedef struct driver {
    char    name[32];
    int     (*probe)(struct device *dev);
    void    (*register_device)(struct device *dev);
    void    *priv;
} driver;

typedef struct device {
    dev_type        type;
    int             capabilities;
    char            name[32];

    struct device   *parent, *children, *sibling;

    driver          *drv;
    void            *priv;
} device;

#define REGISTER_DRIVER(d) static driver *__drv_ptr_##d __attribute__((section(".driver"), used)) = &d

driver *driver_attach(device *dev, int needed);
const char *dev_type_name(dev_type t);

void device_add_child(device *parent, device *child);
void device_remove_child(device *child);
device *device_root(void);