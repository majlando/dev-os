// =============================================================================
// dev-os Basic Logging System: Implementation
// =============================================================================

#include "kernel.h"
#include "logger.h"

// Global logging configuration
static log_config_t log_config = {
    .min_level = LOG_INFO,      // Default to INFO level
    .enabled = true,            // Logging enabled by default
    .show_timestamps = false,   // No timestamps (no RTC yet)
    .show_categories = true,    // Show categories
    .color_output = true        // Use colors
};

static bool logger_initialized = false;

// Initialize logging system
bool logger_initialize(void) {
    if (logger_initialized) {
        return true;
    }
    
    // Log the first message
    logger_initialized = true;
    LOG_INFO_MSG(LOG_CAT_KERNEL, "Logging system initialized");
    
    return true;
}

// Set minimum logging level
void logger_set_level(log_level_t level) {
    log_config.min_level = level;
    LOG_INFO_MSG(LOG_CAT_KERNEL, "Log level set to %s", log_level_string(level));
}

// Enable or disable logging
void logger_enable(bool enabled) {
    log_config.enabled = enabled;
    if (enabled) {
        LOG_INFO_MSG(LOG_CAT_KERNEL, "Logging enabled");
    }
}

// Configure logging system
void logger_configure(const log_config_t* config) {
    if (!config) {
        LOG_ERROR_MSG(LOG_CAT_KERNEL, "NULL configuration provided to logger_configure");
        return;
    }
    
    log_config = *config;
    LOG_INFO_MSG(LOG_CAT_KERNEL, "Logger configuration updated");
}

// Get string representation of log level
const char* log_level_string(log_level_t level) {
    switch (level) {
        case LOG_DEBUG:    return "DEBUG";
        case LOG_INFO:     return "INFO ";
        case LOG_WARN:     return "WARN ";
        case LOG_ERROR:    return "ERROR";
        case LOG_CRITICAL: return "CRIT ";
        default:           return "UNKN ";
    }
}

// Get string representation of log category
const char* log_category_string(log_category_t category) {
    switch (category) {
        case LOG_CAT_KERNEL:     return "KERN";
        case LOG_CAT_FILESYSTEM: return "FS  ";
        case LOG_CAT_MEMORY:     return "MEM ";
        case LOG_CAT_DISK:       return "DISK";
        case LOG_CAT_NETWORK:    return "NET ";
        case LOG_CAT_SHELL:      return "SHEL";
        case LOG_CAT_GUI:        return "GUI ";
        case LOG_CAT_GENERAL:    return "GEN ";
        default:                 return "UNK ";
    }
}

// Get color for log level
vga_color_t log_level_color(log_level_t level) {
    switch (level) {
        case LOG_DEBUG:    return VGA_COLOR_DARK_GREY;
        case LOG_INFO:     return VGA_COLOR_WHITE;
        case LOG_WARN:     return VGA_COLOR_YELLOW;
        case LOG_ERROR:    return VGA_COLOR_LIGHT_RED;
        case LOG_CRITICAL: return VGA_COLOR_LIGHT_MAGENTA;
        default:           return VGA_COLOR_WHITE;
    }
}

// Main logging function
void log_message(log_level_t level, log_category_t category, const char* format, ...) {
    // Check if logging is enabled and level is sufficient
    if (!log_config.enabled || level < log_config.min_level) {
        return;
    }
    
    // Save current color
    vga_color_t saved_color = VGA_COLOR_WHITE; // Assume white as default
    
    // Set color for this log level
    if (log_config.color_output) {
        terminal_set_color(log_level_color(level));
    }
    
    // Print log prefix
    kprintf("[%s]", log_level_string(level));
    
    if (log_config.show_categories) {
        kprintf("[%s]", log_category_string(category));
    }
    
    kprintf(" ");
    
    // Print the actual message
    // Simple variable arguments handling (similar to kprintf)
    uint32_t* args = ((uint32_t*)&format) + 1;
    int arg_index = 0;
    
    while (*format) {
        if (*format == '%' && *(format + 1)) {
            format++; // Skip '%'
            
            switch (*format) {
                case 'd': {
                    int value = (int)args[arg_index++];
                    char buffer[32];
                    // Use the itoa function from stdlib.c (we need to make it available)
                    sprintf(buffer, "%d", value);
                    kprintf("%s", buffer);
                    break;
                }
                case 's': {
                    const char* str = (const char*)args[arg_index++];
                    if (str) {
                        kprintf("%s", str);
                    } else {
                        kprintf("(null)");
                    }
                    break;
                }
                case 'x': {
                    uint32_t value = args[arg_index++];
                    char buffer[32];
                    sprintf(buffer, "%x", value);
                    kprintf("%s", buffer);
                    break;
                }
                case 'c': {
                    char c = (char)args[arg_index++];
                    terminal_put_char(c);
                    break;
                }
                case '%': {
                    terminal_put_char('%');
                    break;
                }
                default: {
                    terminal_put_char('%');
                    terminal_put_char(*format);
                    break;
                }
            }
        } else {
            terminal_put_char(*format);
        }
        format++;
    }
    
    kprintf("\n");
    
    // Restore original color
    if (log_config.color_output) {
        terminal_set_color(saved_color);
    }
}