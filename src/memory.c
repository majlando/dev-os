// =============================================================================
// dev-os C Kernel: Memory management system
// =============================================================================

#include "kernel.h"

// Memory constants
#define HEAP_START 0x100000     // 1MB - start of heap
#define HEAP_SIZE  0x400000     // 4MB heap size
#define BLOCK_HEADER_SIZE sizeof(memory_block_t)

// Memory block structure for linked list allocator
typedef struct memory_block {
    uint32_t size;
    bool is_free;
    struct memory_block* next;
    struct memory_block* prev;
} memory_block_t;

// Global heap state
static memory_block_t* heap_start = NULL;
static uint32_t total_memory = HEAP_SIZE;
static uint32_t used_memory = 0;
static uint32_t allocation_count = 0;

// Initialize memory management system
void memory_initialize(void) {
    heap_start = (memory_block_t*)HEAP_START;
    
    // Initialize first block spanning entire heap
    heap_start->size = HEAP_SIZE - BLOCK_HEADER_SIZE;
    heap_start->is_free = true;
    heap_start->next = NULL;
    heap_start->prev = NULL;
    
    used_memory = BLOCK_HEADER_SIZE;  // Just the initial header
    allocation_count = 0;
}

// Find a free block of at least the requested size
static memory_block_t* find_free_block(uint32_t size) {
    memory_block_t* current = heap_start;
    
    while (current != NULL) {
        if (current->is_free && current->size >= size) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;  // No suitable block found
}

// Split a block if it's significantly larger than needed
static void split_block(memory_block_t* block, uint32_t size) {
    if (block->size >= size + BLOCK_HEADER_SIZE + 32) {  // Only split if worthwhile
        memory_block_t* new_block = (memory_block_t*)((uint8_t*)block + BLOCK_HEADER_SIZE + size);
        
        new_block->size = block->size - size - BLOCK_HEADER_SIZE;
        new_block->is_free = true;
        new_block->next = block->next;
        new_block->prev = block;
        
        if (block->next) {
            block->next->prev = new_block;
        }
        
        block->next = new_block;
        block->size = size;
        
        used_memory += BLOCK_HEADER_SIZE;  // Account for new header
    }
}

// Merge adjacent free blocks
static void merge_free_blocks(memory_block_t* block) {
    // Merge with next block if it's free
    if (block->next && block->next->is_free) {
        block->size += block->next->size + BLOCK_HEADER_SIZE;
        
        if (block->next->next) {
            block->next->next->prev = block;
        }
        
        block->next = block->next->next;
        used_memory -= BLOCK_HEADER_SIZE;  // One less header
    }
    
    // Merge with previous block if it's free
    if (block->prev && block->prev->is_free) {
        block->prev->size += block->size + BLOCK_HEADER_SIZE;
        
        if (block->next) {
            block->next->prev = block->prev;
        }
        
        block->prev->next = block->next;
        used_memory -= BLOCK_HEADER_SIZE;  // One less header
    }
}

// Allocate memory
void* kmalloc(uint32_t size) {
    if (size == 0) {
        return NULL;
    }
    
    // Align size to 4-byte boundary
    size = (size + 3) & ~3;
    
    // Find suitable free block
    memory_block_t* block = find_free_block(size);
    if (!block) {
        return NULL;  // Out of memory
    }
    
    // Split block if it's much larger than needed
    split_block(block, size);
    
    // Mark block as used
    block->is_free = false;
    used_memory += size;
    allocation_count++;
    
    // Return pointer to data (after header)
    return (uint8_t*)block + BLOCK_HEADER_SIZE;
}

// Free memory
void kfree(void* ptr) {
    if (!ptr) {
        return;
    }
    
    // Get block header (before the data pointer)
    memory_block_t* block = (memory_block_t*)((uint8_t*)ptr - BLOCK_HEADER_SIZE);
    
    // Validate that this looks like a real block
    if (block < heap_start || (uint8_t*)block >= (uint8_t*)heap_start + HEAP_SIZE) {
        return;  // Invalid pointer
    }
    
    if (block->is_free) {
        return;  // Double free
    }
    
    // Mark as free
    block->is_free = true;
    used_memory -= block->size;
    allocation_count--;
    
    // Merge with adjacent free blocks
    merge_free_blocks(block);
}

// Get memory information
void memory_get_info(memory_info_t* info) {
    if (!info) {
        return;
    }
    
    info->total_memory = total_memory;
    info->used_memory = used_memory;
    info->free_memory = total_memory - used_memory;
    info->heap_start = HEAP_START;
    info->heap_end = HEAP_START + HEAP_SIZE;
    info->allocation_count = allocation_count;
}

// Memory debugging - dump heap state
void memory_dump_heap(void) {
    memory_block_t* current = heap_start;
    int block_num = 0;
    
    kprintf("Memory Heap Dump:\n");
    kprintf("=================\n");
    
    while (current != NULL) {
        kprintf("Block %d: Addr=0x%x, Size=%d, Free=%s\n",
                block_num,
                (uint32_t)current,
                current->size,
                current->is_free ? "Yes" : "No");
        
        current = current->next;
        block_num++;
        
        // Prevent infinite loops
        if (block_num > 100) {
            kprintf("... (truncated)\n");
            break;
        }
    }
    
    kprintf("Total blocks: %d\n", block_num);
}