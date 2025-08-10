// =============================================================================
// dev-os Error Handling: Implementation
// =============================================================================

#include "kernel.h"
#include "errors.h"

// Global error state
static error_code_t last_error = ERR_SUCCESS;

// Set the last error code
void set_last_error(error_code_t error) {
    last_error = error;
}

// Get the last error code
error_code_t get_last_error(void) {
    return last_error;
}

// Convert error code to human-readable string
const char* get_error_string(error_code_t error) {
    switch (error) {
        // General errors
        case ERR_SUCCESS:
            return "Success";
        case ERR_GENERIC_FAILURE:
            return "Operation failed";
        case ERR_INVALID_PARAMETER:
            return "Invalid parameter";
        case ERR_NULL_POINTER:
            return "Null pointer provided";
        case ERR_OUT_OF_MEMORY:
            return "Out of memory";
        case ERR_NOT_IMPLEMENTED:
            return "Feature not implemented";
            
        // File system errors
        case ERR_FILE_NOT_FOUND:
            return "File or directory not found";
        case ERR_FILE_EXISTS:
            return "File already exists";
        case ERR_INVALID_FILENAME:
            return "Invalid filename or contains illegal characters";
        case ERR_FILE_TOO_LARGE:
            return "File size exceeds maximum limit";
        case ERR_DISK_FULL:
            return "Not enough disk space";
        case ERR_PERMISSION_DENIED:
            return "Permission denied";
        case ERR_TOO_MANY_OPEN_FILES:
            return "Too many open files";
        case ERR_INVALID_FILE_HANDLE:
            return "Invalid file handle";
        case ERR_READ_ONLY_FILESYSTEM:
            return "Filesystem is read-only";
        case ERR_PATH_TOO_LONG:
            return "Path name is too long";
        case ERR_INVALID_PATH:
            return "Invalid path or contains illegal characters";
            
        // Disk/Hardware errors
        case ERR_DISK_NOT_READY:
            return "Disk is not ready";
        case ERR_DISK_ERROR:
            return "Disk I/O error";
        case ERR_DISK_TIMEOUT:
            return "Disk operation timed out";
        case ERR_CONTROLLER_ERROR:
            return "Disk controller error";
        case ERR_BAD_SECTOR:
            return "Bad disk sector";
        case ERR_DISK_NOT_FOUND:
            return "Disk not found";
        case ERR_UNSUPPORTED_OPERATION:
            return "Operation not supported by this device";
            
        // Memory errors
        case ERR_ALLOCATION_FAILED:
            return "Memory allocation failed";
        case ERR_INVALID_ADDRESS:
            return "Invalid memory address";
        case ERR_BUFFER_TOO_SMALL:
            return "Buffer too small for operation";
        case ERR_BUFFER_OVERFLOW:
            return "Buffer overflow detected";
            
        // Network errors
        case ERR_NETWORK_DOWN:
            return "Network is down";
        case ERR_HOST_UNREACHABLE:
            return "Host is unreachable";
        case ERR_CONNECTION_REFUSED:
            return "Connection refused";
        case ERR_TIMEOUT:
            return "Operation timed out";
            
        default:
            return "Unknown error";
    }
}

// Print error message with context
void print_error(const char* operation, error_code_t error) {
    if (operation) {
        terminal_set_color(VGA_COLOR_LIGHT_RED);
        kprintf("Error in %s: ", operation);
        terminal_set_color(VGA_COLOR_WHITE);
        kprintf("%s\n", get_error_string(error));
    } else {
        terminal_set_color(VGA_COLOR_LIGHT_RED);
        kprintf("Error: ");
        terminal_set_color(VGA_COLOR_WHITE);
        kprintf("%s\n", get_error_string(error));
    }
}

// Print system error with current context
void print_system_error(const char* context) {
    print_error(context, last_error);
}