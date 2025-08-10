// =============================================================================
// dev-os Real FAT32 Implementation: Header file
// =============================================================================

#ifndef FAT32_H
#define FAT32_H

#include "kernel.h"
#include "filesystem.h"

// Real FAT32 functions
bool fat32_initialize(void);
int fat32_list_directory(const char* path, directory_entry_t* entries, int max_entries);
file_handle_t fat32_open(const char* filename);
int fat32_read(file_handle_t handle, void* buffer, int size);
int fat32_write(file_handle_t handle, const void* buffer, int size);
void fat32_close(file_handle_t handle);
bool fat32_exists(const char* filename);
bool fat32_get_info(fat32_info_t* info);

#endif // FAT32_H