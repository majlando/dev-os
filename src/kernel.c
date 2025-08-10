// =============================================================================
// dev-os C Kernel: Main kernel implementation
// =============================================================================
// This is the main C kernel that runs after the bootloader sets up
// protected mode. It provides a modern C-based operating system interface.
// =============================================================================

#include "kernel.h"
#include "shell.h"
#include "filesystem.h"

// Global variables
static char command_buffer[256];
static int cursor_x = 0;
static int cursor_y = 0;

// Kernel entry point (called from assembly bootloader)
void kernel_main(void) {
    // Initialize kernel subsystems
    terminal_initialize();
    memory_initialize();
    
    // Initialize filesystem
    if (!filesystem_initialize()) {
        kprintf("Warning: File system initialization failed\n");
    }
    
    // Initialize enhanced shell
    shell_initialize();
    
    // Display startup banner
    terminal_set_color(VGA_COLOR_LIGHT_GREEN);
    kprintf("\ndev-os Integrated System v2.0\n");
    terminal_set_color(VGA_COLOR_WHITE);
    kprintf("Full-featured OS with enhanced shell, file system, and text editor\n\n");
    
    // Run enhanced shell (this replaces the simple command loop)
    shell_run();
    
    // If shell exits, show kernel prompt for debugging
    kprintf("\nKernel Debug Mode - Enhanced Shell Exited\n");
    kprintf("Available kernel commands: help, clear, malloc, calc, cpuid, meminfo, reboot\n\n");
    
    // Fallback kernel command loop
    while (1) {
        terminal_set_color(VGA_COLOR_YELLOW);
        kprintf("kernel> ");
        terminal_set_color(VGA_COLOR_WHITE);
        
        // Read command
        read_line(command_buffer, sizeof(command_buffer));
        
        // Process kernel command
        if (strcmp(command_buffer, "shell") == 0) {
            kprintf("\nRestarting enhanced shell...\n\n");
            shell_run();
            kprintf("\nBack to kernel debug mode\n");
        } else {
            process_command(command_buffer);
        }
    }
}

// Read a line of input from keyboard
void read_line(char* buffer, int max_length) {
    int index = 0;
    char ch;
    
    while (1) {
        ch = keyboard_getchar();
        
        if (ch == '\n' || ch == '\r') {
            buffer[index] = '\0';
            kprintf("\n");
            break;
        } else if (ch == '\b') {  // Backspace
            if (index > 0) {
                index--;
                // Move cursor back and erase character
                if (cursor_x > 0) {
                    cursor_x--;
                    terminal_put_char_at(' ', cursor_x, cursor_y);
                    terminal_set_cursor(cursor_x, cursor_y);
                }
            }
        } else if (ch >= 32 && ch <= 126 && index < max_length - 1) {  // Printable characters
            buffer[index++] = ch;
            terminal_put_char(ch);
        }
    }
}

// Process user commands
void process_command(const char* command) {
    if (strcmp(command, "") == 0) {
        return;  // Empty command
    } else if (strcmp(command, "help") == 0) {
        cmd_help();
    } else if (strcmp(command, "clear") == 0) {
        cmd_clear();
    } else if (strcmp(command, "malloc") == 0) {
        cmd_malloc_test();
    } else if (strncmp(command, "calc ", 5) == 0) {
        cmd_calc(command + 5);
    } else if (strcmp(command, "cpuid") == 0) {
        cmd_cpuid();
    } else if (strcmp(command, "meminfo") == 0) {
        cmd_meminfo();
    } else if (strcmp(command, "reboot") == 0) {
        cmd_reboot();
    } else {
        terminal_set_color(VGA_COLOR_LIGHT_RED);
        kprintf("Unknown command: %s\n", command);
        kprintf("Type 'help' for available commands.\n");
        terminal_set_color(VGA_COLOR_WHITE);
    }
}

// Command implementations
void cmd_help(void) {
    terminal_set_color(VGA_COLOR_LIGHT_BLUE);
    kprintf("dev-os C Kernel - Command Reference\n");
    kprintf("====================================\n");
    terminal_set_color(VGA_COLOR_WHITE);
    kprintf("help     - Display this help message\n");
    kprintf("clear    - Clear the terminal screen\n");
    kprintf("malloc   - Test dynamic memory allocation\n");
    kprintf("calc <expr> - Evaluate arithmetic expression\n");
    kprintf("           Examples: calc 2+3, calc 10*5\n");
    kprintf("cpuid    - Display CPU identification\n");
    kprintf("meminfo  - Show memory usage statistics\n");
    kprintf("reboot   - Restart the computer\n");
}

void cmd_clear(void) {
    terminal_clear();
    cursor_x = 0;
    cursor_y = 0;
}

