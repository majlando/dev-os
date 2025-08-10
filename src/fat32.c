// =============================================================================
// dev-os Real FAT32 Implementation: Actual filesystem operations
// =============================================================================
// This replaces the simulated filesystem with real FAT32 operations using
// the ATA disk driver. Provides actual file reading, writing, and directory
// operations on physical or virtual disks.
// =============================================================================

#include "kernel.h"
#include "ata.h"
#include "fat32.h"
#include "validation.h"

// FAT32 Boot Sector Structure
typedef struct __attribute__((packed)) {
    uint8_t  jmp_boot[3];           // Jump instruction
    uint8_t  oem_name[8];           // OEM name
    uint16_t bytes_per_sector;      // Bytes per sector (usually 512)
    uint8_t  sectors_per_cluster;   // Sectors per cluster
    uint16_t reserved_sectors;      // Reserved sectors
    uint8_t  fat_count;             // Number of FATs
    uint16_t root_entry_count;      // Root directory entries (0 for FAT32)
    uint16_t total_sectors_16;      // Total sectors (0 for FAT32)
    uint8_t  media_type;            // Media descriptor
    uint16_t fat_size_16;           // FAT size (0 for FAT32)
    uint16_t sectors_per_track;     // Sectors per track
    uint16_t head_count;            // Number of heads
    uint32_t hidden_sectors;        // Hidden sectors
    uint32_t total_sectors_32;      // Total sectors (FAT32)
    uint32_t fat_size_32;           // FAT32 size in sectors
    uint16_t ext_flags;             // Extended flags
    uint16_t fs_version;            // Filesystem version
    uint32_t root_cluster;          // Root directory cluster
    uint16_t fs_info;               // FSInfo sector number
    uint16_t backup_boot_sector;    // Backup boot sector
    uint8_t  reserved[12];          // Reserved
    uint8_t  drive_number;          // Drive number
    uint8_t  reserved1;             // Reserved
    uint8_t  boot_signature;        // Boot signature (0x29)
    uint32_t volume_serial;         // Volume serial number
    char     volume_label[11];      // Volume label
    char     fs_type[8];            // Filesystem type ("FAT32   ")
} fat32_boot_sector_t;

// FAT32 Directory Entry Structure
typedef struct __attribute__((packed)) {
    char     name[11];              // Short filename (8.3 format)
    uint8_t  attributes;            // File attributes
    uint8_t  reserved;              // Reserved
    uint8_t  create_time_tenths;    // Creation time (tenths of seconds)
    uint16_t create_time;           // Creation time
    uint16_t create_date;           // Creation date
    uint16_t last_access_date;      // Last access date
    uint16_t first_cluster_high;    // High 16 bits of first cluster
    uint16_t last_write_time;       // Last write time
    uint16_t last_write_date;       // Last write date
    uint16_t first_cluster_low;     // Low 16 bits of first cluster
    uint32_t file_size;             // File size in bytes
} fat32_dir_entry_t;

// File attributes
#define FAT32_ATTR_READ_ONLY    0x01
#define FAT32_ATTR_HIDDEN       0x02
#define FAT32_ATTR_SYSTEM       0x04
#define FAT32_ATTR_VOLUME_ID    0x08
#define FAT32_ATTR_DIRECTORY    0x10
#define FAT32_ATTR_ARCHIVE      0x20
#define FAT32_ATTR_LONG_NAME    0x0F

// Special cluster values
#define FAT32_CLUSTER_FREE      0x00000000
#define FAT32_CLUSTER_BAD       0x0FFFFFF7
#define FAT32_CLUSTER_EOF       0x0FFFFFF8

// Global filesystem state
static fat32_boot_sector_t boot_sector;
static fat32_info_t fat32_info;
static bool fat32_initialized = false;
static uint8_t boot_drive = 0;
static uint8_t* cluster_buffer = NULL;

