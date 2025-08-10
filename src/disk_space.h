// =============================================================================
// dev-os Disk Space Management: Monitor and prevent disk full conditions
// =============================================================================

#ifndef DISK_SPACE_H
#define DISK_SPACE_H

#include "kernel.h"

// Disk space information
typedef struct {
    uint32_t total_bytes;
    uint32_t free_bytes;
    uint32_t used_bytes;
    uint32_t free_clusters;
    uint32_t total_clusters;
    uint8_t percent_used;
} disk_space_info_t;

// Disk space functions
bool disk_space_initialize(void);
bool disk_space_get_info(disk_space_info_t* info);
bool disk_space_check_available(uint32_t required_bytes);
bool disk_space_is_critically_low(void);
void disk_space_print_info(void);
uint32_t disk_space_get_free_bytes(void);

// Convenience functions
bool can_allocate_file(uint32_t file_size);
void warn_if_space_low(void);

#endif // DISK_SPACE_H