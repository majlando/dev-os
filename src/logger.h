// =============================================================================
// dev-os Basic Logging System: Debug and diagnostic output
// =============================================================================

#ifndef LOGGER_H
#define LOGGER_H

#include "kernel.h"

// Log levels
typedef enum {
    LOG_DEBUG = 0,    // Detailed debugging information
    LOG_INFO = 1,     // General information  
    LOG_WARN = 2,     // Warning conditions
    LOG_ERROR = 3,    // Error conditions
    LOG_CRITICAL = 4  // Critical problems
} log_level_t;

// Log categories for filtering
typedef enum {
    LOG_CAT_KERNEL = 0,
    LOG_CAT_FILESYSTEM = 1,
    LOG_CAT_MEMORY = 2,
    LOG_CAT_DISK = 3,
    LOG_CAT_NETWORK = 4,
    LOG_CAT_SHELL = 5,
    LOG_CAT_GUI = 6,
    LOG_CAT_GENERAL = 7
} log_category_t;

// Logging configuration
typedef struct {
    log_level_t min_level;      // Minimum level to log
    bool enabled;               // Logging on/off
    bool show_timestamps;       // Show timestamps (if available)
    bool show_categories;       // Show log categories
    bool color_output;          // Use colors for different levels
} log_config_t;

// Logging functions
bool logger_initialize(void);
void logger_set_level(log_level_t level);
void logger_enable(bool enabled);
void logger_configure(const log_config_t* config);

// Main logging function
void log_message(log_level_t level, log_category_t category, const char* format, ...);

// Convenience macros for different log levels
#define LOG_DEBUG_MSG(cat, fmt, ...)    log_message(LOG_DEBUG, cat, fmt, ##__VA_ARGS__)
#define LOG_INFO_MSG(cat, fmt, ...)     log_message(LOG_INFO, cat, fmt, ##__VA_ARGS__)
#define LOG_WARN_MSG(cat, fmt, ...)     log_message(LOG_WARN, cat, fmt, ##__VA_ARGS__)
#define LOG_ERROR_MSG(cat, fmt, ...)    log_message(LOG_ERROR, cat, fmt, ##__VA_ARGS__)
#define LOG_CRITICAL_MSG(cat, fmt, ...) log_message(LOG_CRITICAL, cat, fmt, ##__VA_ARGS__)

// Category-specific convenience macros
#define LOG_KERNEL(level, fmt, ...)     log_message(level, LOG_CAT_KERNEL, fmt, ##__VA_ARGS__)
#define LOG_FS(level, fmt, ...)         log_message(level, LOG_CAT_FILESYSTEM, fmt, ##__VA_ARGS__)
#define LOG_MEM(level, fmt, ...)        log_message(level, LOG_CAT_MEMORY, fmt, ##__VA_ARGS__)
#define LOG_DISK(level, fmt, ...)       log_message(level, LOG_CAT_DISK, fmt, ##__VA_ARGS__)

// Utility functions
const char* log_level_string(log_level_t level);
const char* log_category_string(log_category_t category);
vga_color_t log_level_color(log_level_t level);

#endif // LOGGER_H