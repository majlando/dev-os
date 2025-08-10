// =============================================================================
// dev-os ATA/IDE Disk Driver: Real hardware disk I/O operations
// =============================================================================
// Implements actual disk reading and writing using the ATA/IDE interface.
// This replaces the simulated filesystem with real hardware operations.
// Supports primary and secondary ATA controllers with master/slave drives.
// =============================================================================

#include "kernel.h"
#include "ata.h"

// ATA/IDE port definitions
#define ATA_PRIMARY_IO      0x1F0
#define ATA_PRIMARY_CTRL    0x3F6
#define ATA_SECONDARY_IO    0x170
#define ATA_SECONDARY_CTRL  0x376

// ATA registers (offset from IO base)
#define ATA_REG_DATA        0x00
#define ATA_REG_FEATURES    0x01
#define ATA_REG_SECCOUNT    0x02
#define ATA_REG_SECNUM      0x03
#define ATA_REG_CYLINDER_LOW 0x04
#define ATA_REG_CYLINDER_HIGH 0x05
#define ATA_REG_DRIVE       0x06
#define ATA_REG_STATUS      0x07
#define ATA_REG_COMMAND     0x07

// ATA status bits
#define ATA_STATUS_ERR      0x01
#define ATA_STATUS_DRQ      0x08
#define ATA_STATUS_SRV      0x10
#define ATA_STATUS_DF       0x20
#define ATA_STATUS_RDY      0x40
#define ATA_STATUS_BSY      0x80

// ATA commands
#define ATA_CMD_READ_PIO    0x20
#define ATA_CMD_WRITE_PIO   0x30
#define ATA_CMD_IDENTIFY    0xEC

// Drive information
static ata_drive_t drives[4];  // Primary master/slave, Secondary master/slave
static bool ata_initialized = false;

// Function prototypes
static void ata_wait_400ns(uint16_t io_base);
static void ata_wait_ready(uint16_t io_base);
static bool ata_wait_data_ready(uint16_t io_base);
static void ata_select_drive(uint16_t io_base, uint8_t drive);
static bool ata_identify_drive(uint8_t drive_index);
static void ata_string_swap(char* str, int length);

// Initialize ATA/IDE subsystem
bool ata_initialize(void) {
    if (ata_initialized) {
        return true;
    }
    
    kprintf("Initializing ATA/IDE disk controller...\n");
    
    // Clear drive information
    for (int i = 0; i < 4; i++) {
        drives[i].present = false;
        drives[i].io_base = 0;
        drives[i].ctrl_base = 0;
        drives[i].drive_num = 0;
    }
    
    // Setup drive information
    // Primary controller
    drives[0].io_base = ATA_PRIMARY_IO;
    drives[0].ctrl_base = ATA_PRIMARY_CTRL;
    drives[0].drive_num = 0;  // Master
    
    drives[1].io_base = ATA_PRIMARY_IO;
    drives[1].ctrl_base = ATA_PRIMARY_CTRL;
    drives[1].drive_num = 1;  // Slave
    
    // Secondary controller
    drives[2].io_base = ATA_SECONDARY_IO;
    drives[2].ctrl_base = ATA_SECONDARY_CTRL;
    drives[2].drive_num = 0;  // Master
    
    drives[3].io_base = ATA_SECONDARY_IO;
    drives[3].ctrl_base = ATA_SECONDARY_CTRL;
    drives[3].drive_num = 1;  // Slave
    
    // Identify drives
    int detected_drives = 0;
    for (int i = 0; i < 4; i++) {
        if (ata_identify_drive(i)) {
            detected_drives++;
            kprintf("ATA Drive %d: %s (%d MB)\n", 
                   i, drives[i].model, drives[i].size_mb);
        }
    }
    
    if (detected_drives == 0) {
        kprintf("No ATA drives detected\n");
        return false;
    }
    
    ata_initialized = true;
    kprintf("ATA initialization complete: %d drives detected\n", detected_drives);
    return true;
}

// Wait 400 nanoseconds (required after some operations)
static void ata_wait_400ns(uint16_t io_base) {
    // Read status register 4 times (each read takes ~100ns)
    for (int i = 0; i < 4; i++) {
        inb(io_base + ATA_REG_STATUS);
    }
}

// Wait for drive to be ready (not busy)
static void ata_wait_ready(uint16_t io_base) {
    uint8_t status;
    do {
        status = inb(io_base + ATA_REG_STATUS);
    } while (status & ATA_STATUS_BSY);
}

// Wait for data to be ready for transfer
static bool ata_wait_data_ready(uint16_t io_base) {
    uint8_t status;
    int timeout = 1000000;  // Prevent infinite loops
    
    do {
        status = inb(io_base + ATA_REG_STATUS);
        if (status & ATA_STATUS_ERR) {
            return false;  // Error occurred
        }
        if (status & ATA_STATUS_DRQ) {
            return true;   // Data ready
        }
        timeout--;
    } while (timeout > 0);
    
    return false;  // Timeout
}

// Select drive (master or slave)
static void ata_select_drive(uint16_t io_base, uint8_t drive) {
    uint8_t drive_select = 0xA0 | ((drive & 1) << 4);
    outb(io_base + ATA_REG_DRIVE, drive_select);
    ata_wait_400ns(io_base);
}

// Swap bytes in a string (ATA identify returns words with swapped bytes)
static void ata_string_swap(char* str, int length) {
    for (int i = 0; i < length; i += 2) {
        char temp = str[i];
        str[i] = str[i + 1];
        str[i + 1] = temp;
    }
}

