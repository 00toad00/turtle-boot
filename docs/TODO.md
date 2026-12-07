# TODO

Open work in stage 2, as of 2026-12-05. Bugs first, then missing features.

## Bugs

### 1. CHS disk driver ignores `start_lba`
`boot/src/bios/stage2/driver/drivers/bios_disk.c` (`read` / `write`)

`bios_ext_disk.c` adds `self->start_lba` to every LBA; the CHS driver does not.
On a BIOS without INT 13h extensions the ESP device reads the disk's MBR
instead of the FAT boot sector, and the FAT probe fails.

- [ ] Add `lba += self->start_lba;` at the top of `read` and `write`, before
      the bounds check and `lba_to_chs`.

### 2. `register_device` cannot report failure
`boot/src/bios/stage2/driver/drivers/fs/fat.c` (`register_device`),
`boot/src/bios/stage2/driver/driver.c` (`driver_attach`)

If `malloc`, `alloc_page` or the FAT read fails, `register_device` returns
silently, `driver_attach` still returns the driver, and `main` calls
`fs_dev->ops.root`, which is NULL. `dev->priv` is also left pointing at freed
memory on those paths.

- [ ] Change `register_device` to return `int`; have `driver_attach` return
      NULL on failure.
- [ ] Clear `dev->priv` on every failure path in the FAT `register_device`.
- [ ] Update all drivers (bios_disk, bios_ext_disk, vesa, console, fat) to the
      new signature.

### 3. ESP block device has the whole disk's size
`boot/src/bios/stage2/main/main.c` (ESP setup), `boot/src/bios/stage2/fs/vfs.c`

`esp_dev` is a `memcpy` of `blk_dev`, so `sectors` is the disk size, not the
partition size. Reads past the end of the partition are not caught.

- [ ] Have `find_esp` also return the partition length (`entries[i].sectors`).
- [ ] Set `esp_dev->sectors` from it.
- [ ] Add the `lba + n > self->sectors` bounds check to `bios_ext_disk.c`
      (`read` and `write`); the CHS driver already has it.

### 4. `get_clusters` trusts the FAT
`boot/src/bios/stage2/driver/drivers/fs/fat.c` (`get_clusters`)

- [ ] Reject cluster numbers `< 2` or `>= clusters + 2` before indexing
      `priv->fat` (out-of-bounds read on a corrupt FAT).
- [ ] Bound the loop by the volume's cluster count instead of `UINT32_MAX`, so
      a chain cycle (A -> B -> A) terminates.
- [ ] Add a return after the loop (falls off the end of a non-void function).
- [ ] Remove the unused `blk_dev` variable.
- [ ] Store the cluster count from `probe` in `fat_dev_priv` so it is
      available here.

### 5. Uninitialized / wrong fields in `root()`
`boot/src/bios/stage2/driver/drivers/fs/fat.c` (`root`)

- [ ] `npriv->dir_cluster` is never set: use `calloc` or set it explicitly.
- [ ] Root directory gets `FAT_ATTR_ARCHIVE`; should be `FAT_ATTR_DIRECTORY`.
- [ ] Drop the `free(npriv)` in the `!npriv` branch (no-op).

## Missing features

### Filesystem
- [ ] FAT32 `lookup` (8.3 names + LFN entries).
- [ ] FAT32 `readdir`.
- [ ] FAT32 `readfile` (follow the cluster chain, read `size` bytes).
- [ ] FAT32 `writefile` (needs FAT updates, mirrored to `fat2` / all FAT
      copies; `fat2` is currently always NULL).
- [ ] Path resolution in the VFS (e.g. `/EFI/BOOT/...`) on top of `lookup`.
- [ ] Advertise only the `FSDV_*` caps that are actually implemented.

### Partitions
- [ ] GPT support in `find_esp` (currently returns 0 when it sees a protective
      MBR, type `0xEE`).
- [ ] Optionally accept FAT32 partitions of type `0x0B` / `0x0C` as a fallback
      when no `0xEF` partition exists.

### `bios_call`
`boot/src/bios/stage2/bios/bios_call.S`

`saved_idtr`, `rm_idtr` and `int_enable` are declared but unused. This is fine
while stage 2 never loads a protected-mode IDT, but once it does:

- [ ] `sidt saved_idtr` and `lidt rm_idtr` before `sti` in real mode.
- [ ] `lidt saved_idtr` after returning to protected mode.
- [ ] Restore the caller's interrupt flag instead of always leaving IF clear.

### Boot flow
- [ ] ACPI: `find_rsdp()` result is currently discarded.
- [ ] Load the kernel/next stage from the ESP and hand off (memory map,
      framebuffer, RSDP, boot disk).

## Cleanups
- [ ] `main.c`: `(void*)acpi_ptr;` -> `(void)acpi_ptr;`.
- [ ] `dev_type_name` (`driver.c`): add a `DEV_FS` case.
- [ ] FAT `register_device` re-reads the boot sector that `probe` already read.
- [ ] Factor the chunking / retry loop shared by `bios_disk.c` and
      `bios_ext_disk.c`.
- [ ] Move `fat_dev_priv` / `fat_node_priv` out of the public `fat.h` into
      `fat.c`.