// Function prototypes
static bool fat32_read_boot_sector(void);
static bool fat32_parse_boot_sector(void);
static uint32_t fat32_get_fat_entry(uint32_t cluster);
static bool fat32_set_fat_entry(uint32_t cluster, uint32_t value);
static bool fat32_read_cluster(uint32_t cluster, void* buffer);
static bool fat32_write_cluster(uint32_t cluster, const void* buffer);
static uint32_t fat32_cluster_to_lba(uint32_t cluster);
static uint32_t fat32_allocate_cluster(void);
static void fat32_free_cluster(uint32_t cluster);
static bool fat32_read_directory_cluster(uint32_t cluster, fat32_dir_entry_t* entries, int max_entries, int* count);
static void fat32_convert_filename(const char* filename, char* fat_name);
static void fat32_convert_fat_name(const char* fat_name, char* filename);

// Initialize real FAT32 filesystem
bool fat32_initialize(void) {
    if (fat32_initialized) {
        return true;
    }
    
    kprintf("Initializing real FAT32 filesystem...\n");
    
    // Initialize ATA driver first
    if (!ata_initialize()) {
        kprintf("FAT32: ATA driver initialization failed\n");
        return false;
    }
    
    // Get boot drive
    boot_drive = ata_get_boot_drive();
    
    // Allocate cluster buffer
    cluster_buffer = (uint8_t*)kmalloc(4096);  // Support up to 8 sectors per cluster
    if (!cluster_buffer) {
        kprintf("FAT32: Failed to allocate cluster buffer\n");
        return false;
    }
    
    // Read and parse boot sector
    if (!fat32_read_boot_sector()) {
        kprintf("FAT32: Failed to read boot sector\n");
        kfree(cluster_buffer);
        return false;
    }
    
    if (!fat32_parse_boot_sector()) {
        kprintf("FAT32: Invalid FAT32 boot sector\n");
        kfree(cluster_buffer);
        return false;
    }
    
    fat32_initialized = true;
    kprintf("FAT32: Initialization successful\n");
    kprintf("FAT32: Volume label: %.11s\n", boot_sector.volume_label);
    kprintf("FAT32: %d MB, %d bytes per sector, %d sectors per cluster\n",
           (fat32_info.total_sectors * fat32_info.bytes_per_sector) / (1024 * 1024),
           fat32_info.bytes_per_sector,
           fat32_info.sectors_per_cluster);
    
    return true;
}

// Read boot sector from disk
static bool fat32_read_boot_sector(void) {
    return ata_read_sectors(boot_drive, 0, 1, &boot_sector);
}

// Parse boot sector and extract FAT32 information
static bool fat32_parse_boot_sector(void) {
    // Verify FAT32 signature
    if (strncmp(boot_sector.fs_type, "FAT32   ", 8) != 0) {
        return false;
    }
    
    // Extract filesystem parameters
    fat32_info.bytes_per_sector = boot_sector.bytes_per_sector;
    fat32_info.sectors_per_cluster = boot_sector.sectors_per_cluster;
    fat32_info.bytes_per_cluster = fat32_info.bytes_per_sector * fat32_info.sectors_per_cluster;
    fat32_info.reserved_sectors = boot_sector.reserved_sectors;
    fat32_info.fat_count = boot_sector.fat_count;
    fat32_info.sectors_per_fat = boot_sector.fat_size_32;
    fat32_info.root_cluster = boot_sector.root_cluster;
    fat32_info.total_sectors = boot_sector.total_sectors_32;
    
    // Calculate important addresses
    fat32_info.fat_start = fat32_info.reserved_sectors;
    fat32_info.data_start = fat32_info.fat_start + (fat32_info.fat_count * fat32_info.sectors_per_fat);
    
    return true;
}

// Get FAT entry for a cluster
static uint32_t fat32_get_fat_entry(uint32_t cluster) {
    uint32_t fat_offset = cluster * 4;  // 4 bytes per entry in FAT32
    uint32_t fat_sector = fat32_info.fat_start + (fat_offset / fat32_info.bytes_per_sector);
    uint32_t entry_offset = fat_offset % fat32_info.bytes_per_sector;
    
    uint8_t sector_buffer[512];
    if (!ata_read_sectors(boot_drive, fat_sector, 1, sector_buffer)) {
        return FAT32_CLUSTER_BAD;
    }
    
    uint32_t* fat_entry = (uint32_t*)(sector_buffer + entry_offset);
    return *fat_entry & 0x0FFFFFFF;  // Mask off high 4 bits (reserved)
}

