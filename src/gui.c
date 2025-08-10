// =============================================================================
// dev-os Simple GUI: Basic windowing system with mouse support
// =============================================================================
// Provides foundation for graphical applications:
// - Window management (create, move, resize, close)
// - Mouse cursor and click handling
// - Simple drawing primitives
// - Desktop environment with taskbar
// =============================================================================

#include "kernel.h"
#include "shell.h"

// VGA graphics mode constants
#define VGA_WIDTH 320
#define VGA_HEIGHT 200
#define VGA_PIXELS (VGA_WIDTH * VGA_HEIGHT)

// Colors in 256-color VGA palette
#define COLOR_BLACK 0
#define COLOR_BLUE 1
#define COLOR_GREEN 2
#define COLOR_CYAN 3
#define COLOR_RED 4
#define COLOR_MAGENTA 5
#define COLOR_BROWN 6
#define COLOR_LIGHT_GRAY 7
#define COLOR_DARK_GRAY 8
#define COLOR_LIGHT_BLUE 9
#define COLOR_LIGHT_GREEN 10
#define COLOR_LIGHT_CYAN 11
#define COLOR_LIGHT_RED 12
#define COLOR_PINK 13
#define COLOR_YELLOW 14
#define COLOR_WHITE 15

// Window structure
typedef struct window {
    int id;
    int x, y;
    int width, height;
    char title[64];
    bool visible;
    bool focused;
    uint8_t bg_color;
    uint8_t fg_color;
    struct window* next;
} window_t;

// Mouse state
typedef struct {
    int x, y;
    bool left_pressed;
    bool right_pressed;
    bool middle_pressed;
} mouse_t;

// GUI state
static bool gui_initialized = false;
static bool gui_mode = false;
static uint8_t* vga_buffer = (uint8_t*)0xA0000;  // VGA memory
static window_t* window_list = NULL;
static window_t* focused_window = NULL;
static int next_window_id = 1;
static mouse_t mouse_state = {160, 100, false, false, false};

// Function prototypes
bool gui_initialize(void);
void gui_cleanup(void);
void set_vga_mode(void);
void set_text_mode(void);
void plot_pixel(int x, int y, uint8_t color);
void draw_line(int x1, int y1, int x2, int y2, uint8_t color);
void draw_rect(int x, int y, int width, int height, uint8_t color);
void fill_rect(int x, int y, int width, int height, uint8_t color);
window_t* create_window(int x, int y, int width, int height, const char* title);
void destroy_window(window_t* window);
void draw_window(window_t* window);
void draw_desktop(void);
void draw_taskbar(void);
void draw_cursor(void);
void handle_mouse_click(int x, int y);
window_t* window_at_point(int x, int y);

// GUI command - enter graphical mode
int cmd_gui(void) {
    if (gui_mode) {
        kprintf("GUI is already running. Use 'exit' to return to text mode.\n");
        return SHELL_CONTINUE;
    }
    
    if (!gui_initialize()) {
        kprintf("Failed to initialize GUI\n");
        return SHELL_CONTINUE;
    }
    
    kprintf("Entering GUI mode...\n");
    kprintf("Note: This is a simulated GUI - mouse and graphics not fully implemented\n");
    kprintf("Press 'q' to return to text mode\n");
    
    // Small delay to show message
    for (volatile int i = 0; i < 2000000; i++);
    
    // Enter graphics mode
    set_vga_mode();
    gui_mode = true;
    
    // Create demo windows
    create_window(50, 50, 200, 150, "Terminal");
    create_window(100, 80, 180, 120, "File Manager");
    create_window(150, 110, 160, 100, "Calculator");
    
    // Main GUI loop
    while (gui_mode) {
        // Draw everything
        draw_desktop();
        
        // Handle input
        char key = keyboard_getchar();
        
        if (key == 'q' || key == 'Q') {
            gui_mode = false;
            break;
        } else if (key == 'c' || key == 'C') {
            // Create new window
            create_window(mouse_state.x, mouse_state.y, 150, 100, "New Window");
        } else if (key == 'm' || key == 'M') {
            // Move mouse cursor (simulate)
            mouse_state.x = (mouse_state.x + 10) % VGA_WIDTH;
            mouse_state.y = (mouse_state.y + 10) % VGA_HEIGHT;
        }
        
        // Small delay
        for (volatile int i = 0; i < 50000; i++);
    }
    
    // Return to text mode
    set_text_mode();
    gui_cleanup();
    
    terminal_clear();
    kprintf("Returned to text mode\n");
    
    return SHELL_CONTINUE;
}

