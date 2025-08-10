; dev-os: Interactive x86 real-mode command-line OS (512 bytes)
; Commands: help, clear, reboot, time, mem, echo
; Assembled with: nasm -f bin -o dist/boot.bin src/boot.asm

BITS 16
ORG 0x7C00

; Constants
COLOR_NORMAL    equ 0x07    ; white on black
COLOR_PROMPT    equ 0x0A    ; light green on black
COLOR_ERROR     equ 0x0C    ; light red on black
BUFFER_SIZE     equ 64

start:
    cli                     ; disable interrupts while setting up
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00          ; simple stack below us
    sti

    ; Set video mode 03h (80x25 text) to ensure a clean screen
    mov ah, 0x00
    mov al, 0x03
    int 0x10

    ; Clear screen
    call clear_screen

    ; Print banner
    mov si, banner
    call print_string

    ; Initialize command buffer
    mov word [buffer_pos], 0

main_loop:
    ; Print prompt
    mov si, prompt_str
    call print_string
    
    ; Read command line
    call read_line
    
    ; Process command
    call process_command
    
    jmp main_loop

; ---------------------
; Screen Management
; ---------------------
clear_screen:
    pusha
    mov ah, 0x06        ; scroll up function
    mov al, 0x00        ; clear entire screen
    mov bh, COLOR_NORMAL ; normal attribute
    mov cx, 0x0000      ; upper left corner
    mov dx, 0x1850      ; lower right corner (24,79)
    int 0x10
    
    ; Set cursor to top-left
    mov ah, 0x02
    mov bh, 0x00
    mov dx, 0x0000
    int 0x10
    popa
    ret

print_string:
    pusha
.next_char:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0x00
    int 0x10
    jmp .next_char
.done:
    popa
    ret

print_newline:
    pusha
    mov al, 0x0D
    mov ah, 0x0E
    mov bh, 0x00
    int 0x10
    mov al, 0x0A
    int 0x10
    popa
    ret

; ---------------------
; Input Handling
; ---------------------
read_line:
    pusha
    mov di, command_buffer
    mov word [buffer_pos], 0

.read_loop:
    ; Wait for key
    xor ax, ax
    int 0x16            ; BIOS keyboard

    cmp al, 0x0D        ; Enter?
    je .done
    
    cmp al, 0x08        ; Backspace?
    je .backspace
    
    cmp al, 27          ; ESC?
    je .escape
    
    ; Check if printable
    cmp al, 0x20
    jb .read_loop
    cmp al, 0x7E
    ja .read_loop
    
    ; Check buffer space
    mov bx, [buffer_pos]
    cmp bx, BUFFER_SIZE-1
    jae .read_loop      ; buffer full
    
    ; Store character and echo
    mov [di+bx], al
    inc word [buffer_pos]
    mov ah, 0x0E
    mov bh, 0x00
    int 0x10
    
    jmp .read_loop

.backspace:
    mov bx, [buffer_pos]
    test bx, bx
    jz .read_loop       ; nothing to delete
    
    dec word [buffer_pos]
    
    ; Move cursor back, print space, move back again
    mov ah, 0x0E
    mov al, 0x08        ; backspace
    mov bh, 0x00
    int 0x10
    mov al, 0x20        ; space
    int 0x10
    mov al, 0x08        ; backspace
    int 0x10
    
    jmp .read_loop

.escape:
    ; Reboot
    int 0x19

.done:
    ; Null-terminate the buffer
    mov bx, [buffer_pos]
    mov byte [di+bx], 0
    call print_newline
    popa
    ret

