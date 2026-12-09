#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <mm/alloc.h>

#include <driver/header/driver.h>
#include <driver/header/fs_device.h>
#include <driver/header/blk_device.h>

#include <driver/driver/fs/fat.h>

static driver drv;

static int get_clusters(fs_device *self, uint32_t c) {
    fat_filesystem *priv = self->dev.priv;

    uint32_t cluster = c;

    fat_boot_sector *bpb = priv->bpb;

    uint32_t data_start = bpb->reserved_sectors + bpb->fat_count * bpb->fat_size32;
    uint32_t clusters   = (bpb->total_sectors32 - data_start) / bpb->sectors_per_cluster;
    int rtn = 0;
    for (uint32_t i = 0; i < clusters; i++) {
        if (cluster < 2 || cluster >= clusters + 2) { return -1; }
        if (FAT_ENTRY_MASK(priv->fat[cluster]) == FAT_ENTRY_BAD) { return -1; }
        if (FAT_ENTRY_MASK(priv->fat[cluster]) == FAT_ENTRY_FREE) { return -1; }
        if (FAT_ENTRY_END(priv->fat[cluster])) {
            rtn++;
            return rtn;
        }
        rtn++;
        cluster = FAT_ENTRY_MASK(priv->fat[cluster]);
    }
    return -1;
}

static void *load_chain(fs_device *self, void *buf, uint32_t c) {
    if (!self) { return NULL; }
    blk_device *blk = (blk_device*)self->dev.parent;
    if (!blk) { return NULL; }
    fat_filesystem *priv = self->dev.priv;
    if (!priv) { return NULL; }

    uint32_t cluster = c;

    fat_boot_sector *bpb = priv->bpb;
    uint32_t data_start = bpb->reserved_sectors + bpb->fat_count * bpb->fat_size32;
    uint32_t clusters   = (bpb->total_sectors32 - data_start) / bpb->sectors_per_cluster;

    uint8_t spc = bpb->sectors_per_cluster;
    uint16_t bps = bpb->bytes_per_sector;

    char *ptr = (char*)buf;
    for (uint32_t i = 0; i < clusters; i++) {
        if (cluster < 2 || cluster >= clusters + 2) { return NULL; }
        if (FAT_ENTRY_MASK(priv->fat[cluster]) == FAT_ENTRY_BAD) { return NULL; }
        if (FAT_ENTRY_MASK(priv->fat[cluster]) == FAT_ENTRY_FREE) { return NULL; }
        if (FAT_ENTRY_END(priv->fat[cluster])) {
            if(!blk->read(blk, ptr+i*spc*bps, data_start+(cluster-2)*spc, spc)) { return NULL; }
            return buf;
        }
        if(!blk->read(blk, ptr+i*spc*bps, data_start+(cluster-2)*spc, spc)) { return NULL; }
        cluster = FAT_ENTRY_MASK(priv->fat[cluster]);
    }


    return NULL;
}

static vfs_node *root(fs_device *self) {
    vfs_node *node = (vfs_node*)malloc(sizeof(vfs_node));
    if (!node) { return NULL; }
    fat_filesystem *priv = self->dev.priv;

    int clusters = get_clusters(self, priv->bpb->root_cluster);
    if (clusters < 0) { free(node); return NULL; }

    node->fs = self;
    node->type = VFS_DIR;
    node->size = 0;
    
    fat_node_priv *npriv = (fat_node_priv*)malloc(sizeof(fat_node_priv));
    if (!npriv) {
        free(node);
        return NULL;
    }

    node->priv = npriv;
    npriv->cluster = priv->bpb->root_cluster;
    npriv->clusters = clusters;
    npriv->attr = FAT_ATTR_DIRECTORY;
    npriv->dir_index = 0;
    npriv->dir_cluster = 0;

    return node;
}