// Initialize GUI system
bool gui_initialize(void) {
    if (gui_initialized) {
        return true;
    }
    
    // Initialize mouse state
    mouse_state.x = VGA_WIDTH / 2;
    mouse_state.y = VGA_HEIGHT / 2;
    mouse_state.left_pressed = false;
    mouse_state.right_pressed = false;
    mouse_state.middle_pressed = false;
    
    gui_initialized = true;
    return true;
}

// Cleanup GUI system
void gui_cleanup(void) {
    // Destroy all windows
    window_t* current = window_list;
    while (current) {
        window_t* next = current->next;
        destroy_window(current);
        current = next;
    }
    
    window_list = NULL;
    focused_window = NULL;
    gui_initialized = false;
}

// Set VGA graphics mode (simulated)
void set_vga_mode(void) {
    // In real implementation, this would switch to VGA mode 13h (320x200x256)
    // For simulation, we just clear the screen and note the mode change
    terminal_clear();
    terminal_set_color(VGA_COLOR_LIGHT_BLUE);
    kprintf("=== VGA Graphics Mode 320x200x256 ===\n");
    terminal_set_color(VGA_COLOR_WHITE);
}

// Return to text mode
void set_text_mode(void) {
    // In real implementation, this would switch back to text mode
    terminal_clear();
}

// Plot a pixel (simulated with text characters)
void plot_pixel(int x, int y, uint8_t color) {
    // In real implementation, this would write to VGA memory
    // For simulation, we use text representation
    (void)x; (void)y; (void)color;
}

// Draw a line (simplified - horizontal/vertical only)
void draw_line(int x1, int y1, int x2, int y2, uint8_t color) {
    (void)x1; (void)y1; (void)x2; (void)y2; (void)color;
    // Simplified line drawing implementation would go here
}

// Draw rectangle outline
void draw_rect(int x, int y, int width, int height, uint8_t color) {
    // Draw four sides
    draw_line(x, y, x + width - 1, y, color);                    // Top
    draw_line(x, y + height - 1, x + width - 1, y + height - 1, color); // Bottom
    draw_line(x, y, x, y + height - 1, color);                   // Left
    draw_line(x + width - 1, y, x + width - 1, y + height - 1, color);  // Right
}

// Fill rectangle
void fill_rect(int x, int y, int width, int height, uint8_t color) {
    for (int row = y; row < y + height; row++) {
        for (int col = x; col < x + width; col++) {
            plot_pixel(col, row, color);
        }
    }
}

// Create a new window
window_t* create_window(int x, int y, int width, int height, const char* title) {
    window_t* window = (window_t*)kmalloc(sizeof(window_t));
    if (!window) {
        return NULL;
    }
    
    window->id = next_window_id++;
    window->x = x;
    window->y = y;
    window->width = width;
    window->height = height;
    strcpy(window->title, title);
    window->visible = true;
    window->focused = (focused_window == NULL);
    window->bg_color = COLOR_LIGHT_GRAY;
    window->fg_color = COLOR_BLACK;
    window->next = window_list;
    
    window_list = window;
    
    if (window->focused) {
        focused_window = window;
    }
    
    return window;
}

