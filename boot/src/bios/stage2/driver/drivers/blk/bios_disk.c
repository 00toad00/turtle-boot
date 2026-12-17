#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include <driver/header/driver.h>
#include <driver/header/blk_device.h>
#include <driver/drivers/blk/bios_disk.h>

#include <bios/bios_call.h>

static driver drv;

#define READBUFFER_SECTORS 8

static uint8_t readbuffer[READBUFFER_SECTORS * 512] __attribute__((aligned(4096)));

static uint32_t lba_to_chs(uint64_t lba, uint32_t heads, uint32_t spt, uint32_t cyls) {
    uint32_t chs = 0;
    uint8_t *chs_p = (uint8_t*)&chs;

    uint32_t c, h, s;
    if (!heads || !spt || lba >= (uint64_t)cyls * heads * spt) {
        c = 1023; h = 254; s = 63;
    } else {
        c = (uint32_t)(lba / (heads * spt));
        h = (uint32_t)((lba / spt) % heads);
        s = (uint32_t)(lba % spt) + 1;
    }
    if (c > 1023) { c = 1023; }

    chs_p[0] = (uint8_t)h;
    chs_p[1] = (uint8_t)((s & 0x3F) | ((c >> 2) & 0xC0));
    chs_p[2] = (uint8_t)(c & 0xFF);

    return chs;
}

static void *read(blk_device *self, void *buf, uint64_t lba, uint32_t n) {
    uint32_t addr = (uint32_t)&readbuffer[0];
    char *ptr = (char*)buf;

    if (lba + n > self->sectors) { return NULL; }
    if (self->start_lba + lba + n > (uint64_t)self->c * self->h * self->s) { return NULL; }

    uint64_t abs = self->start_lba + lba;

    uint32_t sec = sizeof(readbuffer)/512;

    uint32_t left = n;
    uint32_t now = 0;

    while (1) {
        if (left == 0) { break; }
        else if (left > sec) { now = sec; }
        else { now = left; }

        uint32_t track_left = self->s - (uint32_t)(abs % self->s);
        if (now > track_left) { now = track_left; }

        uint32_t chs = lba_to_chs(abs, self->h, self->s, self->c);

        int errcount = 0;
        for (int i = 0; i < 3; i++) {
            regs r; memset(&r, 0, sizeof(regs));
            r.eax = 0x0200 | now;
            r.ecx = (((chs >> 16) & 0xFF) << 8) | ((chs >> 8) & 0xFF);
            r.edx = ((chs & 0xFF) << 8) | self->disk_id;
            r.es  = addr >> 4;
            r.ebx = addr & 0xF;
            bios_call(0x13, &r);
            if (r.eflags & 1) {
                errcount++;
                memset(&r, 0, sizeof(regs));
                r.eax = 0x0000;
                r.edx = self->disk_id;
                bios_call(0x13, &r);
            }
            else { break; }
        }
        if (errcount == 3) { return NULL; }

        memcpy(ptr, readbuffer, now*512);
        ptr += now*512;
        left -= now;
        abs += now;
    }

    return buf;
}

static void *write(blk_device *self, const void *buf, uint64_t lba, uint32_t n) {
    uint32_t addr = (uint32_t)&readbuffer[0];
    const char *ptr = (const char*)buf;

    if (lba + n > self->sectors) { return NULL; }
    if (self->start_lba + lba + n > (uint64_t)self->c * self->h * self->s) { return NULL; }

    uint64_t abs = self->start_lba + lba;

    uint32_t sec = sizeof(readbuffer)/512;

    uint32_t left = n;
    uint32_t now = 0;

    while (1) {
        if (left == 0) { break; }
        else if (left > sec) { now = sec; }
        else { now = left; }

        uint32_t track_left = self->s - (uint32_t)(abs % self->s);
        if (now > track_left) { now = track_left; }

        uint32_t chs = lba_to_chs(abs, self->h, self->s, self->c);

        memcpy(readbuffer, ptr, now*512);

        int errcount = 0;
        for (int i = 0; i < 3; i++) {
            regs r; memset(&r, 0, sizeof(regs));
            r.eax = 0x0300 | now;
            r.ecx = (((chs >> 16) & 0xFF) << 8) | ((chs >> 8) & 0xFF);
            r.edx = ((chs & 0xFF) << 8) | self->disk_id;
            r.es  = addr >> 4;
            r.ebx = addr & 0xF;
            bios_call(0x13, &r);
            if (r.eflags & 1) {
                errcount++;
                memset(&r, 0, sizeof(regs));
                r.eax = 0x0000;
                r.edx = self->disk_id;
                bios_call(0x13, &r);
            }
            else { break; }
        }
        if (errcount == 3) { return NULL; }

        ptr += now*512;
        left -= now;
        abs += now;
    }

    return (void*)buf;
}

static int probe(device *dev) {
    blk_device *blk_dev = (blk_device*)dev;

    if (dev->type != DEV_BLK) { return 0; }
    
    regs r; memset(&r, 0, sizeof(regs));
    r.eax = 0x4100;
    r.ebx = 0x55AA;
    r.edx = blk_dev->disk_id;
    bios_call(0x13, &r);
    if (!(r.eflags & 1) && (r.ebx & 0xFFFF) == 0xAA55 && (r.ecx & 1)) { return 0; }

    memset(&r, 0, sizeof(regs));
    r.eax = 0x0800;
    r.edx = blk_dev->disk_id;
    r.es  = 0;
    r.edi = 0;
    bios_call(0x13, &r);
    if (r.eflags & 1) { return 0; }
    if ((r.ecx & 0x3F) == 0) { return 0; }

    blk_dev->h  = ((r.edx >> 8) & 0xFF) + 1;
    blk_dev->s  = r.ecx & 0x3F;
    blk_dev->c  = (((r.ecx & 0xC0) << 2) | ((r.ecx >> 8) & 0xFF)) + 1;

    blk_dev->sectors    = (uint64_t)blk_dev->c * blk_dev->h * blk_dev->s;
    blk_dev->bps        = 512;

    blk_dev->dev.capabilities = BLKDV_BLKDEVICE | BLKDV_READ | BLKDV_WRITE;
    return blk_dev->dev.capabilities;
}

static void register_device(device *dev) {
    blk_device *blk_dev = (blk_device*)dev;

    blk_dev->read = read;
    blk_dev->write = write;

    blk_dev->dev.drv = &drv;
}

static driver drv = { 
    .name               = "BIOS DISK DRIVER",
    .probe              = probe,
    .register_device    = register_device
};
REGISTER_DRIVER(drv);
