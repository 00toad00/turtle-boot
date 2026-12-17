#pragma once

#include <driver/header/blk_device.h>
#include <fs/guid.h>
#include <stddef.h>

struct fs_device;

<<<<<<< HEAD
typedef struct {
    uint64_t start_lba;
    uint64_t sectors;

    uint32_t    mbr_id;
    guid        gpt_guid;
} volume;

=======
>>>>>>> f42887e (no time to save everything seperately)
typedef enum {
    VFS_FILE = 1,
    VFS_DIR,
} vfs_type;

typedef struct vfs_node {
    struct fs_device    *fs;
    vfs_type            type;
    uint64_t            size;
    void                *priv;
} vfs_node;

typedef struct {
    vfs_node    *(*root)(struct fs_device *fs);
    vfs_node    *(*lookup)(vfs_node *dir, const char *name);
<<<<<<< HEAD
    int         (*readfile)(vfs_node *node, void *buf, size_t n);
    int         (*writefile)(vfs_node *node, void *buf, size_t n);
    int         (*readdir)(vfs_node *node, void *buf, size_t n);
=======
    void        (*free_node)(vfs_node *node);

    int         (*readfile)(vfs_node *node, void *buf, size_t n);
    int         (*writefile)(vfs_node *node, void *buf, size_t n);
    
>>>>>>> f42887e (no time to save everything seperately)
} vfs_ops;

uint64_t vfs_find_esp(blk_device *dev);
int vfs_part_num(blk_device *dev);