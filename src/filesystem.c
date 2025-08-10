// =============================================================================
// dev-os File System: Basic FAT32 support for file operations
// =============================================================================
// Simple file system that provides immediate utility:
// - Read files from FAT32 partitions
// - Directory listing
// - File metadata (size, date)
// - Foundation for file utilities (ls, cat, cp, etc.)
// =============================================================================

#include "kernel.h"
#include "filesystem.h"
#include "fat32.h"
#include "ata.h"

// Global file system state
static fat32_info_t fat32;
static bool filesystem_initialized = false;
static file_t open_files[MAX_OPEN_FILES];

// Initialize file system
bool filesystem_initialize(void) {
    kprintf("Initializing file system...\n");
    
    // Initialize real FAT32 filesystem
    if (!fat32_initialize()) {
        kprintf("Real FAT32 initialization failed, falling back to simulation\n");
        
        // Fallback to simulated filesystem for compatibility
        if (!read_boot_sector()) {
            kprintf("Failed to read boot sector\n");
            return false;
        }
        
        if (!parse_fat32_info()) {
            kprintf("Not a valid FAT32 partition\n");
            return false;
        }
    } else {
        kprintf("Real FAT32 filesystem initialized successfully\n");
        
        // Get real FAT32 info
        fat32_get_info(&fat32);
    }
    
    // Initialize open files table
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        open_files[i].in_use = false;
    }
    
    filesystem_initialized = true;
    kprintf("File system initialization complete\n");
    
    return true;
}

// Read boot sector from disk
bool read_boot_sector(void) {
    // For now, simulate reading boot sector
    // In real implementation, this would use ATA/SATA driver
    
    // Simulate a valid FAT32 boot sector
    fat32.bytes_per_sector = 512;
    fat32.sectors_per_cluster = 8;
    fat32.reserved_sectors = 32;
    fat32.fat_count = 2;
    fat32.sectors_per_fat = 1000;
    fat32.root_cluster = 2;
    fat32.total_sectors = 2000000;  // ~1GB
    
    return true;
}

// Parse FAT32 boot sector information
bool parse_fat32_info(void) {
    // Calculate important addresses
    fat32.fat_start = fat32.reserved_sectors;
    fat32.data_start = fat32.fat_start + (fat32.fat_count * fat32.sectors_per_fat);
    fat32.bytes_per_cluster = fat32.bytes_per_sector * fat32.sectors_per_cluster;
    
    return true;
}

// Get cluster address from cluster number
uint32_t cluster_to_sector(uint32_t cluster) {
    return fat32.data_start + ((cluster - 2) * fat32.sectors_per_cluster);
}

// Read directory entries from a cluster
int read_directory(uint32_t cluster, directory_entry_t* entries, int max_entries) {
    // Simulate reading directory entries
    // In real implementation, this would read from disk
    
    int count = 0;
    
    if (cluster == fat32.root_cluster) {
        // Simulate root directory contents
        if (count < max_entries) {
            strcpy(entries[count].name, "README.TXT");
            entries[count].size = 1024;
            entries[count].is_directory = false;
            entries[count].cluster = 10;
            count++;
        }
        
        if (count < max_entries) {
            strcpy(entries[count].name, "SYSTEM");
            entries[count].size = 0;
            entries[count].is_directory = true;
            entries[count].cluster = 20;
            count++;
        }
        
        if (count < max_entries) {
            strcpy(entries[count].name, "PROGRAMS");
            entries[count].size = 0;
            entries[count].is_directory = true;
            entries[count].cluster = 30;
            count++;
        }
        
        if (count < max_entries) {
            strcpy(entries[count].name, "HELLO.C");
            entries[count].size = 512;
            entries[count].is_directory = false;
            entries[count].cluster = 40;
            count++;
        }
    } else {
        // Simulate other directories
        if (count < max_entries) {
            strcpy(entries[count].name, ".");
            entries[count].size = 0;
            entries[count].is_directory = true;
            entries[count].cluster = cluster;
            count++;
        }
        
        if (count < max_entries) {
            strcpy(entries[count].name, "..");
            entries[count].size = 0;
            entries[count].is_directory = true;
            entries[count].cluster = fat32.root_cluster;
            count++;
        }
    }
    
    return count;
}

// List directory contents (for ls command)
int filesystem_list_directory(const char* path, directory_entry_t* entries, int max_entries) {
    if (!filesystem_initialized) {
        return -1;
    }
    
    // Try real FAT32 first
    int count = fat32_list_directory(path, entries, max_entries);
    if (count >= 0) {
        return count;
    }
    
    // Fallback to simulated directory
    return read_directory(fat32.root_cluster, entries, max_entries);
}

