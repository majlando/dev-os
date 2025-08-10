// =============================================================================
// dev-os File System: Header file
// =============================================================================

#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include "kernel.h"

// Constants
#define MAX_OPEN_FILES 16
#define MAX_FILENAME_LENGTH 256
#define MAX_DIRECTORY_ENTRIES 64

// File handle type
typedef int file_handle_t;

// FAT32 file system information
typedef struct {
    uint32_t bytes_per_sector;
    uint32_t sectors_per_cluster;
    uint32_t bytes_per_cluster;
    uint32_t reserved_sectors;
    uint32_t fat_count;
    uint32_t sectors_per_fat;
    uint32_t root_cluster;
    uint32_t total_sectors;
    uint32_t fat_start;
    uint32_t data_start;
} fat32_info_t;

// Directory entry structure
typedef struct {
    char name[MAX_FILENAME_LENGTH];
    uint32_t size;
    uint32_t cluster;
    bool is_directory;
} directory_entry_t;

// File information structure
typedef struct {
    char name[MAX_FILENAME_LENGTH];
    uint32_t size;
    uint32_t cluster;
    bool is_directory;
} file_info_t;

// Open file structure
typedef struct {
    bool in_use;
    char name[MAX_FILENAME_LENGTH];
    uint32_t size;
    uint32_t position;
    uint32_t cluster;
} file_t;

// File system functions
bool filesystem_initialize(void);
bool read_boot_sector(void);
bool parse_fat32_info(void);

// Directory operations
int filesystem_list_directory(const char* path, directory_entry_t* entries, int max_entries);
bool filesystem_mkdir(const char* dirname);
bool filesystem_rmdir(const char* dirname);

// File operations
file_handle_t filesystem_open(const char* filename);
int filesystem_read(file_handle_t handle, void* buffer, int size);
void filesystem_close(file_handle_t handle);
bool filesystem_stat(const char* filename, file_info_t* info);
bool filesystem_exists(const char* filename);
int filesystem_get_size(const char* filename);
bool filesystem_delete(const char* filename);
bool filesystem_copy(const char* src, const char* dst);
bool filesystem_move(const char* src, const char* dst);

// Utility functions
uint32_t cluster_to_sector(uint32_t cluster);
int read_directory(uint32_t cluster, directory_entry_t* entries, int max_entries);

#endif // FILESYSTEM_H