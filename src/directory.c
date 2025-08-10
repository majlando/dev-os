// =============================================================================
// dev-os Directory Navigation: Working directory and path management
// =============================================================================
// Implements proper directory navigation with cd, pwd commands and
// relative/absolute path resolution for the filesystem.
// =============================================================================

#include "kernel.h"
#include "directory.h"
#include "fat32.h"

// Current working directory state
static char current_working_directory[MAX_PATH_LENGTH] = "/";
static uint32_t current_directory_cluster = 0;  // Will be set to root cluster
static bool directory_initialized = false;

// Initialize directory system
bool directory_initialize(void) {
    if (directory_initialized) {
        return true;
    }
    
    // Set initial working directory to root
    strcpy(current_working_directory, "/");
    
    // Get root cluster from FAT32
    fat32_info_t fat_info;
    if (fat32_get_info(&fat_info)) {
        current_directory_cluster = fat_info.root_cluster;
    } else {
        current_directory_cluster = 2;  // Default root cluster
    }
    
    directory_initialized = true;
    return true;
}

// Get current working directory
const char* directory_get_cwd(void) {
    if (!directory_initialized) {
        directory_initialize();
    }
    return current_working_directory;
}

// Change working directory
bool directory_change(const char* path) {
    if (!directory_initialized) {
        directory_initialize();
    }
    
    if (!path || strlen(path) == 0) {
        // No path provided - go to home directory
        strcpy(current_working_directory, "/");
        fat32_info_t fat_info;
        if (fat32_get_info(&fat_info)) {
            current_directory_cluster = fat_info.root_cluster;
        }
        return true;
    }
    
    // Handle special paths
    if (strcmp(path, ".") == 0) {
        // Stay in current directory
        return true;
    }
    
    if (strcmp(path, "..") == 0) {
        // Go to parent directory
        return directory_go_parent();
    }
    
    if (strcmp(path, "/") == 0) {
        // Go to root directory
        strcpy(current_working_directory, "/");
        fat32_info_t fat_info;
        if (fat32_get_info(&fat_info)) {
            current_directory_cluster = fat_info.root_cluster;
        }
        return true;
    }
    
    // For absolute paths starting with '/'
    if (path[0] == '/') {
        return directory_change_absolute(path);
    }
    
    // For relative paths
    return directory_change_relative(path);
}

// Go to parent directory
static bool directory_go_parent(void) {
    if (strcmp(current_working_directory, "/") == 0) {
        // Already at root
        return true;
    }
    
    // Find last '/' in current path
    char* last_slash = strrchr(current_working_directory, '/');
    if (last_slash && last_slash != current_working_directory) {
        // Remove the last directory component
        *last_slash = '\0';
    } else {
        // Go to root
        strcpy(current_working_directory, "/");
    }
    
    // For simplicity, always go to root cluster for now
    // In a full implementation, we would track parent clusters
    fat32_info_t fat_info;
    if (fat32_get_info(&fat_info)) {
        current_directory_cluster = fat_info.root_cluster;
    }
    
    return true;
}

// Change to absolute path
static bool directory_change_absolute(const char* path) {
    // For now, only support root directory
    if (strcmp(path, "/") == 0) {
        strcpy(current_working_directory, "/");
        fat32_info_t fat_info;
        if (fat32_get_info(&fat_info)) {
            current_directory_cluster = fat_info.root_cluster;
        }
        return true;
    }
    
    // Other absolute paths not implemented yet
    return false;
}

// Change to relative path
static bool directory_change_relative(const char* path) {
    // For now, just check if directory exists in current directory
    directory_entry_t entries[MAX_DIRECTORY_ENTRIES];
    int count = fat32_list_directory(current_working_directory, entries, MAX_DIRECTORY_ENTRIES);
    
    for (int i = 0; i < count; i++) {
        if (entries[i].is_directory && strcmp(entries[i].name, path) == 0) {
            // Directory found - change to it
            if (strcmp(current_working_directory, "/") != 0) {
                strcat(current_working_directory, "/");
            }
            strcat(current_working_directory, path);
            current_directory_cluster = entries[i].cluster;
            return true;
        }
    }
    
    return false;  // Directory not found
}

// Resolve relative path to absolute path
void directory_resolve_path(const char* relative_path, char* absolute_path) {
    if (!directory_initialized) {
        directory_initialize();
    }
    
    if (relative_path[0] == '/') {
        // Already absolute
        strcpy(absolute_path, relative_path);
        return;
    }
    
    // Build absolute path from current directory + relative path
    strcpy(absolute_path, current_working_directory);
    
    if (strcmp(current_working_directory, "/") != 0) {
        strcat(absolute_path, "/");
    }
    
    strcat(absolute_path, relative_path);
    
    // Normalize path (remove . and .. components)
    directory_normalize_path(absolute_path);
}

// Normalize path by removing . and .. components
static void directory_normalize_path(char* path) {
    char normalized[MAX_PATH_LENGTH];
    char* components[MAX_PATH_COMPONENTS];
    int component_count = 0;
    
    // Split path into components
    char temp_path[MAX_PATH_LENGTH];
    strcpy(temp_path, path);
    
    char* token = temp_path;
    if (token[0] == '/') {
        token++;  // Skip leading slash
    }
    
    // Parse components
    while (*token && component_count < MAX_PATH_COMPONENTS) {
        char* next_slash = strchr(token, '/');
        if (next_slash) {
            *next_slash = '\0';
        }
        
        if (strlen(token) > 0) {
            if (strcmp(token, ".") == 0) {
                // Skip current directory reference
            } else if (strcmp(token, "..") == 0) {
                // Go to parent - remove last component
                if (component_count > 0) {
                    component_count--;
                }
            } else {
                // Normal directory component
                components[component_count++] = token;
            }
        }
        
        if (!next_slash) break;
        token = next_slash + 1;
    }
    
    // Rebuild normalized path
    strcpy(normalized, "/");
    for (int i = 0; i < component_count; i++) {
        if (i > 0 || strcmp(normalized, "/") != 0) {
            strcat(normalized, "/");
        }
        strcat(normalized, components[i]);
    }
    
    strcpy(path, normalized);
}

// Get current directory cluster
uint32_t directory_get_current_cluster(void) {
    if (!directory_initialized) {
        directory_initialize();
    }
    return current_directory_cluster;
}

// List current directory
int directory_list_current(directory_entry_t* entries, int max_entries) {
    if (!directory_initialized) {
        directory_initialize();
    }
    
    return fat32_list_directory(current_working_directory, entries, max_entries);
}