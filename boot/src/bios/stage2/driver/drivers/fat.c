#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include <driver/header/driver.h>
#include <driver/header/blk_device.h>

static driver drv;
static int devices = 0;

static int probe(device *dev) {

}

static void register_device(device *dev) {

}

static driver drv = {
    .name               = "FAT DRIVER",
    .probe              = probe,
    .register_device    = register_device
};