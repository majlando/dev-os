; =============================================================================
; dev-os: C-enabled bootloader with protected mode transition
; =============================================================================
; This bootloader sets up a minimal C runtime environment:
; 1. Boots in real mode (16-bit)
; 2. Sets up basic services
; 3. Transitions to protected mode (32-bit) 
; 4. Loads and executes C kernel
; =============================================================================

BITS 16
ORG 0x7C00

; Constants
KERNEL_LOAD_ADDR    equ 0x10000     ; Load C kernel at 1MB
STACK_TOP           equ 0x90000     ; Stack at 576KB
C_KERNEL_ENTRY      equ 0x10000     ; C kernel entry point

; Boot sector entry point
start:
    cli
    
    ; Initialize segments and stack
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    
    sti
    
    ; Set up video mode
    mov ah, 0x00
    mov al, 0x03        ; 80x25 text mode
    int 0x10
    
    ; Display startup message
    mov si, boot_msg
    call print_string
    
    ; Enable A20 line (required for protected mode)
    call enable_a20
    
    ; Load C kernel from disk
    call load_c_kernel
    
    ; Set up protected mode
    call setup_protected_mode
    
    ; Should not reach here
    jmp $

; =============================================================================
; Real Mode Services
; =============================================================================

; Print string in SI
print_string:
    pusha
.next:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0x00
    int 0x10
    jmp .next
.done:
    popa
    ret

; Enable A20 line for >1MB memory access
enable_a20:
    pusha
    mov si, a20_msg
    call print_string
    
    ; Try BIOS method first
    mov ax, 0x2401
    int 0x15
    jc .keyboard_method
    
    ; Test A20
    call test_a20
    cmp ax, 1
    je .a20_done
    
.keyboard_method:
    ; Use keyboard controller method
    call a20_keyboard
    
.a20_done:
    mov si, a20_ok_msg
    call print_string
    popa
    ret

; Test if A20 line is enabled
test_a20:
    pushf
    push ds
    push es
    push di
    push si
    
    cli
    xor ax, ax
    mov es, ax
    mov di, 0x0500
    
    mov ax, 0xFFFF
    mov ds, ax  
    mov si, 0x0510
    
    mov al, byte [es:di]
    push ax
    mov al, byte [ds:si]
    push ax
    
    mov byte [es:di], 0x00
    mov byte [ds:si], 0xFF
    cmp byte [es:di], 0xFF
    
    pop ax
    mov byte [ds:si], al
    pop ax
    mov byte [es:di], al
    
    mov ax, 0
    je .a20_exit
    mov ax, 1
    
.a20_exit:
    pop si
    pop di
    pop es
    pop ds
    popf
    ret

; Enable A20 via keyboard controller
a20_keyboard:
    cli
    call a20wait
    mov al, 0xAD
    out 0x64, al        ; Disable keyboard
    
    call a20wait
    mov al, 0xD0
    out 0x64, al        ; Read from input
    
    call a20wait2
    in al, 0x60
    push ax
    
    call a20wait
    mov al, 0xD1
    out 0x64, al        ; Write to output
    
    call a20wait
    pop ax
    or al, 2            ; Enable A20
    out 0x60, al
    
    call a20wait
    mov al, 0xAE
    out 0x64, al        ; Enable keyboard
    
    call a20wait
    sti
    ret

a20wait:
    in al, 0x64
    test al, 2
    jnz a20wait
    ret

a20wait2:
    in al, 0x64
    test al, 1
    jz a20wait2
    ret

; Load C kernel from disk
load_c_kernel:
    pusha
    mov si, load_msg
    call print_string
    
    ; Reset disk
    mov ah, 0x00
    mov dl, 0x00        ; Floppy drive A
    int 0x13
    jc .load_error
    
    ; Load kernel sectors (sectors 2-10 = ~4KB)
    mov ah, 0x02        ; Read sectors
    mov al, 8           ; Number of sectors
    mov ch, 0           ; Cylinder 0
    mov cl, 2           ; Start from sector 2
    mov dh, 0           ; Head 0
    mov dl, 0x00        ; Drive A
    mov bx, KERNEL_LOAD_ADDR
    int 0x13
    jc .load_error
    
    mov si, load_ok_msg
    call print_string
    popa
    ret
    
.load_error:
    mov si, load_error_msg
    call print_string
    jmp $

; Set up protected mode and jump to C kernel
setup_protected_mode:
    mov si, pmode_msg
    call print_string
    
    cli
    
    ; Load GDT
    lgdt [gdt_descriptor]
    
    ; Enable protected mode
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    
    ; Far jump to flush pipeline and enter protected mode
    jmp CODE_SEG:protected_mode_entry

; =============================================================================
; Global Descriptor Table (GDT)
; =============================================================================
gdt_start:

gdt_null:
    dd 0x0              ; Null descriptor
    dd 0x0

gdt_code:
    dw 0xFFFF           ; Limit (low 16 bits)
    dw 0x0000           ; Base (low 16 bits) 
    db 0x00             ; Base (bits 16-23)
    db 10011010b        ; Access byte (code segment)
    db 11001111b        ; Granularity byte  
    db 0x00             ; Base (bits 24-31)

gdt_data:
    dw 0xFFFF           ; Limit (low 16 bits)
    dw 0x0000           ; Base (low 16 bits)
    db 0x00             ; Base (bits 16-23) 
    db 10010010b        ; Access byte (data segment)
    db 11001111b        ; Granularity byte
    db 0x00             ; Base (bits 24-31)

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1      ; Size
    dd gdt_start                    ; Offset

; GDT segment selectors
CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

; =============================================================================
; Protected Mode Entry (32-bit)
; =============================================================================
BITS 32
protected_mode_entry:
    ; Set up data segments
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax  
    mov gs, ax
    
    ; Set up stack
    mov esp, STACK_TOP
    
    ; Clear screen in protected mode
    mov edi, 0xB8000    ; VGA text buffer
    mov ecx, 80*25      ; Screen size
    mov ax, 0x0F20      ; White on black space
    rep stosw
    
    ; Display protected mode message
    mov esi, pmode_ok_msg
    mov edi, 0xB8000
    call print_string_32
    
    ; Jump to C kernel
    call C_KERNEL_ENTRY
    
    ; Should not return
    jmp $

; Print string in 32-bit protected mode
print_string_32:
    pusha
    mov ebx, 0xB8000
.next:
    lodsb
    test al, al
    jz .done
    mov [ebx], al
    mov byte [ebx+1], 0x0F  ; White on black
    add ebx, 2
    jmp .next
.done:
    popa
    ret

; =============================================================================
; Data Section
; =============================================================================
BITS 16

boot_msg        db "dev-os: Initializing C runtime...", 0x0D, 0x0A, 0
a20_msg         db "Enabling A20 line...", 0x0D, 0x0A, 0
a20_ok_msg      db "A20 enabled", 0x0D, 0x0A, 0
load_msg        db "Loading C kernel...", 0x0D, 0x0A, 0
load_ok_msg     db "Kernel loaded", 0x0D, 0x0A, 0
load_error_msg  db "Load failed!", 0x0D, 0x0A, 0
pmode_msg       db "Entering protected mode...", 0x0D, 0x0A, 0

BITS 32
pmode_ok_msg    db "Protected mode active - C kernel starting", 0

; =============================================================================
; Boot Signature
; =============================================================================
TIMES 510-($-$$) db 0
DW 0xAA55