; =============================================================================
; dev-os Stage 2: Extended features bootloader
; =============================================================================
; Loaded by stage 1 bootloader for advanced functionality:
; - Command history with up/down arrows
; - Tab completion 
; - Color-coded output
; - Extended command set
; - File system basics
; =============================================================================

BITS 16
ORG 0x8000          ; Load stage 2 at 0x8000

; Constants
HISTORY_SIZE        equ 5
HISTORY_ENTRY_SIZE  equ 64
MAX_COMMANDS        equ 10

; Color constants
COLOR_NORMAL        equ 0x07    ; white on black
COLOR_PROMPT        equ 0x0A    ; light green  
COLOR_ERROR         equ 0x0C    ; light red
COLOR_SUCCESS       equ 0x0E    ; yellow
COLOR_INFO          equ 0x0B    ; light cyan

stage2_start:
    ; Initialize stage 2 environment
    mov si, stage2_banner
    call print_color_string
    
    ; Initialize command history
    call init_history
    
    ; Enhanced main loop
stage2_main_loop:
    ; Display enhanced prompt with colors
    mov bl, COLOR_PROMPT
    mov si, enhanced_prompt
    call print_color_string
    
    ; Read command with history support
    call read_enhanced_line
    
    ; Process command with extended features
    call process_enhanced_command
    
    jmp stage2_main_loop

; =============================================================================
; Enhanced Input Handling with History
; =============================================================================
read_enhanced_line:
    pusha
    mov di, command_buffer
    mov word [buffer_pos], 0
    mov word [history_pos], 0

.input_loop:
    xor ax, ax
    int 0x16                ; get key
    
    cmp ah, 0x48            ; up arrow scan code
    je .history_up
    cmp ah, 0x50            ; down arrow scan code  
    je .history_down
    cmp al, 0x09            ; tab key
    je .tab_complete
    cmp al, 0x0D            ; enter
    je .input_done
    cmp al, 0x08            ; backspace
    je .handle_backspace
    cmp al, 27              ; escape
    je .emergency_reboot
    
    ; Handle printable characters
    cmp al, 0x20
    jb .input_loop
    cmp al, 0x7E
    ja .input_loop
    
    ; Check buffer space
    mov bx, [buffer_pos]
    cmp bx, BUFFER_SIZE-1
    jae .input_loop
    
    ; Store and echo character
    mov [di+bx], al
    inc word [buffer_pos]
    call echo_char
    jmp .input_loop

.history_up:
    call load_history_up
    jmp .input_loop

.history_down:
    call load_history_down  
    jmp .input_loop

.tab_complete:
    call attempt_tab_completion
    jmp .input_loop

.handle_backspace:
    mov bx, [buffer_pos]
    test bx, bx
    jz .input_loop
    
    dec word [buffer_pos]
    call visual_backspace
    jmp .input_loop

.emergency_reboot:
    int 0x19

.input_done:
    ; Add to history if not empty
    mov al, [command_buffer]
    test al, al
    jz .skip_history
    call add_to_history
.skip_history:
    ; Null terminate
    mov bx, [buffer_pos] 
    mov byte [di+bx], 0
    call print_newline
    popa
    ret

; =============================================================================
; Command History Management
; =============================================================================
init_history:
    mov di, command_history
    mov cx, HISTORY_SIZE * HISTORY_ENTRY_SIZE
    xor al, al
    rep stosb
    mov word [history_count], 0
    ret

add_to_history:
    pusha
    ; Find next history slot
    mov ax, [history_count]
    cmp ax, HISTORY_SIZE
    jb .add_entry
    
    ; Shift history entries up
    mov si, command_history + HISTORY_ENTRY_SIZE
    mov di, command_history
    mov cx, (HISTORY_SIZE-1) * HISTORY_ENTRY_SIZE
    rep movsb
    dec word [history_count]

.add_entry:
    mov ax, [history_count]
    mov bx, HISTORY_ENTRY_SIZE
    mul bx
    mov di, command_history
    add di, ax
    
    mov si, command_buffer
    mov cx, HISTORY_ENTRY_SIZE-1