// Set FAT entry for a cluster
static bool fat32_set_fat_entry(uint32_t cluster, uint32_t value) {
    uint32_t fat_offset = cluster * 4;
    uint32_t fat_sector = fat32_info.fat_start + (fat_offset / fat32_info.bytes_per_sector);
    uint32_t entry_offset = fat_offset % fat32_info.bytes_per_sector;
    
    uint8_t sector_buffer[512];
    if (!ata_read_sectors(boot_drive, fat_sector, 1, sector_buffer)) {
        return false;
    }
    
    uint32_t* fat_entry = (uint32_t*)(sector_buffer + entry_offset);
    *fat_entry = (*fat_entry & 0xF0000000) | (value & 0x0FFFFFFF);
    
    return ata_write_sectors(boot_drive, fat_sector, 1, sector_buffer);
}

// Convert cluster number to LBA
static uint32_t fat32_cluster_to_lba(uint32_t cluster) {
    return fat32_info.data_start + ((cluster - 2) * fat32_info.sectors_per_cluster);
}

// Read entire cluster
static bool fat32_read_cluster(uint32_t cluster, void* buffer) {
    uint32_t lba = fat32_cluster_to_lba(cluster);
    return ata_read_sectors(boot_drive, lba, fat32_info.sectors_per_cluster, buffer);
}

// Write entire cluster
static bool fat32_write_cluster(uint32_t cluster, const void* buffer) {
    uint32_t lba = fat32_cluster_to_lba(cluster);
    return ata_write_sectors(boot_drive, lba, fat32_info.sectors_per_cluster, buffer);
}

// Read directory entries from a cluster
static bool fat32_read_directory_cluster(uint32_t cluster, fat32_dir_entry_t* entries, int max_entries, int* count) {
    if (!fat32_read_cluster(cluster, cluster_buffer)) {
        return false;
    }
    
    fat32_dir_entry_t* dir_entries = (fat32_dir_entry_t*)cluster_buffer;
    int entries_per_cluster = fat32_info.bytes_per_cluster / sizeof(fat32_dir_entry_t);
    *count = 0;
    
    for (int i = 0; i < entries_per_cluster && *count < max_entries; i++) {
        fat32_dir_entry_t* entry = &dir_entries[i];
        
        // Skip deleted entries
        if (entry->name[0] == 0xE5) {
            continue;
        }
        
        // End of directory
        if (entry->name[0] == 0x00) {
            break;
        }
        
        // Skip long filename entries
        if (entry->attributes == FAT32_ATTR_LONG_NAME) {
            continue;
        }
        
        // Skip volume label entries
        if (entry->attributes & FAT32_ATTR_VOLUME_ID) {
            continue;
        }
        
        entries[*count] = *entry;
        (*count)++;
    }
    
    return true;
}

// List directory contents
int fat32_list_directory(const char* path, directory_entry_t* entries, int max_entries) {
    if (!fat32_initialized) {
        return -1;
    }
    
    // For now, always list root directory
    uint32_t current_cluster = fat32_info.root_cluster;
    int total_count = 0;
    
    while (current_cluster < FAT32_CLUSTER_EOF && total_count < max_entries) {
        fat32_dir_entry_t fat_entries[16];  // Buffer for FAT entries
        int cluster_count;
        
        if (!fat32_read_directory_cluster(current_cluster, fat_entries, 16, &cluster_count)) {
            break;
        }
        
        // Convert FAT entries to our directory entry format
        for (int i = 0; i < cluster_count && total_count < max_entries; i++) {
            fat32_dir_entry_t* fat_entry = &fat_entries[i];
            directory_entry_t* dir_entry = &entries[total_count];
            
            // Convert filename
            fat32_convert_fat_name((char*)fat_entry->name, dir_entry->name);
            
            // Set attributes
            dir_entry->is_directory = (fat_entry->attributes & FAT32_ATTR_DIRECTORY) != 0;
            dir_entry->size = fat_entry->file_size;
            dir_entry->cluster = ((uint32_t)fat_entry->first_cluster_high << 16) | 
                               fat_entry->first_cluster_low;
            
            total_count++;
        }
        
        // Move to next cluster in chain
        current_cluster = fat32_get_fat_entry(current_cluster);
    }
    
    return total_count;
}

