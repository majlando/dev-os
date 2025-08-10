// =============================================================================
// dev-os C Kernel: Low-level I/O port operations
// =============================================================================

#include "kernel.h"

// Read byte from I/O port
uint8_t inb(uint16_t port) {
    uint8_t result;
    __asm__ volatile ("inb %1, %0" : "=a" (result) : "Nd" (port));
    return result;
}

// Write byte to I/O port
void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a" (value), "Nd" (port));
}

// Read word from I/O port
uint16_t inw(uint16_t port) {
    uint16_t result;
    __asm__ volatile ("inw %1, %0" : "=a" (result) : "Nd" (port));
    return result;
}

// Write word to I/O port
void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" : : "a" (value), "Nd" (port));
}

// Read double word from I/O port
uint32_t inl(uint16_t port) {
    uint32_t result;
    __asm__ volatile ("inl %1, %0" : "=a" (result) : "Nd" (port));
    return result;
}

// Write double word to I/O port
void outl(uint16_t port, uint32_t value) {
    __asm__ volatile ("outl %0, %1" : : "a" (value), "Nd" (port));
}

// I/O delay (for older hardware)
void io_wait(void) {
    // Port 0x80 is used for POST codes and is safe for delays
    outb(0x80, 0);
}