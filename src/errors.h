// =============================================================================
// dev-os Error Handling: User-friendly error messages and codes
// =============================================================================

#ifndef ERRORS_H
#define ERRORS_H

#include "kernel.h"

// Error codes for different subsystems
typedef enum {
    // General errors
    ERR_SUCCESS = 0,
    ERR_GENERIC_FAILURE = -1,
    ERR_INVALID_PARAMETER = -2,
    ERR_NULL_POINTER = -3,
    ERR_OUT_OF_MEMORY = -4,
    ERR_NOT_IMPLEMENTED = -5,
    
    // File system errors
    ERR_FILE_NOT_FOUND = -100,
    ERR_FILE_EXISTS = -101,
    ERR_INVALID_FILENAME = -102,
    ERR_FILE_TOO_LARGE = -103,
    ERR_DISK_FULL = -104,
    ERR_PERMISSION_DENIED = -105,
    ERR_TOO_MANY_OPEN_FILES = -106,
    ERR_INVALID_FILE_HANDLE = -107,
    ERR_READ_ONLY_FILESYSTEM = -108,
    ERR_PATH_TOO_LONG = -109,
    ERR_INVALID_PATH = -110,
    
    // Disk/Hardware errors
    ERR_DISK_NOT_READY = -200,
    ERR_DISK_ERROR = -201,
    ERR_DISK_TIMEOUT = -202,
    ERR_CONTROLLER_ERROR = -203,
    ERR_BAD_SECTOR = -204,
    ERR_DISK_NOT_FOUND = -205,
    ERR_UNSUPPORTED_OPERATION = -206,
    
    // Memory errors
    ERR_ALLOCATION_FAILED = -300,
    ERR_INVALID_ADDRESS = -301,
    ERR_BUFFER_TOO_SMALL = -302,
    ERR_BUFFER_OVERFLOW = -303,
    
    // Network errors
    ERR_NETWORK_DOWN = -400,
    ERR_HOST_UNREACHABLE = -401,
    ERR_CONNECTION_REFUSED = -402,
    ERR_TIMEOUT = -403
} error_code_t;

// Error reporting functions
void set_last_error(error_code_t error);
error_code_t get_last_error(void);
const char* get_error_string(error_code_t error);
void print_error(const char* operation, error_code_t error);
void print_system_error(const char* context);

// Convenience macros
#define RETURN_ERROR(code) do { set_last_error(code); return (code); } while(0)
#define CHECK_NULL(ptr, code) do { if (!(ptr)) { RETURN_ERROR(code); } } while(0)
#define CHECK_PARAM(condition, code) do { if (!(condition)) { RETURN_ERROR(code); } } while(0)

#endif // ERRORS_H