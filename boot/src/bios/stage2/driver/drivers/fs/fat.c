#include <stdint.h>
#include <string.h>
<<<<<<< HEAD
#include <stdio.h>
=======
>>>>>>> f42887e (no time to save everything seperately)
#include <mm/alloc.h>

#include <driver/header/driver.h>
#include <driver/header/fs_device.h>
#include <driver/header/blk_device.h>

#include <driver/driver/fs/fat.h>

static driver drv;

static int get_clusters(fs_device *self, uint32_t c) {
<<<<<<< HEAD
    fat_filesystem *priv = self->dev.priv;
=======
    fat_device *priv = self->dev.priv;
>>>>>>> f42887e (no time to save everything seperately)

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

<<<<<<< HEAD
=======
static int get_next_cluster(fs_device *self, uint32_t c) {
    fat_device *priv = self->dev.priv;
    if (c < 2) { return -1; }
    if (FAT_ENTRY_MASK(priv->fat[c]) == FAT_ENTRY_BAD) { return -1; }
    if (FAT_ENTRY_MASK(priv->fat[c]) == FAT_ENTRY_FREE) { return -1; }
    if (FAT_ENTRY_END(priv->fat[c])) { return -1; }

    return FAT_ENTRY_MASK(priv->fat[c]);
}

>>>>>>> f42887e (no time to save everything seperately)
static void *load_chain(fs_device *self, void *buf, uint32_t c) {
    if (!self) { return NULL; }
    blk_device *blk = (blk_device*)self->dev.parent;
    if (!blk) { return NULL; }
<<<<<<< HEAD
    fat_filesystem *priv = self->dev.priv;
=======
    fat_device *priv = self->dev.priv;
>>>>>>> f42887e (no time to save everything seperately)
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

<<<<<<< HEAD
static vfs_node *root(fs_device *self) {
    vfs_node *node = (vfs_node*)malloc(sizeof(vfs_node));
    if (!node) { return NULL; }
    fat_filesystem *priv = self->dev.priv;
=======
static void *load_n_chain(fs_device *self, void *buf, uint32_t c, uint32_t n) {
    if (!self) { return NULL; }
    blk_device *blk = (blk_device*)self->dev.parent;
    if (!blk) { return NULL; }
    fat_device *priv = self->dev.priv;
    if (!priv) { return NULL; }

    uint32_t cluster = c;

    fat_boot_sector *bpb = priv->bpb;
    uint32_t data_start = bpb->reserved_sectors + bpb->fat_count * bpb->fat_size32;
    uint32_t clusters   = (bpb->total_sectors32 - data_start) / bpb->sectors_per_cluster;

    uint8_t spc = bpb->sectors_per_cluster;
    uint16_t bps = bpb->bytes_per_sector;

    char *ptr = (char*)buf;
    uint32_t i = 0;
    for (; i < n && i < clusters; i++) {
        if (cluster < 2 || cluster >= clusters + 2) { return NULL; }
        if (FAT_ENTRY_MASK(priv->fat[cluster]) == FAT_ENTRY_BAD) { return NULL; }
        if (FAT_ENTRY_MASK(priv->fat[cluster]) == FAT_ENTRY_FREE) { return NULL; }
        if (!blk->read(blk, ptr + i*spc*bps, data_start + (cluster-2)*spc, spc)) { return NULL; }
        if (FAT_ENTRY_END(priv->fat[cluster])) { return buf; }      // chain shorter than n: done
        cluster = FAT_ENTRY_MASK(priv->fat[cluster]);
    }

    return (i == n) ? buf : NULL;
}

static int utf16_to_ascii(const uint16_t *str, char *out, int max) {
    int i = 0;
    for (; i < max && str[i] != 0x0000; i++) {
        if (str[i] & 0xFF00 || (str[i] & 0xFF) > 0x7F) { 
            out[i] = '?';
            continue;
        }
        out[i] = (char)(str[i] & 0xFF);
    }
    return i;
}

static uint8_t lfn_checksum(const uint8_t name[11]) {
    uint8_t sum = 0;
    for (int i = 0; i < 11; i++) {
        sum = ((sum & 1) << 7) + (sum >> 1) + name[i];
    }
    return sum;
}

static fat_entry *lfn_chain_valid(fat_entry *lfn) {
    if (lfn->raw[0] == 0x00 || lfn->raw[0] == 0xE5) { return NULL; }
    if (lfn->dir.attr != FAT_ATTR_LFN) { return NULL; }
    if (!(lfn->lfn.order & 0x40)) { return NULL; }      

    int order = lfn->lfn.order & 0x1F;
    if (order < 1 || order > 20) { return NULL; }
    uint8_t checksum = lfn->lfn.checksum;

    for (int i = 0;; i++) {
        if (lfn[i].raw[0] == 0x00 || lfn[i].raw[0] == 0xE5) { return NULL; }
        if (lfn[i].dir.attr == FAT_ATTR_LFN) {
            if (lfn[i].lfn.checksum != checksum) { return NULL; }
            if ((lfn[i].lfn.order & 0x1F) != order) { return NULL; }
            if (i > 0 && (lfn[i].lfn.order & 0x40)) { return NULL; } 
            order--;
        } else {
            if (order) { return NULL; }
            if (checksum != lfn_checksum((const uint8_t*)lfn[i].dir.name)) { return NULL; }
            return &lfn[i];
        }

    }
}

static void lfn_build_name(fat_entry *lfn, char *out) {
    for (int i = 0; lfn[i].dir.attr == FAT_ATTR_LFN ; i++) {
        int order = lfn[i].lfn.order & 0x1F;
        int pos = (order - 1)*13;
        uint16_t lfn16[13]; memset(lfn16, 0, 26);
        memcpy(&lfn16[0], lfn[i].lfn.name1, 10);
        memcpy(&lfn16[5], lfn[i].lfn.name2, 12);
        memcpy(&lfn16[11], lfn[i].lfn.name3, 4);
        utf16_to_ascii(lfn16, &out[pos], 13);
    }
}

static void lower_case(char *str) {
    for (int i = 0; str[i] != 0; i++) {
        if (str[i] >= 0x41 && str[i] <= 0x5A) { str[i] += 0x20; }
    }
}

static int path_next(const char **path, char *out, int max) {
    const char *p = *path;
    while (*p == '/') p++;
    if (!*p) { *path = p; return 0; }

    const char *start = p;
    while (*p && *p != '/') p++;
    int len = (int)(p - start);
    if (len >= max) return -1;

    memcpy(out, start, len);
    out[len] = 0;
    *path = p;
    return len;
}

static void short_name(const fat_dir_entry *e, char *out) {
    int n = 0;

    for (int i = 0; i < 8 && e->name[i] != ' '; i++) {
        char c = e->name[i];
        if (i == 0 && (uint8_t)c == 0x05) { c = (char)0xE5; }
        out[n++] = c;
    }
    out[n] = 0;
    if (e->nt_reserved & 0x08) { lower_case(out); }

    if (e->name[8] != ' ') {
        out[n++] = '.';
        int ext = n;
        for (int i = 8; i < 11 && e->name[i] != ' '; i++) {
            out[n++] = e->name[i];
        }
        out[n] = 0;
        if (e->nt_reserved & 0x10) { lower_case(&out[ext]); }
    }
}

static int name_eq(const char *a, const char *b) {
    while (*a && *b) {
        char x = *a, y = *b;
        if (x >= 'A' && x <= 'Z') { x += 0x20; }
        if (y >= 'A' && y <= 'Z') { y += 0x20; }
        if (x != y) { return 0; }
        a++; b++;
    }
    return *a == *b;
}

//////////////////////////////////////////////////////////////////////

static vfs_node *root(fs_device *self) {
    vfs_node *node = (vfs_node*)malloc(sizeof(vfs_node));
    if (!node) { return NULL; }
    fat_device *priv = self->dev.priv;
>>>>>>> f42887e (no time to save everything seperately)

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

<<<<<<< HEAD
static int readfile(vfs_node *node, void *buf, size_t n) {
    if (!node || !buf) { return 0; }
    
    fs_device *fs = node->fs;
    if (!fs) { return 0; }
    blk_device *blk = (blk_device*)fs->dev.parent;
    if (!blk) { return 0; }
    fat_filesystem *priv = (fat_filesystem*)node->priv;
    if (!priv) { return 0; }

    return 0;
=======
static vfs_node *lookup(vfs_node *dir, const char *path) {
    if (!dir) { return NULL; }
    fat_node_priv *npriv = (fat_node_priv*)dir->priv;
    if (dir->type != VFS_DIR || !(npriv->attr & FAT_ATTR_DIRECTORY)) { return NULL; }
    fs_device *fs = dir->fs;
    fat_device *priv = (fat_device*)fs->dev.priv;

    uint8_t spc = priv->bpb->sectors_per_cluster;
    uint16_t bps = priv->bpb->bytes_per_sector;

    char name[256];
    char pth[256];

    uint32_t cluster = npriv->cluster;
    uint32_t clusters = npriv->clusters;

    int len;
    while ((len = path_next(&path, pth, sizeof(pth))) > 0) {
        uint32_t bytes = spc * bps * clusters;
        int pages = (bytes + sizeof(fat_entry) + 4095) / 4096;
        fat_entry *dir_ptr = alloc_page(pages);
        if (!dir_ptr) { return NULL; }
        memset(dir_ptr, 0, 4096 * pages);
        if (!load_chain(fs, dir_ptr, cluster)) { free_page(dir_ptr, pages); return NULL; }

        fat_dir_entry *found = NULL;
        int found_index = 0;

        for (int i = 0; dir_ptr[i].raw[0]; i++) {
            if (dir_ptr[i].raw[0] == 0xE5) { continue; }        

            if (dir_ptr[i].dir.attr == FAT_ATTR_LFN) {
                if (!(dir_ptr[i].lfn.order & 0x40)) { continue; }        
                fat_entry *entry = lfn_chain_valid(&dir_ptr[i]);
                if (!entry) { continue; }
                memset(name, 0, sizeof(name));
                lfn_build_name(&dir_ptr[i], name);
                if (name_eq(pth, name)) {
                    found = &entry->dir;
                    found_index = (int)(entry - dir_ptr);
                    break;
                }
                continue; 
            }

            if (dir_ptr[i].dir.attr & FAT_ATTR_VOLUME_ID) { continue; }
            short_name(&dir_ptr[i].dir, name);
            if (name_eq(pth, name)) { found = &dir_ptr[i].dir; found_index = i; break; }
        }

        if (!found) { free_page(dir_ptr, pages); return NULL; }

        uint32_t found_cluster = ((uint32_t)found->cluster_hi << 16) | found->cluster_lo;
        uint8_t  found_attr    = found->attr;
        uint32_t found_size    = found->size;

        if ((found_attr & FAT_ATTR_DIRECTORY) && found_cluster == 0) {
            found_cluster = priv->bpb->root_cluster;
        }

        const char *rest = path;
        while (*rest == '/') { rest++; }

        if (*rest) {
            free_page(dir_ptr, pages);
            if (!(found_attr & FAT_ATTR_DIRECTORY)) { return NULL; }
            int c = get_clusters(fs, found_cluster);
            if (c < 0) { return NULL; }
            cluster = found_cluster;
            clusters = c;
            continue;
        }

        vfs_node *node = (vfs_node*)malloc(sizeof(vfs_node));
        fat_node_priv *newnpriv = (fat_node_priv*)malloc(sizeof(fat_node_priv));
        if (!node || !newnpriv) {
            free(node); free(newnpriv); free_page(dir_ptr, pages);
            return NULL;
        }

        int c = 0;
        if (found_cluster) {
            c = get_clusters(fs, found_cluster);
            if (c < 0) { free(node); free(newnpriv); free_page(dir_ptr, pages); return NULL; }
        }

        newnpriv->cluster     = found_cluster;
        newnpriv->clusters    = c;
        newnpriv->dir_cluster = cluster;
        newnpriv->dir_index   = found_index;
        newnpriv->attr        = found_attr;

        node->fs   = fs;
        node->priv = newnpriv;
        node->type = (found_attr & FAT_ATTR_DIRECTORY) ? VFS_DIR : VFS_FILE;
        node->size = (found_attr & FAT_ATTR_DIRECTORY) ? 0 : (uint64_t)found_size;

        free_page(dir_ptr, pages);
        return node;
    }
    return NULL;
}

static void free_node(vfs_node *node) {
    free(node->priv);
    free(node);
}

static int readfile(vfs_node *node, void *buf, size_t n) {
    if (!node || !node->fs || !node->priv || !buf) { return -1; }
    if (node->type != VFS_FILE) { return -1; }

    fat_node_priv *npriv = (fat_node_priv*)node->priv;
    fat_device *priv = (fat_device*)node->fs->dev.priv;

    if (n > node->size) { n = node->size; }
    if (n == 0 || npriv->cluster == 0) { return 0; }

    uint32_t cluster_bytes = priv->bpb->sectors_per_cluster * priv->bpb->bytes_per_sector;
    uint32_t full  = n / cluster_bytes;
    uint32_t bytes = n % cluster_bytes;   

    char *ptr = (char*)buf;
    if (!load_n_chain(node->fs, ptr, npriv->cluster, full)) { return -1; }

    if (bytes) {
        int c_last = npriv->cluster;
        for (uint32_t i = 0; i < full; i++) {
            c_last = get_next_cluster(node->fs, c_last);
            if (c_last < 0) { return -1; }
        }

        uint32_t pages = (cluster_bytes + 4095) / 4096;
        void *rem = (void*)alloc_page(pages);
        if (!rem) { return -1; }

        if (!load_n_chain(node->fs, rem, c_last, 1)) { free_page(rem, pages); return -1; }
        memcpy(ptr+(size_t)full*cluster_bytes, rem, bytes);
        free_page(rem, pages);
    }

    return n;
>>>>>>> f42887e (no time to save everything seperately)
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

<<<<<<< HEAD
    dev->capabilities |= FSDV_FSDEVICE | FSDV_ROOT;
=======
    dev->capabilities |= FSDV_FSDEVICE | FSDV_ROOT | FSDV_LOOKUP | FSDV_FREE_NODE | FSDV_READFILE;
>>>>>>> f42887e (no time to save everything seperately)
    free(bpb);
    return dev->capabilities;

out:
    free(bpb);
    return 0;
}

static void register_device(device *dev) {
    fs_device *fs_dev = (fs_device*)dev;
    blk_device *blk_dev = (blk_device*)(dev->parent);

<<<<<<< HEAD
    fat_filesystem *priv = (fat_filesystem*)malloc(sizeof(fat_filesystem));
=======
    fat_device *priv = (fat_device*)malloc(sizeof(fat_device));
>>>>>>> f42887e (no time to save everything seperately)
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
<<<<<<< HEAD
=======
    fs_dev->ops.lookup = lookup;
    fs_dev->ops.free_node = free_node;
>>>>>>> f42887e (no time to save everything seperately)
    fs_dev->ops.readfile = readfile;

    dev->drv = &drv;
}

static driver drv = {
    .name               = "FAT32 DRIVER",
    .probe              = probe,
    .register_device    = register_device
};
<<<<<<< HEAD
REGISTER_DRIVER(drv);
=======
REGISTER_DRIVER(drv);
>>>>>>> f42887e (no time to save everything seperately)
