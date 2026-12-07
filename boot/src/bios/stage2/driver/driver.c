#include <stddef.h>

#include <driver/header/driver.h>

driver *driver_attach(device *dev, int needed) {
    for (driver **d = __driver_start; d < __driver_end; d++) {
        int caps = (*d)->probe(dev);
        if ((caps & needed) == needed) {
            (*d)->register_device(dev);
            return *d;
        }
    }
    return NULL;    
}

const char *dev_type_name(dev_type t) {
    switch (t) {
    case DEV_NONE:  return "NONE";
    case DEV_ROOT:  return "ROOT";
    case DEV_BLK:   return "BLOCK";
    case DEV_FB:    return "SCREEN";
    case DEV_CON:   return "TTY";
    case DEV_FS:    return "FS";
    default:        return "UNKNOWN";
    }
}

static device root_dev = { 
    .type   = DEV_ROOT,
    .name   = "root",

    .parent = NULL,
    .sibling = NULL,
    .children = NULL
};

device *device_root(void) {
    return &root_dev;
}

void device_add_child(device *parent, device *child) {
    if (!parent) { parent = &root_dev; }

    child->parent  = parent;
    child->sibling = NULL;

    if (!parent->children) {
        parent->children = child;
        return;
    }

    device *last = parent->children;
    while (last->sibling) { last = last->sibling; }
    last->sibling = child;
}

void device_remove_child(device *child) {
    device *parent = child->parent;
    if (!parent) { return; }

    if (parent->children == child) {
        parent->children = child->sibling;
    } else {
        device *prev = parent->children;
        while (prev && prev->sibling != child) { prev = prev->sibling; }
        if (prev) { prev->sibling = child->sibling; }
    }

    child->parent  = NULL;
    child->sibling = NULL;
}