// Destroy a window
void destroy_window(window_t* window) {
    if (!window) return;
    
    // Remove from linked list
    if (window_list == window) {
        window_list = window->next;
    } else {
        window_t* current = window_list;
        while (current && current->next != window) {
            current = current->next;
        }
        if (current) {
            current->next = window->next;
        }
    }
    
    // Update focused window
    if (focused_window == window) {
        focused_window = window_list;
    }
    
    kfree(window);
}

// Draw a window
void draw_window(window_t* window) {
    if (!window || !window->visible) return;
    
    // Draw window background
    fill_rect(window->x, window->y, window->width, window->height, window->bg_color);
    
    // Draw title bar
    fill_rect(window->x, window->y, window->width, 20, 
              window->focused ? COLOR_BLUE : COLOR_DARK_GRAY);
    
    // Draw window border
    draw_rect(window->x, window->y, window->width, window->height, 
              window->focused ? COLOR_WHITE : COLOR_DARK_GRAY);
    
    // In real implementation, title text would be drawn here
}

// Draw desktop background and taskbar
void draw_desktop(void) {
    // Fill background
    fill_rect(0, 0, VGA_WIDTH, VGA_HEIGHT, COLOR_CYAN);
    
    // Draw all windows (back to front)
    window_t* current = window_list;
    while (current) {
        draw_window(current);
        current = current->next;
    }
    
    // Draw taskbar
    draw_taskbar();
    
    // Draw mouse cursor
    draw_cursor();
    
    // Text representation for simulation
    kprintf("\n┌─────────── GUI Desktop ──────────┐\n");
    kprintf("│                                  │\n");
    kprintf("│  Windows: ");
    
    current = window_list;
    int count = 0;
    while (current) {
        if (count > 0) kprintf(", ");
        kprintf("%s", current->title);
        if (current->focused) kprintf("*");
        current = current->next;
        count++;
    }
    
    for (int i = count * 10; i < 20; i++) kprintf(" ");
    kprintf("│\n");
    
    kprintf("│                                  │\n");
    kprintf("│  Mouse: (%3d,%3d)                │\n", mouse_state.x, mouse_state.y);
    kprintf("│                                  │\n");
    kprintf("│  Commands:                       │\n");
    kprintf("│    'c' - Create window           │\n");
    kprintf("│    'm' - Move mouse              │\n");
    kprintf("│    'q' - Quit GUI                │\n");
    kprintf("│                                  │\n");
    kprintf("└──────────────────────────────────┘\n");
}

// Draw taskbar at bottom
void draw_taskbar(void) {
    int taskbar_y = VGA_HEIGHT - 30;
    fill_rect(0, taskbar_y, VGA_WIDTH, 30, COLOR_DARK_GRAY);
    
    // Draw window buttons in taskbar
    int button_x = 5;
    window_t* current = window_list;
    
    while (current) {
        int button_width = 80;
        fill_rect(button_x, taskbar_y + 5, button_width, 20,
                  current->focused ? COLOR_LIGHT_GRAY : COLOR_GRAY);
        draw_rect(button_x, taskbar_y + 5, button_width, 20, COLOR_BLACK);
        
        button_x += button_width + 5;
        current = current->next;
    }
}

// Draw mouse cursor
void draw_cursor(void) {
    // Draw simple cursor at mouse position
    plot_pixel(mouse_state.x, mouse_state.y, COLOR_WHITE);
    plot_pixel(mouse_state.x + 1, mouse_state.y, COLOR_BLACK);
    plot_pixel(mouse_state.x, mouse_state.y + 1, COLOR_BLACK);
}

// Handle mouse click
void handle_mouse_click(int x, int y) {
    window_t* clicked_window = window_at_point(x, y);
    
    if (clicked_window && clicked_window != focused_window) {
        // Focus clicked window
        if (focused_window) {
            focused_window->focused = false;
        }
        focused_window = clicked_window;
        clicked_window->focused = true;
    }
}

// Find window at given point
window_t* window_at_point(int x, int y) {
    window_t* current = window_list;
    
    while (current) {
        if (current->visible &&
            x >= current->x && x < current->x + current->width &&
            y >= current->y && y < current->y + current->height) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;
}