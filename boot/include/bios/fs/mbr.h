#pragma once

#include <stdint.h>

#define MBR_EMPTY           0x00
#define MBR_FAT32_CHS       0x0B
#define MBR_FAT32_LBA       0x0C
#define MBR_LINUX           0x83
#define MBR_GPT             0xEE
#define MBR_ESP             0xEF

#define MBR_EXTENDED        0x05
#define MBR_EXTENDED_LBA    0x0F
#define MBR_EXTENDED_LINUX  0x85

#define MBR_ACTIVE          0x80

typedef struct {
    uint8_t  status;
    uint8_t  chs_first[3];
    uint8_t  type;
    uint8_t  chs_last[3];
    uint32_t lba_first;
    uint32_t sectors;
} __attribute__((packed)) mbr_entry;

typedef struct {
    uint8_t   bootcode[440];
    uint32_t  disk_signature;
    uint16_t  reserved;
    mbr_entry entries[4];
    uint16_t  signature;
} __attribute__((packed)) mbr;