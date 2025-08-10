// =============================================================================
// dev-os Input Validation: Security and safety checks
// =============================================================================

#ifndef VALIDATION_H
#define VALIDATION_H

#include "kernel.h"

// File system limits
#define MAX_FILE_SIZE           (100 * 1024 * 1024)  // 100MB max file size
#define MAX_FILENAME_LEN        255                   // Maximum filename length
#define MAX_PATH_LEN            512                   // Maximum path length
#define MAX_READ_SIZE           (1024 * 1024)        // 1MB max read at once
#define MAX_WRITE_SIZE          (1024 * 1024)        // 1MB max write at once
#define MIN_DISK_FREE_SPACE     (10 * 1024 * 1024)   // 10MB minimum free space

// Safety limits
#define MAX_OPEN_FILES_PER_PROCESS  32
#define MAX_DIRECTORY_DEPTH         64
#define MAX_SYMLINK_DEPTH          8

// Validation functions
bool validate_filename(const char* filename);
bool validate_file_path(const char* path);
bool validate_file_size(uint32_t size);
bool validate_read_write_size(int size);
bool sanitize_filename(const char* input, char* output, int max_len);
bool check_path_traversal(const char* path);
bool validate_file_operation_safety(const char* path, uint32_t size);

#endif // VALIDATION_H