// Identify and initialize a drive
static bool ata_identify_drive(uint8_t drive_index) {
    ata_drive_t* drive = &drives[drive_index];
    uint16_t io_base = drive->io_base;
    
    // Select the drive
    ata_select_drive(io_base, drive->drive_num);
    ata_wait_ready(io_base);
    
    // Send IDENTIFY command
    outb(io_base + ATA_REG_COMMAND, ATA_CMD_IDENTIFY);
    ata_wait_400ns(io_base);
    
    // Check if drive exists
    uint8_t status = inb(io_base + ATA_REG_STATUS);
    if (status == 0) {
        return false;  // No drive
    }
    
    // Wait for data to be ready
    if (!ata_wait_data_ready(io_base)) {
        return false;  // Drive didn't respond or error
    }
    
    // Read identify data (256 words = 512 bytes)
    uint16_t identify_data[256];
    for (int i = 0; i < 256; i++) {
        identify_data[i] = inw(io_base + ATA_REG_DATA);
    }
    
    // Extract drive information
    drive->present = true;
    drive->sectors = ((uint32_t)identify_data[61] << 16) | identify_data[60];
    
    // Calculate size in MB
    drive->size_mb = (drive->sectors * 512) / (1024 * 1024);
    
    // Extract model string (words 27-46, 40 bytes)
    for (int i = 0; i < 40; i++) {
        drive->model[i] = ((char*)identify_data)[54 + i];
    }
    drive->model[40] = '\0';
    
    // Swap byte order in model string
    ata_string_swap(drive->model, 40);
    
    // Trim trailing spaces
    for (int i = 39; i >= 0; i--) {
        if (drive->model[i] == ' ') {
            drive->model[i] = '\0';
        } else {
            break;
        }
    }
    
    return true;
}

// Read sectors from disk
bool ata_read_sectors(uint8_t drive_index, uint32_t lba, uint8_t sector_count, void* buffer) {
    if (!ata_initialized || drive_index >= 4 || !drives[drive_index].present) {
        return false;
    }
    
    ata_drive_t* drive = &drives[drive_index];
    uint16_t io_base = drive->io_base;
    uint16_t* buf = (uint16_t*)buffer;
    
    // Select drive
    ata_select_drive(io_base, drive->drive_num);
    ata_wait_ready(io_base);
    
    // Set up LBA addressing (28-bit LBA mode)
    outb(io_base + ATA_REG_FEATURES, 0x00);
    outb(io_base + ATA_REG_SECCOUNT, sector_count);
    outb(io_base + ATA_REG_SECNUM, lba & 0xFF);
    outb(io_base + ATA_REG_CYLINDER_LOW, (lba >> 8) & 0xFF);
    outb(io_base + ATA_REG_CYLINDER_HIGH, (lba >> 16) & 0xFF);
    outb(io_base + ATA_REG_DRIVE, 0xE0 | ((drive->drive_num & 1) << 4) | ((lba >> 24) & 0x0F));
    
    // Send read command
    outb(io_base + ATA_REG_COMMAND, ATA_CMD_READ_PIO);
    
    // Read sectors
    for (int sector = 0; sector < sector_count; sector++) {
        // Wait for data to be ready
        if (!ata_wait_data_ready(io_base)) {
            return false;
        }
        
        // Read 256 words (512 bytes) per sector
        for (int i = 0; i < 256; i++) {
            buf[sector * 256 + i] = inw(io_base + ATA_REG_DATA);
        }
    }
    
    return true;
}

// Write sectors to disk
bool ata_write_sectors(uint8_t drive_index, uint32_t lba, uint8_t sector_count, const void* buffer) {
    if (!ata_initialized || drive_index >= 4 || !drives[drive_index].present) {
        return false;
    }
    
    ata_drive_t* drive = &drives[drive_index];
    uint16_t io_base = drive->io_base;
    const uint16_t* buf = (const uint16_t*)buffer;
    
    // Select drive
    ata_select_drive(io_base, drive->drive_num);
    ata_wait_ready(io_base);
    
    // Set up LBA addressing (28-bit LBA mode)
    outb(io_base + ATA_REG_FEATURES, 0x00);
    outb(io_base + ATA_REG_SECCOUNT, sector_count);
    outb(io_base + ATA_REG_SECNUM, lba & 0xFF);
    outb(io_base + ATA_REG_CYLINDER_LOW, (lba >> 8) & 0xFF);
    outb(io_base + ATA_REG_CYLINDER_HIGH, (lba >> 16) & 0xFF);
    outb(io_base + ATA_REG_DRIVE, 0xE0 | ((drive->drive_num & 1) << 4) | ((lba >> 24) & 0x0F));
    
    // Send write command
    outb(io_base + ATA_REG_COMMAND, ATA_CMD_WRITE_PIO);
    
    // Write sectors
    for (int sector = 0; sector < sector_count; sector++) {
        // Wait for drive to be ready
        if (!ata_wait_data_ready(io_base)) {
            return false;
        }
        
        // Write 256 words (512 bytes) per sector
        for (int i = 0; i < 256; i++) {
            outw(io_base + ATA_REG_DATA, buf[sector * 256 + i]);
        }
        
        // Wait for write to complete
        ata_wait_ready(io_base);
    }
    
    return true;
}

// Get drive information
bool ata_get_drive_info(uint8_t drive_index, ata_drive_t* info) {
    if (!ata_initialized || drive_index >= 4 || !drives[drive_index].present) {
        return false;
    }
    
    *info = drives[drive_index];
    return true;
}

// Get number of available drives
int ata_get_drive_count(void) {
    if (!ata_initialized) {
        return 0;
    }
    
    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (drives[i].present) {
            count++;
        }
    }
    return count;
}

// Get the primary boot drive index (usually 0)
uint8_t ata_get_boot_drive(void) {
    // Return first available drive
    for (int i = 0; i < 4; i++) {
        if (drives[i].present) {
            return i;
        }
    }
    return 0;  // Default to primary master
}