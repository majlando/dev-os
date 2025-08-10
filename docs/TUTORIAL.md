# dev-os Tutorial: Building an Operating System from Scratch

## Introduction

Welcome to dev-os! This tutorial will guide you through understanding and extending a minimal operating system that boots in just 512 bytes.

## What is dev-os?

dev-os is an educational operating system project that demonstrates:
- **Boot process**: How a computer starts up
- **Assembly programming**: Low-level system programming
- **Hardware interaction**: Direct communication with BIOS/hardware
- **Command-line interfaces**: Building interactive systems
- **Memory management**: Working within severe constraints

## Architecture Overview

### Single-Stage vs Multi-Stage

**Single-Stage (512 bytes)**:
```
┌─────────────────────────────────────┐
│ Boot Sector (512 bytes)             │
├─────────────────────────────────────┤
│ • BIOS loads this at 0x7C00         │
│ • Contains entire OS functionality  │
│ • Basic commands: help, clear, etc. │
│ • Severe space constraints          │
└─────────────────────────────────────┘
```

**Multi-Stage (Unlimited)**:
```
┌─────────────────┐    ┌──────────────────────────┐
│ Stage 1         │───▶│ Stage 2                  │
│ (512 bytes)     │    │ (Multiple sectors)       │
├─────────────────┤    ├──────────────────────────┤
│ • Boot loader   │    │ • Extended features      │
│ • Basic setup   │    │ • Command history        │
│ • Load stage 2  │    │ • Tab completion         │
│ • Core commands │    │ • Advanced commands      │
└─────────────────┘    └──────────────────────────┘
```

## Getting Started

### 1. Setup Development Environment

```powershell
# Install required tools
pwsh -File scripts\setup.ps1

# Verify installation
pwsh -File scripts\verify.ps1
```

### 2. Build and Run

```powershell
# Single-stage OS
pwsh -File scripts\build.ps1
pwsh -File scripts\run.ps1

# Multi-stage OS (extended features)
pwsh -File scripts\build-multistage.ps1
pwsh -File scripts\run-multistage.ps1

# Development workflow
pwsh -File scripts\dev.ps1 dev    # Build + test + size check
```

### 3. Explore Commands

In the running OS, try these commands:

**Basic Commands**:
- `help` - Show available commands
- `clear` - Clear the screen
- `reboot` - Restart the system
- `ver` - Show version information

**System Information**:
- `time` - Display current time
- `mem` - Show available memory
- `echo [text]` - Echo text back

**Advanced Features**:
- `calc 2 + 3` - Simple calculator
- `stage2` - Load extended features (multi-stage only)

## Understanding the Code

### Boot Process Flow

1. **BIOS Power-On**:
   ```asm
   ; BIOS loads our code to 0x7C00
   ORG 0x7C00
   ```

2. **System Initialization**:
   ```asm
   cli                  ; Disable interrupts
   xor ax, ax          ; Clear registers
   mov ds, ax          ; Set data segment
   mov es, ax          ; Set extra segment  
   mov ss, ax          ; Set stack segment
   mov sp, 0x7C00      ; Set stack pointer
   sti                 ; Enable interrupts
   ```

3. **Video Setup**:
   ```asm
   mov ah, 0x00        ; Set video mode function
   mov al, 0x03        ; 80x25 text mode
   int 0x10            ; Call BIOS video service
   ```

4. **Main Loop**:
   ```asm
   main_loop:
       ; Display prompt
       ; Read user input
       ; Process command
       jmp main_loop   ; Repeat forever
   ```

### Key Programming Concepts

#### 1. BIOS Interrupts

BIOS provides services via software interrupts:

```asm
; Keyboard input
mov ah, 0x00        ; Wait for keystroke
int 0x16            ; BIOS keyboard service
; Returns: AL = ASCII, AH = scan code

; Video output  
mov ah, 0x0E        ; Teletype function
mov al, 'H'         ; Character to display
int 0x10            ; BIOS video service

; System time
mov ah, 0x02        ; Get time
int 0x1A            ; BIOS time service
; Returns: CH=hours, CL=minutes, etc.
```

#### 2. String Processing

```asm
; Print null-terminated string
print_string:
    lodsb           ; Load byte from [SI] into AL
    test al, al     ; Check for null terminator
    jz .done        ; Jump if zero
    mov ah, 0x0E    ; Teletype function
    int 0x10        ; Display character
    jmp print_string
.done:
    ret
```

#### 3. Command Parsing

```asm
; Compare strings for command matching
strcmp:
    mov al, [si]    ; Get char from first string
    mov ah, [di]    ; Get char from second string  
    cmp al, ah      ; Compare characters
    jne .not_equal  ; Jump if different
    test al, al     ; Check for end of string
    jz .equal       ; Jump if both ended
    inc si          ; Next character
    inc di
    jmp strcmp      ; Continue comparison
```

