// =============================================================================
// dev-os C Kernel: Terminal/VGA display driver
// =============================================================================

#include "kernel.h"

// VGA text mode constants
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY 0xB8000

// Global terminal state
static int terminal_row = 0;
static int terminal_column = 0;
static vga_color_t terminal_color = VGA_COLOR_WHITE;
static uint16_t* terminal_buffer = (uint16_t*)VGA_MEMORY;

// Helper function to create VGA entry
static inline uint16_t vga_entry(unsigned char uc, vga_color_t color) {
    return (uint16_t)uc | (uint16_t)color << 8;
}

// Initialize terminal
void terminal_initialize(void) {
    terminal_row = 0;
    terminal_column = 0;
    terminal_color = VGA_COLOR_WHITE;
    terminal_buffer = (uint16_t*)VGA_MEMORY;
    terminal_clear();
}

// Clear terminal screen
void terminal_clear(void) {
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            const int index = y * VGA_WIDTH + x;
            terminal_buffer[index] = vga_entry(' ', terminal_color);
        }
    }
    terminal_row = 0;
    terminal_column = 0;
}

// Set terminal color
void terminal_set_color(vga_color_t color) {
    terminal_color = color;
}

// Scroll screen up one line
static void terminal_scroll(void) {
    // Move all lines up by one
    for (int y = 1; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            terminal_buffer[(y-1) * VGA_WIDTH + x] = terminal_buffer[y * VGA_WIDTH + x];
        }
    }
    
    // Clear the last line
    for (int x = 0; x < VGA_WIDTH; x++) {
        terminal_buffer[(VGA_HEIGHT-1) * VGA_WIDTH + x] = vga_entry(' ', terminal_color);
    }
    
    terminal_row = VGA_HEIGHT - 1;
}

// Put character at specific position
void terminal_put_char_at(char c, int x, int y) {
    if (x >= 0 && x < VGA_WIDTH && y >= 0 && y < VGA_HEIGHT) {
        const int index = y * VGA_WIDTH + x;
        terminal_buffer[index] = vga_entry(c, terminal_color);
    }
}

// Put character at current position
void terminal_put_char(char c) {
    if (c == '\n') {
        terminal_column = 0;
        terminal_row++;
    } else if (c == '\r') {
        terminal_column = 0;
    } else if (c == '\t') {
        // Tab to next 4-character boundary
        terminal_column = (terminal_column + 4) & ~3;
        if (terminal_column >= VGA_WIDTH) {
            terminal_column = 0;
            terminal_row++;
        }
    } else if (c == '\b') {
        // Backspace
        if (terminal_column > 0) {
            terminal_column--;
            terminal_put_char_at(' ', terminal_column, terminal_row);
        }
    } else {
        // Regular character
        terminal_put_char_at(c, terminal_column, terminal_row);
        terminal_column++;
    }
    
    // Handle line wrap
    if (terminal_column >= VGA_WIDTH) {
        terminal_column = 0;
        terminal_row++;
    }
    
    // Handle screen overflow
    if (terminal_row >= VGA_HEIGHT) {
        terminal_scroll();
    }
    
    // Update hardware cursor
    terminal_set_cursor(terminal_column, terminal_row);
}

// Write string to terminal
void terminal_write_string(const char* data) {
    for (int i = 0; data[i] != '\0'; i++) {
        terminal_put_char(data[i]);
    }
}

// Set hardware cursor position
void terminal_set_cursor(int x, int y) {
    uint16_t pos = y * VGA_WIDTH + x;
    
    // Send low byte
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    
    // Send high byte
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}