static int readfile(vfs_node *node, void *buf, size_t n) {
    if (!node || !buf) { return 0; }
    
    fs_device *fs = node->fs;
    if (!fs) { return 0; }
    blk_device *blk = (blk_device*)fs->dev.parent;
    if (!blk) { return 0; }
    fat_filesystem *priv = (fat_filesystem*)node->priv;
    if (!priv) { return 0; }

    return 0;
}

static int probe(device *dev) {
    if (dev->type != DEV_FS) { return 0; }
    if (!dev->parent || dev->parent->type != DEV_BLK) { return 0; }

    blk_device *blk_dev = (blk_device*)(dev->parent);
    if (!blk_dev->bps ||blk_dev->bps > 4096) { return 0; }

    fat_boot_sector *bpb = (fat_boot_sector*)malloc(blk_dev->bps);
    if (!bpb) { return 0; }

    if (!blk_dev->read(blk_dev, bpb, 0, 1)) { goto out; }
    if (bpb->signature != 0xAA55) { goto out; }

    uint16_t bps = bpb->bytes_per_sector;
    if (bps != 512 && bps != 1024 && bps != 2048 && bps != 4096) { goto out; }
    if (bps != blk_dev->bps) { goto out; }
    uint8_t spc = bpb->sectors_per_cluster;
    if (!spc || (spc & (spc - 1))) { goto out; }
    if (!bpb->reserved_sectors || !bpb->fat_count) { goto out; }

    if (bpb->root_entry_count || bpb->total_sectors16 || bpb->fat_size16
        || !bpb->fat_size32 || !bpb->total_sectors32) { goto out; }
    if (bpb->root_cluster < 2) { goto out; }

    uint64_t meta = bpb->reserved_sectors + (uint64_t)bpb->fat_count*bpb->fat_size32;
    if (meta >= bpb->total_sectors32) { goto out; }
    uint32_t clusters = (uint32_t)((bpb->total_sectors32 - meta) / spc);
    if (clusters < 65525) { goto out; }
    if (bpb->root_cluster >= clusters + 2) { goto out; }

    if (blk_dev->sectors && bpb->total_sectors32 > blk_dev->sectors) { goto out; }

    dev->capabilities |= FSDV_FSDEVICE | FSDV_ROOT;
    free(bpb);
    return dev->capabilities;

out:
    free(bpb);
    return 0;
}

static void register_device(device *dev) {
    fs_device *fs_dev = (fs_device*)dev;
    blk_device *blk_dev = (blk_device*)(dev->parent);

    fat_filesystem *priv = (fat_filesystem*)malloc(sizeof(fat_filesystem));
    if (!priv) { return; }
    dev->priv = priv;

    priv->bpb = (fat_boot_sector*)malloc(blk_dev->bps);
    if (!priv->bpb) {
        free(priv);
        return; 
    }

    if (!blk_dev->read(blk_dev, priv->bpb, 0, 1)) {
        free(priv->bpb);
        free(priv);
        return;
    }

    priv->fat2 = NULL;
    uint32_t fat_pages = priv->bpb->fat_size32 * priv->bpb->bytes_per_sector / 4096 ;
    if ((priv->bpb->fat_size32 * priv->bpb->bytes_per_sector)%4096) { fat_pages++; }
    priv->fat = (fat*)alloc_page(fat_pages);
    if (!priv->fat) {
        free(priv->bpb);
        free(priv);
        return;
    }

    uint64_t fat_lba = priv->bpb->reserved_sectors;
    if (!blk_dev->read(blk_dev, priv->fat, fat_lba, priv->bpb->fat_size32)) {
        free(priv->bpb);
        free_page(priv->fat, fat_pages);
        free(priv);
        return;
    }

    fs_dev->ops.root = root;
    fs_dev->ops.readfile = readfile;

    dev->drv = &drv;
}

static driver drv = {
    .name               = "FAT32 DRIVER",
    .probe              = probe,
    .register_device    = register_device
};
REGISTER_DRIVER(drv);