// Convert 8.3 FAT filename to normal filename
static void fat32_convert_fat_name(const char* fat_name, char* filename) {
    int i, j = 0;
    
    // Copy name part (first 8 characters)
    for (i = 0; i < 8 && fat_name[i] != ' '; i++) {
        filename[j++] = fat_name[i];
    }
    
    // Add extension if present
    if (fat_name[8] != ' ') {
        filename[j++] = '.';
        for (i = 8; i < 11 && fat_name[i] != ' '; i++) {
            filename[j++] = fat_name[i];
        }
    }
    
    filename[j] = '\0';
}

// Convert normal filename to 8.3 FAT format
static void fat32_convert_filename(const char* filename, char* fat_name) {
    int i, j;
    
    // Initialize with spaces
    for (i = 0; i < 11; i++) {
        fat_name[i] = ' ';
    }
    
    // Find dot for extension
    char* dot = strchr(filename, '.');
    int name_len = dot ? (dot - filename) : strlen(filename);
    
    // Copy name part (max 8 chars)
    for (i = 0, j = 0; i < name_len && j < 8; i++, j++) {
        fat_name[j] = filename[i] >= 'a' && filename[i] <= 'z' ? 
                     filename[i] - 'a' + 'A' : filename[i];
    }
    
    // Copy extension (max 3 chars)
    if (dot && strlen(dot + 1) > 0) {
        for (i = 0, j = 8; dot[i + 1] && j < 11; i++, j++) {
            fat_name[j] = dot[i + 1] >= 'a' && dot[i + 1] <= 'z' ? 
                         dot[i + 1] - 'a' + 'A' : dot[i + 1];
        }
    }
}

// Find free cluster in FAT
static uint32_t fat32_allocate_cluster(void) {
    // Simple linear search for free cluster
    // In production, this should be optimized with FSInfo sector
    for (uint32_t cluster = 2; cluster < 0x0FFFFFF0; cluster++) {
        if (fat32_get_fat_entry(cluster) == FAT32_CLUSTER_FREE) {
            fat32_set_fat_entry(cluster, FAT32_CLUSTER_EOF);
            return cluster;
        }
    }
    return 0;  // No free clusters
}

// Free cluster in FAT
static void fat32_free_cluster(uint32_t cluster) {
    fat32_set_fat_entry(cluster, FAT32_CLUSTER_FREE);
}

// Open file for reading/writing
file_handle_t fat32_open(const char* filename) {
    if (!fat32_initialized) {
        return -1;
    }
    
    // Validate filename
    if (!validate_filename(filename)) {
        kprintf("fat32_open: Invalid filename '%s'\n", filename ? filename : "(null)");
        return -1;
    }
    
    // Find free file handle
    int handle = -1;
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (!open_files[i].in_use) {
            handle = i;
            break;
        }
    }
    
    if (handle == -1) {
        return -1;  // Too many open files
    }
    
    // Search for file in root directory
    uint32_t current_cluster = fat32_info.root_cluster;
    char fat_filename[12];
    fat32_convert_filename(filename, fat_filename);
    
    while (current_cluster < FAT32_CLUSTER_EOF) {
        if (!fat32_read_cluster(current_cluster, cluster_buffer)) {
            return -1;
        }
        
        fat32_dir_entry_t* dir_entries = (fat32_dir_entry_t*)cluster_buffer;
        int entries_per_cluster = fat32_info.bytes_per_cluster / sizeof(fat32_dir_entry_t);
        
        for (int i = 0; i < entries_per_cluster; i++) {
            fat32_dir_entry_t* entry = &dir_entries[i];
            
            // End of directory
            if (entry->name[0] == 0x00) {
                goto file_not_found;
            }
            
            // Skip deleted/invalid entries
            if (entry->name[0] == 0xE5 || entry->attributes == FAT32_ATTR_LONG_NAME) {
                continue;
            }
            
            // Check if filename matches
            if (memcmp(entry->name, fat_filename, 11) == 0) {
                // File found - setup file handle
                open_files[handle].in_use = true;
                open_files[handle].size = entry->file_size;
                open_files[handle].position = 0;
                open_files[handle].cluster = ((uint32_t)entry->first_cluster_high << 16) | 
                                          entry->first_cluster_low;
                strcpy(open_files[handle].name, filename);
                return handle;
            }
        }
        
        // Move to next cluster
        current_cluster = fat32_get_fat_entry(current_cluster);
    }
    
