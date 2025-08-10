// =============================================================================
// dev-os ATA/IDE Driver: Header file
// =============================================================================

#ifndef ATA_H
#define ATA_H

#include "kernel.h"

// ATA drive structure
typedef struct {
    bool present;           // Is drive present?
    uint16_t io_base;       // Base I/O port
    uint16_t ctrl_base;     // Control port
    uint8_t drive_num;      // 0 = master, 1 = slave
    uint32_t sectors;       // Total sectors on drive
    uint32_t size_mb;       // Size in megabytes
    char model[41];         // Drive model string
} ata_drive_t;

// ATA driver functions
bool ata_initialize(void);
bool ata_read_sectors(uint8_t drive_index, uint32_t lba, uint8_t sector_count, void* buffer);
bool ata_write_sectors(uint8_t drive_index, uint32_t lba, uint8_t sector_count, const void* buffer);
bool ata_get_drive_info(uint8_t drive_index, ata_drive_t* info);
int ata_get_drive_count(void);
uint8_t ata_get_boot_drive(void);

#endif // ATA_H