; ---------------------
; Command Processing
; ---------------------
process_command:
    pusha
    
    ; Check if empty command
    mov al, [command_buffer]
    test al, al
    jz .done
    
    ; Check for "help" command
    mov si, command_buffer
    mov di, cmd_help
    call strcmp
    jc .cmd_help
    
    ; Check for "clear" command
    mov si, command_buffer
    mov di, cmd_clear
    call strcmp
    jc .cmd_clear
    
    ; Check for "reboot" command
    mov si, command_buffer
    mov di, cmd_reboot
    call strcmp
    jc .cmd_reboot
    
    ; Check for "time" command
    mov si, command_buffer
    mov di, cmd_time
    call strcmp
    jc .cmd_time
    
    ; Check for "mem" command
    mov si, command_buffer
    mov di, cmd_mem
    call strcmp
    jc .cmd_mem
    
    ; Check for "echo" command  
    mov si, command_buffer
    mov di, cmd_echo
    call strcmp
    jc .cmd_echo
    
    ; Check for "calc" command
    mov si, command_buffer
    mov di, cmd_calc
    call strcmp
    jc .cmd_calc
    
    ; Check for "ver" command
    mov si, command_buffer
    mov di, cmd_ver
    call strcmp
    jc .cmd_ver
    
    ; Check for "stage2" command
    mov si, command_buffer
    mov di, cmd_stage2
    call strcmp
    jc .cmd_stage2
    
    ; Unknown command
    mov si, unknown_msg
    call print_string
    jmp .done

.cmd_help:
    mov si, help_msg
    call print_string
    jmp .done

.cmd_clear:
    call clear_screen
    jmp .done

.cmd_reboot:
    mov si, reboot_msg
    call print_string
    int 0x19
    jmp .done

.cmd_time:
    ; Get system time from BIOS
    mov ah, 0x02            ; get time function
    int 0x1A                ; BIOS time service
    mov si, time_msg
    call print_string
    ; Display hours (CH)
    mov al, ch
    call print_hex_byte
    mov al, ':'
    call print_char
    ; Display minutes (CL)
    mov al, cl
    call print_hex_byte
    call print_newline
    jmp .done

.cmd_mem:
    mov si, mem_msg
    call print_string
    ; Get base memory size (in KB)
    int 0x12                ; BIOS memory size service
    call print_hex_word     ; print AX as hex
    mov si, kb_msg
    call print_string
    jmp .done

.cmd_echo:
    ; Find space after 'echo' command
    mov si, command_buffer
    call skip_to_args
    cmp byte [si], 0
    je .echo_empty
    call print_string       ; print arguments
    call print_newline
    jmp .done
.echo_empty:
    mov si, echo_empty_msg
    call print_string
    jmp .done

.cmd_calc:
    mov si, calc_msg
    call print_string
    ; Simple calculator: parse two numbers and operation
    mov si, command_buffer
    call skip_to_args
    call parse_calc
    jmp .done

.cmd_ver:
    mov si, version_msg
    call print_string
    jmp .done

.cmd_stage2:
    mov si, stage2_msg
    call print_string
    call load_stage2
    jmp .done

.done:
    popa
    ret

; ---------------------
; String Utilities
; ---------------------
; Compare strings (SI and DI), return carry flag if equal
strcmp:
    pusha
.loop:
    mov al, [si]
    mov ah, [di]
    cmp al, ah
    jne .not_equal
    test al, al
    jz .equal
    inc si
    inc di
    jmp .loop
.equal:
    popa
    stc
    ret
.not_equal:
    popa
    clc
    ret

; Print single character in AL
print_char:
    pusha
    mov ah, 0x0E
    mov bh, 0x00
    int 0x10
    popa
    ret

; Print byte in AL as hex
print_hex_byte:
    pusha
    mov bl, al
    shr al, 4
    call .print_hex_digit
    mov al, bl
    and al, 0x0F
    call .print_hex_digit
    popa
    ret
.print_hex_digit:
    add al, '0'
    cmp al, '9'
    jle .print_digit
    add al, 'A' - '0' - 10
.print_digit:
    call print_char
    ret

; Print word in AX as hex
print_hex_word:
    pusha
    xchg al, ah
    call print_hex_byte
    xchg al, ah  
    call print_hex_byte
    popa
    ret

; Skip to arguments after command
; Input: SI = command buffer
; Output: SI = start of arguments (or end of string)
skip_to_args:
    pusha
    ; Find space or end of string
.find_space:
    lodsb
    test al, al
    jz .done
    cmp al, ' '
    jne .find_space
    ; Skip multiple spaces
.skip_spaces:
    mov al, [si]
    cmp al, ' '
    jne .done
    inc si
    jmp .skip_spaces
.done:
    dec si      ; Point to start of args
    mov [temp_si], si
    popa
    mov si, [temp_si]
    ret