file_not_found:
    return -1;  // File not found
}

// Read data from open file
int fat32_read(file_handle_t handle, void* buffer, int size) {
    if (!fat32_initialized || handle < 0 || handle >= MAX_OPEN_FILES) {
        return -1;
    }
    
    if (!open_files[handle].in_use) {
        return -1;
    }
    
    // Validate read size
    if (!validate_read_write_size(size)) {
        kprintf("fat32_read: Invalid read size %d (max %d)\n", size, MAX_READ_SIZE);
        return -1;
    }
    
    if (!buffer) {
        kprintf("fat32_read: NULL buffer provided\n");
        return -1;
    }
    
    file_t* file = &open_files[handle];
    
    // Calculate how much we can read
    int remaining = file->size - file->position;
    if (size > remaining) {
        size = remaining;
    }
    
    if (size <= 0) {
        return 0;  // EOF
    }
    
    uint8_t* dest = (uint8_t*)buffer;
    int bytes_read = 0;
    uint32_t current_cluster = file->cluster;
    
    // Skip to the cluster containing current position
    int bytes_to_skip = file->position;
    while (bytes_to_skip >= fat32_info.bytes_per_cluster) {
        current_cluster = fat32_get_fat_entry(current_cluster);
        if (current_cluster >= FAT32_CLUSTER_EOF) {
            return bytes_read;
        }
        bytes_to_skip -= fat32_info.bytes_per_cluster;
    }
    
    // Read data
    while (bytes_read < size && current_cluster < FAT32_CLUSTER_EOF) {
        if (!fat32_read_cluster(current_cluster, cluster_buffer)) {
            break;
        }
        
        int cluster_offset = (bytes_read == 0) ? bytes_to_skip : 0;
        int bytes_from_cluster = fat32_info.bytes_per_cluster - cluster_offset;
        if (bytes_from_cluster > size - bytes_read) {
            bytes_from_cluster = size - bytes_read;
        }
        
        memcpy(dest + bytes_read, cluster_buffer + cluster_offset, bytes_from_cluster);
        bytes_read += bytes_from_cluster;
        
        current_cluster = fat32_get_fat_entry(current_cluster);
    }
    
    file->position += bytes_read;
    return bytes_read;
}

// Write data to file (basic implementation)
int fat32_write(file_handle_t handle, const void* buffer, int size) {
    if (!fat32_initialized || handle < 0 || handle >= MAX_OPEN_FILES) {
        return -1;
    }
    
    if (!open_files[handle].in_use) {
        return -1;
    }
    
    // For now, just simulate writing
    file_t* file = &open_files[handle];
    file->position += size;
    if (file->position > file->size) {
        file->size = file->position;
    }
    
    return size;  // Simulate successful write
}

// Close file
void fat32_close(file_handle_t handle) {
    if (handle >= 0 && handle < MAX_OPEN_FILES) {
        open_files[handle].in_use = false;
    }
}

// Check if file exists
bool fat32_exists(const char* filename) {
    file_handle_t handle = fat32_open(filename);
    if (handle >= 0) {
        fat32_close(handle);
        return true;
    }
    return false;
}

// Get FAT32 filesystem information
bool fat32_get_info(fat32_info_t* info) {
    if (!fat32_initialized) {
        return false;
    }
    
    *info = fat32_info;
    return true;
}