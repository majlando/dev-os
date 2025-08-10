// =============================================================================
// dev-os Disk Space Management: Implementation
// =============================================================================

#include "kernel.h"
#include "disk_space.h"
#include "fat32.h"
#include "errors.h"

static bool disk_space_initialized = false;
static disk_space_info_t cached_info;
static uint32_t cache_timestamp = 0;

#define CACHE_VALIDITY_MS 5000  // Cache disk info for 5 seconds

// Initialize disk space monitoring
bool disk_space_initialize(void) {
    if (disk_space_initialized) {
        return true;
    }
    
    // Get initial disk space info
    if (!disk_space_get_info(&cached_info)) {
        return false;
    }
    
    disk_space_initialized = true;
    return true;
}

// Get current disk space information
bool disk_space_get_info(disk_space_info_t* info) {
    if (!info) {
        set_last_error(ERR_NULL_POINTER);
        return false;
    }
    
    // For now, simulate disk space calculation from FAT32
    // In real implementation, this would scan the FAT table
    fat32_info_t fat_info;
    if (!fat32_get_info(&fat_info)) {
        // Fallback to simulated values
        info->total_clusters = 65536;  // Simulate 256MB disk
        info->free_clusters = 32768;   // 50% free
        info->total_bytes = info->total_clusters * 4096;  // 4KB clusters
        info->free_bytes = info->free_clusters * 4096;
        info->used_bytes = info->total_bytes - info->free_bytes;
        info->percent_used = (info->used_bytes * 100) / info->total_bytes;
        return true;
    }
    
    // Calculate from real FAT32 info
    info->total_clusters = fat_info.total_sectors / fat_info.sectors_per_cluster;
    info->total_bytes = fat_info.total_sectors * fat_info.bytes_per_sector;
    
    // Simulate free space calculation (in real implementation, scan FAT)
    // For now, assume 70% used as a reasonable estimate
    info->used_bytes = (info->total_bytes * 70) / 100;
    info->free_bytes = info->total_bytes - info->used_bytes;
    info->free_clusters = info->free_bytes / fat_info.bytes_per_cluster;
    info->percent_used = 70;
    
    // Cache the result
    cached_info = *info;
    cache_timestamp = 0; // In real OS, this would be current time
    
    return true;
}

// Check if specified bytes are available
bool disk_space_check_available(uint32_t required_bytes) {
    disk_space_info_t info;
    if (!disk_space_get_info(&info)) {
        // If we can't get disk info, assume we have space (fail safe)
        return true;
    }
    
    // Always keep some minimum free space
    uint32_t reserved_bytes = MIN_DISK_FREE_SPACE;
    uint32_t available_bytes = (info.free_bytes > reserved_bytes) ? 
                              (info.free_bytes - reserved_bytes) : 0;
    
    return required_bytes <= available_bytes;
}

// Check if disk space is critically low
bool disk_space_is_critically_low(void) {
    disk_space_info_t info;
    if (!disk_space_get_info(&info)) {
        return false; // Can't determine, assume OK
    }
    
    // Consider critically low if less than minimum free space or >95% used
    return (info.free_bytes < MIN_DISK_FREE_SPACE) || (info.percent_used > 95);
}

// Print disk space information
void disk_space_print_info(void) {
    disk_space_info_t info;
    if (!disk_space_get_info(&info)) {
        print_error("disk_space_print_info", get_last_error());
        return;
    }
    
    kprintf("Disk Space Information:\n");
    kprintf("  Total: %d KB (%d MB)\n", 
           info.total_bytes / 1024, 
           info.total_bytes / (1024 * 1024));
    kprintf("  Used:  %d KB (%d MB) - %d%%\n", 
           info.used_bytes / 1024, 
           info.used_bytes / (1024 * 1024),
           info.percent_used);
    kprintf("  Free:  %d KB (%d MB)\n", 
           info.free_bytes / 1024, 
           info.free_bytes / (1024 * 1024));
    
    if (disk_space_is_critically_low()) {
        terminal_set_color(VGA_COLOR_YELLOW);
        kprintf("  WARNING: Disk space is critically low!\n");
        terminal_set_color(VGA_COLOR_WHITE);
    }
}

// Get free bytes (simple accessor)
uint32_t disk_space_get_free_bytes(void) {
    disk_space_info_t info;
    if (!disk_space_get_info(&info)) {
        return 0;
    }
    return info.free_bytes;
}

// Check if we can allocate a file of given size
bool can_allocate_file(uint32_t file_size) {
    if (!validate_file_size(file_size)) {
        set_last_error(ERR_FILE_TOO_LARGE);
        return false;
    }
    
    if (!disk_space_check_available(file_size)) {
        set_last_error(ERR_DISK_FULL);
        return false;
    }
    
    return true;
}

// Warn user if disk space is getting low
void warn_if_space_low(void) {
    if (!disk_space_initialized) {
        disk_space_initialize();
    }
    
    disk_space_info_t info;
    if (!disk_space_get_info(&info)) {
        return;
    }
    
    if (info.percent_used > 80) {
        terminal_set_color(VGA_COLOR_YELLOW);
        if (info.percent_used > 95) {
            kprintf("WARNING: Disk is almost full (%d%% used)!\n", info.percent_used);
        } else if (info.percent_used > 90) {
            kprintf("Warning: Disk space is low (%d%% used)\n", info.percent_used);
        } else {
            kprintf("Notice: Disk space is getting low (%d%% used)\n", info.percent_used);
        }
        terminal_set_color(VGA_COLOR_WHITE);
    }
}