; Simple calculator parser
; Input: SI = argument string (e.g., "2 + 3")
parse_calc:
    pusha
    
    ; Parse first number
    call parse_number
    mov [calc_num1], al
    
    ; Skip to operator
    call skip_spaces_inline
    lodsb
    mov [calc_op], al
    
    ; Skip to second number  
    call skip_spaces_inline
    call parse_number
    mov [calc_num2], al
    
    ; Perform calculation
    mov al, [calc_num1]
    mov bl, [calc_num2]
    mov cl, [calc_op]
    
    cmp cl, '+'
    je .add
    cmp cl, '-'
    je .sub
    cmp cl, '*'
    je .mul
    jmp .error

.add:
    add al, bl
    jmp .show_result
.sub:
    sub al, bl
    jmp .show_result
.mul:
    mul bl      ; result in AL
    jmp .show_result
    
.show_result:
    mov [calc_result], al
    mov si, result_msg
    call print_string
    mov al, [calc_result]
    call print_decimal
    call print_newline
    jmp .calc_done
    
.error:
    mov si, calc_error_msg
    call print_string
    
.calc_done:
    popa
    ret

; Parse single digit number
parse_number:
    lodsb
    sub al, '0'
    cmp al, 9
    ja .error
    ret
.error:
    xor al, al
    ret

; Skip spaces inline
skip_spaces_inline:
.loop:
    cmp byte [si], ' '
    jne .done
    inc si
    jmp .loop
.done:
    ret

; Print number in AL as decimal
print_decimal:
    pusha
    xor ah, ah
    mov bl, 10
    div bl      ; AL = tens, AH = ones
    
    ; Print tens if non-zero
    test al, al
    jz .ones
    add al, '0'
    call print_char
    
.ones:
    mov al, ah
    add al, '0'
    call print_char
    popa
    ret

; Load stage 2 bootloader from disk
load_stage2:
    pusha
    
    ; Reset disk system
    mov ah, 0x00
    mov dl, 0x80        ; first hard drive (or 0x00 for floppy)
    int 0x13
    jc .load_error
    
    ; Load stage 2 from sector 2
    mov ah, 0x02        ; read sectors function
    mov al, 2           ; number of sectors to read
    mov ch, 0           ; cylinder 0
    mov cl, 2           ; sector 2 (sectors start at 1)
    mov dh, 0           ; head 0
    mov dl, 0x00        ; drive (floppy)
    mov bx, 0x8000      ; load to 0x8000
    int 0x13
    jc .load_error
    
    ; Jump to stage 2
    jmp 0x8000
    
.load_error:
    mov si, load_error_msg
    call print_string
    popa
    ret

; ---------------------
; Data
; ---------------------
banner      db "dev-os: Interactive OS", 0x0D, 0x0A
            db "Type 'help' for commands.", 0x0D, 0x0A, 0x0A, 0

prompt_str  db "os> ", 0

help_msg    db "Commands: help, clear, reboot, time, mem, echo, calc, ver, stage2", 0x0D, 0x0A, 0

unknown_msg db "Unknown command", 0x0D, 0x0A, 0

reboot_msg  db "Rebooting...", 0x0D, 0x0A, 0
time_msg    db "Time: ", 0
mem_msg     db "Mem: ", 0
kb_msg      db "KB", 0x0D, 0x0A, 0
echo_empty_msg db "(empty)", 0x0D, 0x0A, 0
calc_msg    db "= ", 0
result_msg  db "", 0
calc_error_msg db "Err", 0x0D, 0x0A, 0
version_msg db "dev-os v1.0", 0x0D, 0x0A, 0
stage2_msg  db "Loading stage 2...", 0x0D, 0x0A, 0
load_error_msg db "Load failed", 0x0D, 0x0A, 0

; Command strings
cmd_help    db "help", 0
cmd_clear   db "clear", 0
cmd_reboot  db "reboot", 0
cmd_time    db "time", 0
cmd_mem     db "mem", 0
cmd_echo    db "echo", 0
cmd_calc    db "calc", 0
cmd_ver     db "ver", 0
cmd_stage2  db "stage2", 0

; Variables
buffer_pos      dw 0
command_buffer  times BUFFER_SIZE db 0
temp_si         dw 0
calc_num1       db 0
calc_num2       db 0
calc_op         db 0
calc_result     db 0

; ---------------------
; Boot signature padding
; ---------------------
TIMES 510-($-$$) db 0
DW 0xAA55