// Open file for reading
file_handle_t filesystem_open(const char* filename) {
    if (!filesystem_initialized) {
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
    
    // Try real FAT32 first
    file_handle_t fat_handle = fat32_open(filename);
    if (fat_handle >= 0) {
        return fat_handle;
    }
    
    // Fallback to simulated files for compatibility
    if (strcmp(filename, "README.TXT") == 0) {
        open_files[handle].in_use = true;
        open_files[handle].size = 1024;
        open_files[handle].position = 0;
        open_files[handle].cluster = 10;
        strcpy(open_files[handle].name, filename);
        return handle;
    } else if (strcmp(filename, "HELLO.C") == 0) {
        open_files[handle].in_use = true;
        open_files[handle].size = 512;
        open_files[handle].position = 0;
        open_files[handle].cluster = 40;
        strcpy(open_files[handle].name, filename);
        return handle;
    }
    
    return -1;  // File not found
}

// Read data from open file
int filesystem_read(file_handle_t handle, void* buffer, int size) {
    if (!filesystem_initialized || handle < 0 || handle >= MAX_OPEN_FILES) {
        return -1;
    }
    
    // Try real FAT32 first
    int bytes_read = fat32_read(handle, buffer, size);
    if (bytes_read >= 0) {
        return bytes_read;
    }
    
    // Fallback to simulated file reading
    if (!open_files[handle].in_use) {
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
    
    // Simulate reading file content
    char* dest = (char*)buffer;
    
    if (strcmp(file->name, "README.TXT") == 0) {
        const char* content = 
            "Welcome to dev-os!\n"
            "=================\n\n"
            "This is a simple educational operating system.\n"
            "Features:\n"
            "- FAT32 file system support\n"
            "- Enhanced shell with pipes\n"
            "- Basic file utilities\n"
            "- Text editor\n"
            "- Network utilities\n\n"
            "Type 'help' in the shell for available commands.\n"
            "Enjoy exploring!\n";
        
        int content_len = strlen(content);
        int copy_len = (size < content_len - file->position) ? size : (content_len - file->position);
        
        memcpy(dest, content + file->position, copy_len);
        file->position += copy_len;
        return copy_len;
        
    } else if (strcmp(file->name, "HELLO.C") == 0) {
        const char* content =
            "#include <stdio.h>\n\n"
            "int main() {\n"
            "    printf(\"Hello from dev-os!\\n\");\n"
            "    printf(\"This C program runs in our OS.\\n\");\n"
            "    return 0;\n"
            "}\n";
        
        int content_len = strlen(content);
        int copy_len = (size < content_len - file->position) ? size : (content_len - file->position);
        
        memcpy(dest, content + file->position, copy_len);
        file->position += copy_len;
        return copy_len;
    }
    
    return 0;
}

// Get file information
bool filesystem_stat(const char* filename, file_info_t* info) {
    if (!filesystem_initialized) {
        return false;
    }
    
    // Simulate file information
    if (strcmp(filename, "README.TXT") == 0) {
        strcpy(info->name, "README.TXT");
        info->size = 1024;
        info->is_directory = false;
        info->cluster = 10;
        return true;
    } else if (strcmp(filename, "HELLO.C") == 0) {
        strcpy(info->name, "HELLO.C");
        info->size = 512;
        info->is_directory = false;
        info->cluster = 40;
        return true;
    } else if (strcmp(filename, "SYSTEM") == 0) {
        strcpy(info->name, "SYSTEM");
        info->size = 0;
        info->is_directory = true;
        info->cluster = 20;
        return true;
    }
    
    return false;  // File not found
}

// Close file
void filesystem_close(file_handle_t handle) {
    if (handle >= 0 && handle < MAX_OPEN_FILES) {
        // Try real FAT32 first
        fat32_close(handle);
        
        // Also clear simulated file handle
        open_files[handle].in_use = false;
    }
}

// Check if file exists
bool filesystem_exists(const char* filename) {
    // Try real FAT32 first
    if (fat32_exists(filename)) {
        return true;
    }
    
    // Fallback to simulated file check
    file_info_t info;
    return filesystem_stat(filename, &info);
}

// Get file size
int filesystem_get_size(const char* filename) {
    file_info_t info;
    if (filesystem_stat(filename, &info)) {
        return info.size;
    }
    return -1;
}

// Create directory (placeholder for future implementation)
bool filesystem_mkdir(const char* dirname) {
    kprintf("mkdir: Creating directories not yet implemented\n");
    return false;
}

// Remove directory (placeholder for future implementation)
bool filesystem_rmdir(const char* dirname) {
    kprintf("rmdir: Removing directories not yet implemented\n");
    return false;
}

// Delete file (placeholder for future implementation)
bool filesystem_delete(const char* filename) {
    kprintf("rm: Deleting files not yet implemented\n");
    return false;
}

// Copy file (placeholder for future implementation)
bool filesystem_copy(const char* src, const char* dst) {
    kprintf("cp: Copying files not yet implemented\n");
    return false;
}

// Move/rename file (placeholder for future implementation)
bool filesystem_move(const char* src, const char* dst) {
    kprintf("mv: Moving files not yet implemented\n");
    return false;
}