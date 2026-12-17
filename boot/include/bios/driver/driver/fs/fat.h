#pragma once

#include <stdint.h>

typedef uint32_t fat;

typedef struct {
    uint8_t  jmp[3];
    char     oem_name[8];
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t  fat_count;
    uint16_t root_entry_count;
    uint16_t total_sectors16;
    uint8_t  media;
    uint16_t fat_size16;
    uint16_t sectors_per_track;
    uint16_t heads;
    uint32_t hidden_sectors;
    uint32_t total_sectors32;
    uint32_t fat_size32;
    uint16_t ext_flags;
    uint16_t fs_version;
    uint32_t root_cluster;
    uint16_t fs_info;
    uint16_t backup_boot_sector;
    uint8_t  reserved[12];
    uint8_t  drive_number;
    uint8_t  reserved1;
    uint8_t  boot_signature;
    uint32_t volume_id;
    char     volume_label[11];
    char     fs_type[8];
    uint8_t  boot_code[420];
    uint16_t signature;
} __attribute__((packed)) fat_boot_sector;

#define FAT_ATTR_READ_ONLY  0x01
#define FAT_ATTR_HIDDEN     0x02
#define FAT_ATTR_SYSTEM     0x04
#define FAT_ATTR_VOLUME_ID  0x08
#define FAT_ATTR_DIRECTORY  0x10
#define FAT_ATTR_ARCHIVE    0x20
#define FAT_ATTR_LFN        0x0F

typedef struct {
    char     name[11];
    uint8_t  attr;
    uint8_t  nt_reserved;
    uint8_t  create_time_tenth;
    uint16_t create_time;
    uint16_t create_date;
    uint16_t access_date;
    uint16_t cluster_hi;
    uint16_t write_time;
    uint16_t write_date;
    uint16_t cluster_lo;
    uint32_t size;
} __attribute__((packed)) fat_dir_entry;

#define FAT_LFN_LAST        0x40

typedef struct {
    uint8_t  order;
    uint16_t name1[5];
    uint8_t  attr;
    uint8_t  type;
    uint8_t  checksum;
    uint16_t name2[6];
    uint16_t cluster;
    uint16_t name3[2];
} __attribute__((packed)) fat_lfn_entry;

typedef union {
    fat_dir_entry dir;
    fat_lfn_entry lfn;
    uint8_t       raw[32];
} fat_entry;

#define FAT_ENTRY_MASK(x)   ((x) & 0x0FFFFFFF)
#define FAT_ENTRY_FREE      0x00000000
#define FAT_ENTRY_BAD       0x0FFFFFF7
#define FAT_ENTRY_END(x)    (FAT_ENTRY_MASK(x) >= 0x0FFFFFF8)

typedef struct {
    fat_boot_sector *bpb;
    fat             *fat;
    fat             *fat2;
    vfs_node        *root;
<<<<<<< HEAD
} fat_filesystem;
=======
} fat_device;
>>>>>>> f42887e (no time to save everything seperately)

typedef struct {
    uint32_t cluster;
    uint32_t clusters;
    uint32_t dir_cluster;
    uint32_t dir_index;
    uint8_t  attr;
<<<<<<< HEAD
} fat_node_priv;
=======
} fat_node_priv;
>>>>>>> f42887e (no time to save everything seperately)