#### 4. Number Processing

```asm
; Print number in AL as decimal
print_decimal:
    xor ah, ah      ; Clear upper byte
    mov bl, 10      ; Divisor
    div bl          ; AL = tens, AH = ones
    
    ; Print tens digit if non-zero
    test al, al
    jz .ones
    add al, '0'
    call print_char
    
.ones:
    mov al, ah      ; Get ones digit
    add al, '0'     ; Convert to ASCII
    call print_char
    ret
```

## Size Optimization Techniques

### 1. Efficient Instructions

**Instead of**:
```asm
mov ax, 0
```

**Use**:
```asm
xor ax, ax          ; Shorter and faster
```

### 2. Reuse Code

**Instead of**:
```asm
mov ah, 0x0E
mov al, 0x0D
int 0x10
mov ah, 0x0E  
mov al, 0x0A
int 0x10
```

**Use**:
```asm
call print_newline  ; Shared function
```

### 3. Compact Data

**Instead of**:
```asm
help_msg db \"Available commands: help, clear, reboot\", 0x0D, 0x0A, 0
```

**Use**:
```asm
help_msg db \"Commands: help, clear, reboot\", 0x0D, 0x0A, 0
```

## Extending the OS

### Adding New Commands

1. **Add command string**:
   ```asm
   cmd_mycommand db \"mycommand\", 0
   ```

2. **Add to command processing**:
   ```asm
   mov si, command_buffer
   mov di, cmd_mycommand
   call strcmp
   jc .cmd_mycommand
   ```

3. **Implement command handler**:
   ```asm
   .cmd_mycommand:
       mov si, mycommand_msg
       call print_string
       jmp .done
   ```

4. **Add help text**:
   ```asm
   help_msg db \"Commands: help, clear, reboot, mycommand\", 0x0D, 0x0A, 0
   ```

### Multi-Stage Development

For complex features that don't fit in 512 bytes:

1. **Stage 1** handles basic boot and core commands
2. **Stage 2** loaded on demand with extended features:
   - Command history
   - Tab completion  
   - File system operations
   - Advanced utilities

## Debugging Tips

### 1. Size Checking
```powershell
pwsh -File scripts\verify-size.ps1
```

### 2. Code Analysis
```powershell  
pwsh -File scripts\analyze.ps1
```

### 3. Testing
```powershell
pwsh -File scripts\test-commands.ps1
```

### 4. QEMU Debugging

Add to QEMU command line:
```
-monitor stdio          # Access QEMU monitor
-d int                  # Debug interrupts
-no-reboot             # Stop on reboot instead of restarting
```

## Common Pitfalls

1. **Exceeding 512 bytes**: Always check size with verify-size.ps1
2. **Uninitialized segments**: Always set DS, ES, SS properly
3. **Stack overflow**: Be careful with recursive calls
4. **Interrupt handling**: Save/restore registers in interrupt handlers
5. **String termination**: Always null-terminate strings

## Advanced Topics

### Custom Interrupts
```asm
; Install custom keyboard handler
cli
mov word [0x24], my_keyboard_handler
mov word [0x26], 0x0000
sti
```

### Direct Memory Access
```asm
; Write directly to video memory
mov ax, 0xB800      ; Text video memory segment
mov es, ax
mov di, 0           ; Offset 0
mov ax, 0x0741      ; 'A' with white on black attribute
stosw               ; Store word to video memory
```

### Disk Operations
```asm
; Read sectors from disk
mov ah, 0x02        ; Read function
mov al, 1           ; Number of sectors
mov ch, 0           ; Cylinder 0
mov cl, 2           ; Sector 2
mov dh, 0           ; Head 0  
mov dl, 0x00        ; Drive 0 (floppy)
mov bx, 0x8000      ; Buffer address
int 0x13            ; BIOS disk service
```

## Next Steps

1. **Experiment**: Modify existing commands
2. **Add features**: Implement new functionality
3. **Optimize**: Make code smaller and faster
4. **Learn**: Study real operating systems
5. **Contribute**: Share your improvements

## Resources

- **BIOS Interrupt Reference**: [ctyme.com/intr](http://www.ctyme.com/intr/int.htm)
- **x86 Assembly Guide**: [cs.lmu.edu/~ray/notes/x86assembly](https://cs.lmu.edu/~ray/notes/x86assembly/)
- **OSDev Wiki**: [wiki.osdev.org](https://wiki.osdev.org/)
- **NASM Documentation**: [nasm.us/docs.php](https://www.nasm.us/docs.php)

Happy operating system development! 🚀