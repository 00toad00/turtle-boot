#include <stdint.h>

//  libk
#include <string.h>
#include <stdlib.h>

//  Bios
#include <bios/bios_call.h>
#include <bios/halt.h>

//  MM
#include <mm/e820.h>
#include <mm/alloc.h>

//  ACPI
#include <acpi/rsdp.h>
#include <acpi/xsdp.h>
#include <uacpi/kernel_api.h>
#include <uacpi/tables.h>
#include <uacpi/uacpi.h>
#include <uacpi/acpi.h>

//  Driver
#include <driver/header/driver.h>
#include <driver/header/blk_device.h>
#include <driver/header/fb_device.h>
#include <driver/header/con_device.h>
#include <driver/header/fs_device.h>

//  FS
#include <fs/vfs.h>

void main(uint32_t bootdisk) {
    //      Memory Management       //

    //  E820 Memory Map
    e820_entry entry[128];
    int entries = get_e820(128, entry);

    //  Heap initialization
    map.e820 = entry;
    map.entries = entries;
    map.page_size = 4096;
    map.min = (uint32_t)&__boot_end;
    alloc_init(&map, entry);
    malloc_init(2048);

<<<<<<< HEAD
=======
    //      ACPI        //

    rsdp *acpi_ptr = find_rsdp();
    (void)acpi_ptr;
    info.rsdp = acpi_ptr;

    static uint8_t uacpi_buf[4096];
    uacpi_setup_early_table_access(uacpi_buf, sizeof(uacpi_buf));
    uacpi_table mcfg;
    uacpi_table_find_by_signature("MCFG", &mcfg);

>>>>>>> f42887e (no time to save everything seperately)
    //      Device init     //
    device *root_dev = device_root();

    fb_device *fb_dev = (fb_device*)calloc(1, sizeof(fb_device));
    fb_dev->dev.type = DEV_FB;
    device_add_child(root_dev, (device*)fb_dev);

    if (!driver_attach((device*)fb_dev, FBDV_FBDEVICE | FBDV_VGA)) { 
        device_remove_child((device*)fb_dev);
        halt(); 
    }

    con_device *con_dev = (con_device*)calloc(1, sizeof(con_device));
    con_dev->dev.type = DEV_CON;
    device_add_child((device*)fb_dev, (device*)con_dev);

    if (!driver_attach((device*)con_dev, CONDV_CONDEVICE)) { 
        device_remove_child((device*)con_dev);
        halt(); 
    }

<<<<<<< HEAD
=======
    info.con = con_dev;

>>>>>>> f42887e (no time to save everything seperately)
    blk_device *blk_dev = (blk_device*)calloc(1, sizeof(blk_device));
    blk_dev->dev.type = DEV_BLK;
    blk_dev->disk_id = bootdisk;
    blk_dev->start_lba = 0;
    device_add_child(root_dev, (device*)blk_dev);

    if (!driver_attach((device*)blk_dev, BLKDV_BLKDEVICE | BLKDV_READ)) { 
        con_dev->printf(con_dev, "No capable disk driver located!\n Halting execution");
        device_remove_child((device*)blk_dev); 
        halt(); 
    }

    uint64_t esp = vfs_find_esp(blk_dev);
    if (!esp) {
        con_dev->printf(con_dev, "Efi system partition not found! Halting execution");
        halt();
    }
<<<<<<< HEAD

    blk_device *esp_dev = (blk_device*)calloc(1, sizeof(blk_device));
    memcpy(esp_dev, blk_dev, sizeof(blk_device));
    esp_dev->start_lba = esp;
    device_add_child((device*)blk_dev, (device*)esp_dev);

    fs_device *fs_dev = (fs_device*)calloc(1, sizeof(fs_device));
    fs_dev->dev.type = DEV_FS;
    device_add_child((device*)esp_dev, (device*)fs_dev);

    if (!driver_attach((device*)fs_dev, FSDV_FSDEVICE | FSDV_ROOT)) {
        con_dev->printf(con_dev, "No capable fs driver located! Halting execution"); 
        device_remove_child((device*)fs_dev);
        halt();        
    }

    uint8_t m[512];
    esp_dev->read(esp_dev, m, 0, 1);

    for (int i = 0; i < 512; i++) { con_dev->printf(con_dev, "%x ", m[i]); }

    //      ACPI        //

    rsdp *acpi_ptr = find_rsdp();
    (void)acpi_ptr;
=======

    blk_device *esp_dev = (blk_device*)calloc(1, sizeof(blk_device));
    memcpy(esp_dev, blk_dev, sizeof(blk_device));
    esp_dev->start_lba = esp;
    device_add_child((device*)blk_dev, (device*)esp_dev);

    fs_device *fs_dev = (fs_device*)calloc(1, sizeof(fs_device));
    fs_dev->dev.type = DEV_FS;
    device_add_child((device*)esp_dev, (device*)fs_dev);

    if (!driver_attach((device*)fs_dev, FSDV_FSDEVICE | FSDV_ROOT | FSDV_FREE_NODE | FSDV_LOOKUP | FSDV_READFILE)) {
        con_dev->printf(con_dev, "No capable fs driver located! Halting execution"); 
        device_remove_child((device*)fs_dev);
        halt();        
    }
    vfs_node *root = fs_dev->ops.root(fs_dev);

    
>>>>>>> f42887e (no time to save everything seperately)
    
    halt();
}
