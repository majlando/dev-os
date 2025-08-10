// =============================================================================
// dev-os C Kernel: Standard library implementation
// =============================================================================

#include "kernel.h"

// String length
int strlen(const char* str) {
    int length = 0;
    while (str[length] != '\0') {
        length++;
    }
    return length;
}

// String comparison
int strcmp(const char* str1, const char* str2) {
    while (*str1 && *str1 == *str2) {
        str1++;
        str2++;
    }
    return (unsigned char)*str1 - (unsigned char)*str2;
}

// String comparison with length limit
int strncmp(const char* str1, const char* str2, int n) {
    while (n > 0 && *str1 && *str1 == *str2) {
        str1++;
        str2++;
        n--;
    }
    if (n == 0) {
        return 0;
    }
    return (unsigned char)*str1 - (unsigned char)*str2;
}

// String copy
char* strcpy(char* dest, const char* src) {
    char* original_dest = dest;
    while ((*dest++ = *src++) != '\0');
    return original_dest;
}

// String copy with length limit
char* strncpy(char* dest, const char* src, int n) {
    char* original_dest = dest;
    while (n > 0 && (*dest = *src) != '\0') {
        dest++;
        src++;
        n--;
    }
    while (n > 0) {
        *dest++ = '\0';
        n--;
    }
    return original_dest;
}

// String search - find first occurrence of character
char* strchr(const char* str, int c) {
    while (*str) {
        if (*str == (char)c) {
            return (char*)str;
        }
        str++;
    }
    if ((char)c == '\0') {
        return (char*)str;
    }
    return NULL;
}

// String search - find last occurrence of character  
char* strrchr(const char* str, int c) {
    const char* last = NULL;
    while (*str) {
        if (*str == (char)c) {
            last = str;
        }
        str++;
    }
    if ((char)c == '\0') {
        return (char*)str;
    }
    return (char*)last;
}

// String concatenation
char* strcat(char* dest, const char* src) {
    char* original_dest = dest;
    
    // Move to end of dest string
    while (*dest) {
        dest++;
    }
    
    // Copy src to end of dest
    while ((*dest++ = *src++) != '\0');
    
    return original_dest;
}

// Memory set
void* memset(void* ptr, int value, int size) {
    unsigned char* p = (unsigned char*)ptr;
    while (size-- > 0) {
        *p++ = (unsigned char)value;
    }
    return ptr;
}

// Memory copy
void* memcpy(void* dest, const void* src, int size) {
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;
    while (size-- > 0) {
        *d++ = *s++;
    }
    return dest;
}

// Convert integer to string
static char* itoa(int value, char* buffer, int base) {
    char* ptr = buffer;
    char* ptr1 = buffer;
    char tmp_char;
    int tmp_value;
    
    // Handle negative numbers for base 10
    if (value < 0 && base == 10) {
        *ptr++ = '-';
        value = -value;
        ptr1++;
    }
    
    // Convert to string (reversed)
    do {
        tmp_value = value;
        value /= base;
        *ptr++ = "0123456789abcdef"[tmp_value - value * base];
    } while (value);
    
    // Null terminate
    *ptr-- = '\0';
    
    // Reverse string
    while (ptr1 < ptr) {
        tmp_char = *ptr;
        *ptr-- = *ptr1;
        *ptr1++ = tmp_char;
    }
    
    return buffer;
}

// Convert unsigned integer to string
static char* utoa(uint32_t value, char* buffer, int base) {
    char* ptr = buffer;
    char* ptr1 = buffer;
    char tmp_char;
    uint32_t tmp_value;
    
    // Convert to string (reversed)
    do {
        tmp_value = value;
        value /= base;
        *ptr++ = "0123456789abcdef"[tmp_value - value * base];
    } while (value);
    
    // Null terminate
    *ptr-- = '\0';
    
    // Reverse string
    while (ptr1 < ptr) {
        tmp_char = *ptr;
        *ptr-- = *ptr1;
        *ptr1++ = tmp_char;
    }
    
    return buffer;
}

// Simple printf implementation
int kprintf(const char* format, ...) {
    // Simple variable arguments handling
    uint32_t* args = ((uint32_t*)&format) + 1;
    int arg_index = 0;
    int chars_printed = 0;
    
    while (*format) {
        if (*format == '%' && *(format + 1)) {
            format++; // Skip '%'
            
            switch (*format) {
                case 'd': {
                    int value = (int)args[arg_index++];
                    char buffer[32];
                    itoa(value, buffer, 10);
                    terminal_write_string(buffer);
                    chars_printed += strlen(buffer);
                    break;
                }
                case 'u': {
                    uint32_t value = args[arg_index++];
                    char buffer[32];
                    utoa(value, buffer, 10);
                    terminal_write_string(buffer);
                    chars_printed += strlen(buffer);
                    break;
                }
                case 'x': {
                    uint32_t value = args[arg_index++];
                    char buffer[32];
                    utoa(value, buffer, 16);
                    terminal_write_string(buffer);
                    chars_printed += strlen(buffer);
                    break;
                }
                case 'X': {
                    uint32_t value = args[arg_index++];
                    char buffer[32];
                    utoa(value, buffer, 16);
                    // Convert to uppercase
                    for (int i = 0; buffer[i]; i++) {
                        if (buffer[i] >= 'a' && buffer[i] <= 'f') {
                            buffer[i] = buffer[i] - 'a' + 'A';
                        }
                    }
                    terminal_write_string(buffer);
                    chars_printed += strlen(buffer);
                    break;
                }
                case 'c': {
                    char c = (char)args[arg_index++];
                    terminal_put_char(c);
                    chars_printed++;
                    break;
                }
                case 's': {
                    const char* str = (const char*)args[arg_index++];
                    if (str) {
                        terminal_write_string(str);
                        chars_printed += strlen(str);
                    } else {
                        terminal_write_string("(null)");
                        chars_printed += 6;
                    }
                    break;
                }
                case '%': {
                    terminal_put_char('%');
                    chars_printed++;
                    break;
                }
                default: {
                    // Unknown format specifier
                    terminal_put_char('%');
                    terminal_put_char(*format);
                    chars_printed += 2;
                    break;
                }
            }
        } else {
            terminal_put_char(*format);
            chars_printed++;
        }
        format++;
    }
    
    return chars_printed;
}

// sprintf implementation
int sprintf(char* buffer, const char* format, ...) {
    // For now, just a placeholder - full implementation would be complex
    strcpy(buffer, format);
    return strlen(format);
}