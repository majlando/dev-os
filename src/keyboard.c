// =============================================================================
// dev-os C Kernel: Keyboard driver (PS/2)
// =============================================================================

#include "kernel.h"

// PS/2 keyboard constants
#define KEYBOARD_DATA_PORT    0x60
#define KEYBOARD_STATUS_PORT  0x64
#define KEYBOARD_COMMAND_PORT 0x64

// Keyboard scan codes to ASCII mapping (US QWERTY layout)
static const char scancode_to_ascii[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', // 0-9
    '9', '0', '-', '=', '\b',                       // 10-14
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', // 15-28
    0,    // 29 - Control
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', // 30-39
    '\'', '`', 0,        // 40-42 (42 is left shift)
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, // 43-54 (54 is right shift)
    '*',    // 55
    0,      // 56 - Alt
    ' ',    // 57 - Space bar
    0,      // 58 - Caps lock
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 59-68 - F1-F10 keys
    0,      // 69 - Num lock
    0,      // 70 - Scroll Lock
    0,      // 71 - Home key
    0,      // 72 - Up Arrow
    0,      // 73 - Page Up
    '-',    // 74
    0,      // 75 - Left Arrow
    0,      // 76
    0,      // 77 - Right Arrow
    '+',    // 78
    0,      // 79 - End key
    0,      // 80 - Down Arrow
    0,      // 81 - Page Down
    0,      // 82 - Insert Key
    0,      // 83 - Delete Key
    0, 0, 0,
    0,      // 87 - F11 Key
    0,      // 88 - F12 Key
    0,      // All other keys are undefined
};

// Shifted versions of keys
static const char scancode_to_ascii_shifted[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', // 0-9
    '(', ')', '_', '+', '\b',                       // 10-14
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', // 15-28
    0,    // 29 - Control
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', // 30-39
    '"', '~', 0,        // 40-42
    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, // 43-54
    '*',    // 55
    0,      // 56 - Alt
    ' ',    // 57 - Space bar
    // Rest same as unshifted
};

// Keyboard state
static bool shift_pressed = false;
static bool ctrl_pressed = false;
static bool alt_pressed = false;

// Initialize keyboard
void keyboard_initialize(void) {
    // For now, keyboard is already initialized by BIOS
    // In a full OS, we would set up interrupt handlers here
}

// Check if keyboard has data available
static bool keyboard_data_available(void) {
    return (inb(KEYBOARD_STATUS_PORT) & 1) != 0;
}

// Read raw scancode from keyboard
static uint8_t keyboard_read_scancode(void) {
    while (!keyboard_data_available()) {
        // Wait for keyboard data
        __asm__ volatile ("hlt"); // Halt until next interrupt
    }
    return inb(KEYBOARD_DATA_PORT);
}

// Get character from keyboard (blocking)
char keyboard_getchar(void) {
    while (1) {
        uint8_t scancode = keyboard_read_scancode();
        
        // Handle key release (high bit set)
        bool key_released = (scancode & 0x80) != 0;
        scancode &= 0x7F; // Remove release bit
        
        // Handle modifier keys
        if (scancode == 42 || scancode == 54) { // Left or right shift
            shift_pressed = !key_released;
            continue;
        } else if (scancode == 29) { // Ctrl
            ctrl_pressed = !key_released;
            continue;
        } else if (scancode == 56) { // Alt
            alt_pressed = !key_released;
            continue;
        }
        
        // Only process key press events
        if (key_released) {
            continue;
        }
        
        // Convert scancode to ASCII
        char ascii;
        if (shift_pressed && scancode < 128) {
            ascii = scancode_to_ascii_shifted[scancode];
        } else if (scancode < 128) {
            ascii = scancode_to_ascii[scancode];
        } else {
            continue; // Unknown scancode
        }
        
        // Handle Ctrl combinations
        if (ctrl_pressed && ascii >= 'a' && ascii <= 'z') {
            ascii = ascii - 'a' + 1; // Ctrl+A = 1, etc.
        } else if (ctrl_pressed && ascii >= 'A' && ascii <= 'Z') {
            ascii = ascii - 'A' + 1;
        }
        
        if (ascii != 0) {
            return ascii;
        }
    }
}

// Non-blocking keyboard check
bool keyboard_check_key(char* key) {
    if (keyboard_data_available()) {
        *key = keyboard_getchar();
        return true;
    }
    return false;
}

// Get keyboard state
void keyboard_get_state(bool* shift, bool* ctrl, bool* alt) {
    if (shift) *shift = shift_pressed;
    if (ctrl)  *ctrl = ctrl_pressed;
    if (alt)   *alt = alt_pressed;
}