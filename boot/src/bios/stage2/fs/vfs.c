#include <stdint.h>
#include <fs/mbr.h>

#include <driver/header/blk_device.h>
#include <fs/vfs.h>
#include <mm/alloc.h>
#include <fs/guid.h>

uint64_t vfs_find_esp(blk_device *dev) {
    if (!dev) { return 0; }
    mbr *m = (mbr*)malloc(dev->bps);
    if (!m) { return 0; }
    if (!dev->read(dev, m, 0, 1)) {
        free(m);
        return 0;
    }
    if (m->signature != 0xAA55) {
        free(m);
        return 0;
    }

    int is_mbr = 1;
    for (int i = 0; i < 4; i++) {
        if (m->entries[i].type == MBR_GPT) {
            is_mbr = 0;
            break;
        }
    }

    if (is_mbr) {
        for (int i = 0; i < 4; i++) {
            if (m->entries[i].type == MBR_ESP) {
                uint64_t lba = m->entries[i].lba_first;
                free(m);
                return lba;
            }
        }
    }

    free(m);
    return 0;
}

static int mbr_is_extended(uint8_t type) {
    return type == MBR_EXTENDED || type == MBR_EXTENDED_LBA || type == MBR_EXTENDED_LINUX;
}

int vfs_part_num(blk_device *dev) {
    int partitions = 0;

    if (!dev) { return 0; }
    mbr *m = (mbr*)malloc(dev->bps);
    if (!m) { return 0; }
    mbr *e = NULL;

    if (!dev->read(dev, m, 0, 1)) { goto end; }
    if (m->signature != 0xAA55) { goto end; }

    for (int i = 0; i < 4; i++) {
        if (m->entries[i].type == MBR_GPT) { goto end; }
    }

    uint64_t ext_start = 0, ext_end = 0;
    for (int i = 0; i < 4; i++) {
        mbr_entry *p = &m->entries[i];
        if (p->type == MBR_EMPTY || !p->lba_first || !p->sectors) { continue; }
        if (mbr_is_extended(p->type)) {
            if (!ext_start) {                       
                ext_start = p->lba_first;
                ext_end   = (uint64_t)p->lba_first + p->sectors;
            }
            continue;
        }
        partitions++;
    }
    if (!ext_start) { goto end; }

    e = (mbr*)malloc(dev->bps);
    if (!e) { goto end; }

    uint64_t ebr = ext_start;
    while (1) {
        if (!dev->read(dev, e, ebr, 1)) { goto end; }
        if (e->signature != 0xAA55) { goto end; }

        mbr_entry *part = &e->entries[0];
        if (part->type != MBR_EMPTY && !mbr_is_extended(part->type)
            && part->lba_first && part->sectors
            && ebr + part->lba_first + part->sectors <= ext_end) {
            partitions++;
        }

        mbr_entry *next = &e->entries[1];
        if (!mbr_is_extended(next->type) || !next->lba_first) { goto end; }

        uint64_t next_ebr = ext_start + next->lba_first;
        if (next_ebr <= ebr || next_ebr >= ext_end) { goto end; } 
        ebr = next_ebr;
    }

end:
    free(e);
    free(m);
    return partitions;
}