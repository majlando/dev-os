# dev-os Architecture Documentation

## System Overview

dev-os is a minimal x86 real-mode operating system designed for education. It demonstrates core OS concepts while remaining simple enough to understand completely.

## Memory Layout

### Real Mode Memory Map (16-bit)

```
┌─────────────────────┬─────────────────────────────────────────┐
│ Address Range       │ Usage                                   │
├─────────────────────┼─────────────────────────────────────────┤
│ 0x0000 - 0x03FF     │ Interrupt Vector Table (IVT)           │
│ 0x0400 - 0x04FF     │ BIOS Data Area                         │
│ 0x0500 - 0x7BFF     │ Free conventional memory               │
│ 0x7C00 - 0x7DFF     │ Boot sector (our OS) - 512 bytes      │
│ 0x7E00 - 0x7FFF     │ Stack space (grows downward)          │
│ 0x8000 - 0x9FFF     │ Stage 2 loader (if used)              │
│ 0xA000 - 0xBFFF     │ Video memory                           │
│ 0xC000 - 0xFFFF     │ BIOS ROM                               │
└─────────────────────┴─────────────────────────────────────────┘
```

### Boot Sector Layout (512 bytes)

```
Offset   Size    Description
------   ----    -----------
0x000    ~470    Code and data
0x1D6    ~40     Variables and buffers  
0x1FE    2       Boot signature (0xAA55)
```

## Boot Process

### 1. BIOS Initialization

1. **Power-On Self Test (POST)**: Hardware initialization
2. **Boot Device Search**: Look for bootable devices
3. **Master Boot Record Load**: Load first 512 bytes to 0x7C00
4. **Boot Signature Check**: Verify 0xAA55 at offset 510-511
5. **Jump to Boot Code**: Execute code at 0x7C00

### 2. OS Initialization Sequence

```asm
start:
    cli                     ; 1. Disable interrupts
    xor ax, ax             ; 2. Clear registers
    mov ds, ax             ; 3. Set data segment = 0
    mov es, ax             ; 4. Set extra segment = 0  
    mov ss, ax             ; 5. Set stack segment = 0
    mov sp, 0x7C00         ; 6. Set stack below our code
    sti                    ; 7. Re-enable interrupts
    
    ; 8. Initialize video mode
    mov ah, 0x00           
    mov al, 0x03           ; 80x25 text mode
    int 0x10
    
    ; 9. Clear screen and show banner
    call clear_screen
    mov si, banner
    call print_string
    
    ; 10. Enter main command loop
    jmp main_loop
```

## Core Components

### 1. Input/Output System

#### Video Output
- **Method**: BIOS interrupt 0x10
- **Mode**: Text mode 80x25, 16 colors
- **Functions**:
  - `0x0E`: Teletype output (character in AL)
  - `0x06`: Scroll window up/clear screen
  - `0x02`: Set cursor position

#### Keyboard Input  
- **Method**: BIOS interrupt 0x16
- **Functions**:
  - `0x00`: Wait for keystroke (blocking)
  - `0x01`: Check for keystroke (non-blocking)
- **Returns**: AL = ASCII code, AH = scan code

#### System Services
- **Time**: BIOS interrupt 0x1A
- **Memory**: BIOS interrupt 0x12
- **Disk**: BIOS interrupt 0x13

### 2. Command Processing System

#### Command Flow
```
User Input → Buffer → Parse → Match → Execute → Output
```

#### Command Structure
```asm
process_command:
    ; 1. Check for empty command
    ; 2. Try each known command via strcmp
    ; 3. Execute matching command handler
    ; 4. Show "unknown command" if no match
```

#### String Comparison Algorithm
```asm
strcmp:
    ; Compare character by character
    ; Return carry flag set if strings match
    ; Used for command recognition
```

### 3. Memory Management

#### Stack Usage
- **Location**: Below boot sector (0x7C00)
- **Growth**: Downward (toward lower addresses)
- **Size**: ~31KB available (0x0500-0x7BFF)
- **Usage**: Function calls, local variables

#### Data Storage
- **Command Buffer**: 64 bytes for user input
- **String Literals**: Command names, help text, messages
- **Variables**: Buffer position, calculation results

## Multi-Stage Architecture

### Stage 1 (Boot Sector - 512 bytes)

**Responsibilities**:
- System initialization
- Basic command set
- Stage 2 loader
- Emergency functions (reboot)

**Size Constraints**:
- Must fit exactly 512 bytes
- Includes 2-byte boot signature
- ~470 bytes available for code/data

### Stage 2 (Extended Loader - Unlimited)

**Responsibilities**:
- Extended command set
- Command history
- Tab completion
- Color output
- File system operations

