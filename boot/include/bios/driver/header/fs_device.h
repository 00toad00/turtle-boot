#pragma once

#include <stdint.h>
#include <stddef.h>
#include <driver/header/driver.h>
#include <fs/vfs.h>

typedef enum {
<<<<<<< HEAD
    FSDV_FSDEVICE     = (1 << 0),
    FSDV_ROOT         = (1 << 1),
    FSDV_LOOKUP       = (1 << 2),
    FSDV_READFILE     = (1 << 3),
    FSDV_WRITEFILE    = (1 << 4),
    FSDV_READDIR      = (1 << 5)
=======
    FSDV_FSDEVICE   = (1 << 0),
    FSDV_ROOT       = (1 << 1),
    FSDV_LOOKUP     = (1 << 2),
    FSDV_FREE_NODE  = (1 << 3),
    FSDV_READFILE   = (1 << 4),
>>>>>>> f42887e (no time to save everything seperately)
} fs_dev_caps;

typedef struct fs_device {
    device      dev;
    
    vfs_ops     ops;
} fs_device;