.copy_loop:
    lodsb
    stosb
    test al, al
    jz .copy_done
    loop .copy_loop
.copy_done:
    inc word [history_count]
    popa
    ret

load_history_up:
    ; Implementation for loading previous command
    ret

load_history_down:  
    ; Implementation for loading next command
    ret

; =============================================================================
; Tab Completion
; =============================================================================
attempt_tab_completion:
    pusha
    ; Simple tab completion for commands
    mov si, command_buffer
    mov cx, [buffer_pos]
    test cx, cx
    jz .complete_done
    
    ; Try to match against command list
    mov di, command_list
    mov dx, MAX_COMMANDS
    
.try_next_command:
    push si
    push di
    mov bx, cx
.compare_chars:
    test bx, bx
    jz .found_match
    lodsb
    cmp al, [di]
    jne .no_match
    inc di
    dec bx
    jmp .compare_chars
    
.found_match:
    ; Complete the command
    pop di
    pop si
    add di, cx      ; skip matched portion
.complete_chars:
    mov al, [di]
    test al, al
    jz .complete_done
    cmp al, ' '
    je .complete_done
    
    ; Add character to buffer
    mov bx, [buffer_pos]
    cmp bx, BUFFER_SIZE-1
    jae .complete_done
    mov [command_buffer + bx], al
    inc word [buffer_pos]
    call echo_char
    inc di
    jmp .complete_chars

.no_match:
    pop di
    pop si
    ; Skip to next command in list
.skip_to_next:
    mov al, [di]
    inc di
    test al, al
    jnz .skip_to_next
    dec dx
    jnz .try_next_command

.complete_done:
    popa
    ret

; =============================================================================
; Enhanced Command Processing
; =============================================================================
process_enhanced_command:
    pusha
    
    ; Check built-in commands first
    call check_builtin_commands
    jc .command_handled
    
    ; Extended commands
    call check_extended_commands
    jc .command_handled
    
    ; Unknown command with suggestion
    call suggest_command
    
.command_handled:
    popa
    ret

check_extended_commands:
    ; Advanced commands: ls, cat, edit, etc.
    ; For now, just return not found
    clc
    ret

suggest_command:
    mov bl, COLOR_ERROR
    mov si, unknown_command_msg
    call print_color_string
    ret

; =============================================================================
; Color Output Functions  
; =============================================================================
print_color_string:
    ; Print string in SI with color in BL
    pusha
.next_char:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0x00
    ; Note: BIOS doesn't support color in teletype mode
    ; Would need to use write character/attribute function
    int 0x10
    jmp .next_char
.done:
    popa
    ret

echo_char:
    mov ah, 0x0E
    mov bh, 0x00
    int 0x10
    ret

visual_backspace:
    mov ah, 0x0E
    mov al, 0x08
    mov bh, 0x00
    int 0x10
    mov al, 0x20
    int 0x10
    mov al, 0x08
    int 0x10
    ret

print_newline:
    pusha
    mov al, 0x0D
    call echo_char
    mov al, 0x0A
    call echo_char
    popa
    ret

; Include functions from stage 1 (print_string, strcmp, etc.)
%include "stage1_functions.inc"

; =============================================================================
; Data Section
; =============================================================================
stage2_banner   db "dev-os Stage 2 - Extended Features", 0x0D, 0x0A, 0
enhanced_prompt db "dev-os> ", 0
unknown_command_msg db "Command not found. Try 'help'", 0x0D, 0x0A, 0

; Command list for tab completion
command_list:
    db "help", 0
    db "clear", 0  
    db "reboot", 0
    db "time", 0
    db "mem", 0
    db "echo", 0
    db "calc", 0
    db "ver", 0
    db "ls", 0
    db "cat", 0
    db 0            ; end marker

; Variables
BUFFER_SIZE         equ 64
buffer_pos          dw 0
command_buffer      times BUFFER_SIZE db 0
history_pos         dw 0  
history_count       dw 0
command_history     times (HISTORY_SIZE * HISTORY_ENTRY_SIZE) db 0

; Pad to sector boundary if needed
TIMES 1024-($-$$) db 0