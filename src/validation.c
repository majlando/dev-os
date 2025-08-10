// =============================================================================
// dev-os Input Validation: Security and safety implementation
// =============================================================================

#include "kernel.h"
#include "validation.h"

// Validate filename for safety and filesystem compatibility
bool validate_filename(const char* filename) {
    if (!filename) {
        return false;
    }
    
    int len = strlen(filename);
    
    // Check length
    if (len == 0 || len > MAX_FILENAME_LEN) {
        return false;
    }
    
    // Check for illegal characters
    const char* illegal_chars = "<>:\"|?*";
    for (int i = 0; i < len; i++) {
        char c = filename[i];
        
        // Control characters (0-31)
        if (c < 32) {
            return false;
        }
        
        // Illegal characters
        if (strchr(illegal_chars, c)) {
            return false;
        }
        
        // Path separators in filename
        if (c == '/' || c == '\\') {
            return false;
        }
    }
    
    // Check for reserved names
    const char* reserved_names[] = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
    };
    
    for (int i = 0; i < sizeof(reserved_names) / sizeof(reserved_names[0]); i++) {
        if (strcmp(filename, reserved_names[i]) == 0) {
            return false;
        }
    }
    
    // Don't allow files starting with dot (hidden files need special handling)
    if (filename[0] == '.') {
        return false;
    }
    
    return true;
}

// Validate full file path
bool validate_file_path(const char* path) {
    if (!path) {
        return false;
    }
    
    int len = strlen(path);
    
    // Check length
    if (len == 0 || len > MAX_PATH_LEN) {
        return false;
    }
    
    // Check for path traversal attempts
    if (!check_path_traversal(path)) {
        return false;
    }
    
    // Count directory depth
    int depth = 0;
    for (int i = 0; i < len; i++) {
        if (path[i] == '/') {
            depth++;
            if (depth > MAX_DIRECTORY_DEPTH) {
                return false;
            }
        }
    }
    
    return true;
}

// Validate file size limits
bool validate_file_size(uint32_t size) {
    return size <= MAX_FILE_SIZE;
}

// Validate read/write operation size
bool validate_read_write_size(int size) {
    if (size < 0) {
        return false;
    }
    
    return (uint32_t)size <= MAX_READ_SIZE && (uint32_t)size <= MAX_WRITE_SIZE;
}

// Sanitize filename by removing/replacing dangerous characters
bool sanitize_filename(const char* input, char* output, int max_len) {
    if (!input || !output || max_len <= 0) {
        return false;
    }
    
    int input_len = strlen(input);
    int output_pos = 0;
    
    for (int i = 0; i < input_len && output_pos < max_len - 1; i++) {
        char c = input[i];
        
        // Skip control characters
        if (c < 32) {
            continue;
        }
        
        // Replace illegal characters with underscore
        if (strchr("<>:\"|?*/\\", c)) {
            c = '_';
        }
        
        output[output_pos++] = c;
    }
    
    output[output_pos] = '\0';
    
    // Ensure we have a valid filename
    return validate_filename(output);
}

// Check for path traversal attacks
bool check_path_traversal(const char* path) {
    if (!path) {
        return false;
    }
    
    // Look for dangerous patterns
    if (strstr(path, "..")) {
        return false;  // No .. allowed for now (simplification)
    }
    
    if (strstr(path, "//")) {
        return false;  // No double slashes
    }
    
    // Must start with / or be relative
    if (path[0] != '/' && path[0] != '.') {
        // Relative path, check first component
        if (strlen(path) > 0) {
            return true;  // Allow simple relative paths
        }
    }
    
    return true;
}

// Comprehensive safety check for file operations
bool validate_file_operation_safety(const char* path, uint32_t size) {
    // Validate path
    if (!validate_file_path(path)) {
        return false;
    }
    
    // Validate size
    if (!validate_file_size(size)) {
        return false;
    }
    
    // Extract filename from path
    const char* filename = strrchr(path, '/');
    if (filename) {
        filename++; // Skip the '/'
    } else {
        filename = path; // No path separator, entire string is filename
    }
    
    // Validate filename
    if (!validate_filename(filename)) {
        return false;
    }
    
    return true;
}