void cmd_malloc_test(void) {
    kprintf("Testing dynamic memory allocation...\n");
    
    // Test small allocation
    void* ptr1 = kmalloc(64);
    if (ptr1) {
        kprintf("Allocated 64 bytes at 0x%x\n", (uint32_t)ptr1);
        
        // Write test pattern
        char* test_data = (char*)ptr1;
        for (int i = 0; i < 64; i++) {
            test_data[i] = 'A' + (i % 26);
        }
        
        // Read back and verify
        kprintf("Test data: ");
        for (int i = 0; i < 16; i++) {
            kprintf("%c", test_data[i]);
        }
        kprintf("...\n");
        
        kfree(ptr1);
        kprintf("Memory freed successfully\n");
    } else {
        terminal_set_color(VGA_COLOR_LIGHT_RED);
        kprintf("Memory allocation failed!\n");
        terminal_set_color(VGA_COLOR_WHITE);
    }
}

void cmd_calc(const char* expression) {
    // Simple calculator implementation
    int result = evaluate_expression(expression);
    kprintf("Result: %d\n", result);
}

void cmd_cpuid(void) {
    kprintf("CPU Information:\n");
    
    // Get CPU vendor string
    uint32_t eax, ebx, ecx, edx;
    char vendor[13];
    
    // CPUID function 0 - get vendor string
    __asm__ volatile ("cpuid"
                     : "=a" (eax), "=b" (ebx), "=c" (ecx), "=d" (edx)
                     : "a" (0));
    
    // Extract vendor string
    *((uint32_t*)vendor) = ebx;
    *((uint32_t*)(vendor + 4)) = edx;
    *((uint32_t*)(vendor + 8)) = ecx;
    vendor[12] = '\0';
    
    kprintf("Vendor: %s\n", vendor);
    kprintf("Max CPUID function: %d\n", eax);
    
    if (eax >= 1) {
        // CPUID function 1 - get feature information
        __asm__ volatile ("cpuid"
                         : "=a" (eax), "=b" (ebx), "=c" (ecx), "=d" (edx)
                         : "a" (1));
        
        kprintf("Family: %d, Model: %d, Stepping: %d\n",
                (eax >> 8) & 0xF, (eax >> 4) & 0xF, eax & 0xF);
        
        kprintf("Features: ");
        if (edx & (1 << 0)) kprintf("FPU ");
        if (edx & (1 << 4)) kprintf("TSC ");
        if (edx & (1 << 15)) kprintf("CMOV ");
        if (edx & (1 << 23)) kprintf("MMX ");
        if (edx & (1 << 25)) kprintf("SSE ");
        if (edx & (1 << 26)) kprintf("SSE2 ");
        kprintf("\n");
    }
}

void cmd_meminfo(void) {
    memory_info_t info;
    memory_get_info(&info);
    
    kprintf("Memory Information:\n");
    kprintf("Total memory: %d KB\n", info.total_memory / 1024);
    kprintf("Used memory:  %d KB\n", info.used_memory / 1024);
    kprintf("Free memory:  %d KB\n", info.free_memory / 1024);
    kprintf("Heap start:   0x%x\n", info.heap_start);
    kprintf("Heap end:     0x%x\n", info.heap_end);
    kprintf("Allocations:  %d\n", info.allocation_count);
}

void cmd_reboot(void) {
    terminal_set_color(VGA_COLOR_YELLOW);
    kprintf("Rebooting system...\n");
    
    // Wait a moment
    for (volatile int i = 0; i < 1000000; i++);
    
    // Reboot via keyboard controller
    __asm__ volatile ("cli");
    
    uint8_t good = 0x02;
    while (good & 0x02) {
        good = inb(0x64);
    }
    outb(0x64, 0xFE);
    
    // If that fails, try triple fault
    __asm__ volatile ("int $0x00");
}

// Simple expression evaluator for calculator
int evaluate_expression(const char* expr) {
    // Very simple parser - handles single operations like "2+3", "10*5"
    int num1 = 0, num2 = 0;
    char op = 0;
    int i = 0;
    
    // Parse first number
    while (expr[i] >= '0' && expr[i] <= '9') {
        num1 = num1 * 10 + (expr[i] - '0');
        i++;
    }
    
    // Skip whitespace
    while (expr[i] == ' ') i++;
    
    // Get operator
    if (expr[i] == '+' || expr[i] == '-' || expr[i] == '*' || expr[i] == '/') {
        op = expr[i];
        i++;
    }
    
    // Skip whitespace
    while (expr[i] == ' ') i++;
    
    // Parse second number
    while (expr[i] >= '0' && expr[i] <= '9') {
        num2 = num2 * 10 + (expr[i] - '0');
        i++;
    }
    
    // Perform operation
    switch (op) {
        case '+': return num1 + num2;
        case '-': return num1 - num2;
        case '*': return num1 * num2;
        case '/': return num2 != 0 ? num1 / num2 : 0;
        default:  return num1;  // Just return first number if no valid operation
    }
}