**Loading Process**:
1. Stage 1 receives "stage2" command
2. Uses BIOS interrupt 0x13 to read additional sectors
3. Loads Stage 2 code to 0x8000
4. Transfers control to Stage 2

## Command System Architecture

### Command Registration

```asm
; Command strings for matching
cmd_help    db "help", 0
cmd_clear   db "clear", 0
cmd_reboot  db "reboot", 0
; ... more commands

; Command processing logic
check_commands:
    mov si, command_buffer
    mov di, cmd_help
    call strcmp
    jc .cmd_help
    ; ... check other commands
```

### Built-in Commands

#### Core Commands
- **help**: Display available commands
- **clear**: Clear screen using BIOS scroll function  
- **reboot**: System restart via BIOS interrupt 0x19

#### Information Commands
- **time**: Display system time from BIOS RTC
- **mem**: Show base memory size
- **ver**: Display OS version information

#### Utility Commands
- **echo**: Display command arguments
- **calc**: Simple arithmetic calculator
- **stage2**: Load extended features (multi-stage)

### Command Argument Parsing

```asm
skip_to_args:
    ; Find space after command name
    ; Skip multiple spaces
    ; Return pointer to first argument
```

## Calculator Implementation

### Expression Parsing
- **Format**: "number operator number" (e.g., "2 + 3")
- **Operators**: +, -, * (division requires more code)
- **Numbers**: Single digits (0-9) for space efficiency

### Calculation Process
```asm
parse_calc:
    call parse_number      ; Get first operand
    call skip_spaces       ; Skip to operator
    lodsb                  ; Get operator character
    call skip_spaces       ; Skip to second operand
    call parse_number      ; Get second operand
    call perform_operation ; Calculate result
    call display_result    ; Show answer
```

## Error Handling

### Size Overflow Protection
- Build process checks final size ≤ 512 bytes
- Assembly fails if code exceeds boot sector limit
- Automated size verification in build scripts

### Runtime Error Handling
- **Invalid Commands**: "Unknown command" message
- **Calculator Errors**: "Error" message for invalid syntax
- **Disk Load Failures**: Error message if Stage 2 load fails

### Recovery Mechanisms
- **ESC Key**: Emergency reboot from any state
- **Buffer Overflow**: Input ignored when buffer full
- **Invalid Input**: Non-printable characters filtered

## Performance Characteristics

### Boot Time
- **BIOS to OS**: ~2-3 seconds (QEMU)
- **Stage 1 Init**: <100ms
- **Stage 2 Load**: ~500ms (disk I/O dependent)

### Memory Usage
- **Code Size**: ~470 bytes (Stage 1)
- **Runtime Memory**: <1KB total
- **Stack Usage**: Minimal (no recursion)

### Execution Speed
- **Command Processing**: Near-instantaneous
- **Screen Operations**: Limited by BIOS call speed
- **Calculations**: Single-cycle operations

## Extensibility Points

### Adding New Commands
1. Add command string to data section
2. Add comparison in command processing loop
3. Implement command handler function
4. Update help message

### Stage 2 Extensions
1. Implement in `stage2.asm`
2. Add to multi-stage build process
3. Access via "stage2" command from Stage 1

### Hardware Integration
- **Additional Interrupts**: Timer, disk, network
- **Direct Hardware Access**: Port I/O, memory mapping
- **Custom Drivers**: Keyboard, video, storage

## Security Considerations

### Limitations
- **No Memory Protection**: Real mode allows direct memory access
- **No User/Kernel Separation**: All code runs with full privileges  
- **No Input Validation**: Minimal bounds checking
- **Educational Focus**: Security not a primary concern

### Potential Enhancements
- Input sanitization
- Buffer overflow protection
- Command access controls
- Memory region protection (if moving to protected mode)

## Debugging and Development

### Development Tools
- **Size Verification**: `verify-size.ps1`
- **Code Analysis**: `analyze.ps1`  
- **Testing**: `test-commands.ps1`
- **Build Automation**: `dev.ps1`

### QEMU Integration
- **Fast Boot**: No real hardware delays
- **Debugging**: Monitor console, interrupt tracing
- **Disk Emulation**: Floppy/hard disk simulation
- **Networking**: Optional network stack testing

### Common Development Issues
1. **Size Overflows**: Most common problem
2. **Uninitialized Registers**: Causes crashes
3. **Stack Corruption**: From deep call chains
4. **String Termination**: Missing null terminators
5. **Segment Assumptions**: Real mode segment arithmetic

This architecture provides a solid foundation for understanding operating system fundamentals while maintaining simplicity for educational purposes.