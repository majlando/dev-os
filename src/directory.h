// =============================================================================
// dev-os Directory Navigation: Header file
// =============================================================================

#ifndef DIRECTORY_H
#define DIRECTORY_H

#include "kernel.h"
#include "filesystem.h"

// Constants
#define MAX_PATH_LENGTH 512
#define MAX_PATH_COMPONENTS 32

// Directory functions
bool directory_initialize(void);
const char* directory_get_cwd(void);
bool directory_change(const char* path);
void directory_resolve_path(const char* relative_path, char* absolute_path);
uint32_t directory_get_current_cluster(void);
int directory_list_current(directory_entry_t* entries, int max_entries);

// Internal functions
static bool directory_go_parent(void);
static bool directory_change_absolute(const char* path);
static bool directory_change_relative(const char* path);
static void directory_normalize_path(char* path);

#endif // DIRECTORY_H