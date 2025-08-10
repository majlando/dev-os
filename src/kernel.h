// =============================================================================
// dev-os C Kernel: Header file with function declarations and constants
// =============================================================================

#ifndef KERNEL_H
#define KERNEL_H

// Standard integer types
typedef unsigned char  uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int   uint32_t;
typedef signed char    int8_t;
typedef signed short   int16_t;
typedef signed int     int32_t;

// Boolean type
typedef enum { false = 0, true = 1 } bool;

// VGA color constants
typedef enum {
    VGA_COLOR_BLACK = 0,
    VGA_COLOR_BLUE = 1,
    VGA_COLOR_GREEN = 2,
    VGA_COLOR_CYAN = 3,
    VGA_COLOR_RED = 4,
    VGA_COLOR_MAGENTA = 5,
    VGA_COLOR_BROWN = 6,
    VGA_COLOR_LIGHT_GREY = 7,
    VGA_COLOR_DARK_GREY = 8,
    VGA_COLOR_LIGHT_BLUE = 9,
    VGA_COLOR_LIGHT_GREEN = 10,
    VGA_COLOR_LIGHT_CYAN = 11,
    VGA_COLOR_LIGHT_RED = 12,
    VGA_COLOR_LIGHT_MAGENTA = 13,
    VGA_COLOR_YELLOW = 14,
    VGA_COLOR_WHITE = 15,
} vga_color_t;

// Memory information structure
typedef struct {
    uint32_t total_memory;
    uint32_t used_memory;
    uint32_t free_memory;
    uint32_t heap_start;
    uint32_t heap_end;
    uint32_t allocation_count;
} memory_info_t;

// Kernel core functions
void kernel_main(void);
void read_line(char* buffer, int max_length);
void process_command(const char* command);

// Command implementations
void cmd_help(void);
void cmd_clear(void);
void cmd_malloc_test(void);
void cmd_calc(const char* expression);
void cmd_cpuid(void);
void cmd_meminfo(void);
void cmd_reboot(void);

// Utility functions
int evaluate_expression(const char* expr);

// Terminal/VGA functions (defined in terminal.c)
void terminal_initialize(void);
void terminal_clear(void);
void terminal_set_color(vga_color_t color);
void terminal_put_char(char c);
void terminal_put_char_at(char c, int x, int y);
void terminal_set_cursor(int x, int y);
void terminal_write_string(const char* data);

// Keyboard functions (defined in keyboard.c)
char keyboard_getchar(void);
void keyboard_initialize(void);

// Memory management functions (defined in memory.c)
void memory_initialize(void);
void* kmalloc(uint32_t size);
void kfree(void* ptr);
void memory_get_info(memory_info_t* info);

// Standard library functions (defined in stdlib.c)
int strlen(const char* str);
int strcmp(const char* str1, const char* str2);
int strncmp(const char* str1, const char* str2, int n);
char* strcpy(char* dest, const char* src);
char* strncpy(char* dest, const char* src, int n);
char* strchr(const char* str, int c);
char* strrchr(const char* str, int c);
char* strcat(char* dest, const char* src);
void* memset(void* ptr, int value, int size);
void* memcpy(void* dest, const void* src, int size);

// Printf implementation (defined in printf.c)
int kprintf(const char* format, ...);
int sprintf(char* buffer, const char* format, ...);

// Low-level I/O functions (defined in io.c)
uint8_t inb(uint16_t port);
void outb(uint16_t port, uint8_t value);
uint16_t inw(uint16_t port);
void outw(uint16_t port, uint16_t value);
uint32_t inl(uint16_t port);
void outl(uint16_t port, uint32_t value);

// Interrupt handling (defined in interrupts.c)
void interrupts_initialize(void);
void enable_interrupts(void);
void disable_interrupts(void);

#endif // KERNEL_H