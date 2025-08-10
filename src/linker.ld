/* =============================================================================
   Linker script for dev-os C kernel
   ============================================================================= */

ENTRY(kernel_main)

SECTIONS {
    /* Kernel loaded at 1MB (0x100000) */
    . = 0x100000;
    
    /* Text section (code) */
    .text ALIGN(4K) : {
        *(.text)
    }
    
    /* Read-only data */
    .rodata ALIGN(4K) : {
        *(.rodata)
    }
    
    /* Data section (initialized variables) */
    .data ALIGN(4K) : {
        *(.data)
    }
    
    /* BSS section (uninitialized variables) */
    .bss ALIGN(4K) : {
        *(COMMON)
        *(.bss)
    }
    
    /* Discard sections we don't need */
    /DISCARD/ : {
        *(.comment)
        *(.eh_frame)
    }
}