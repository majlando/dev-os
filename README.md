# dev-os: Educational Operating System

A comprehensive, educational operating system written in C and x86 Assembly, designed to demonstrate fundamental OS concepts while providing practical functionality.

\![License](https://img.shields.io/badge/license-MIT-blue.svg)
\![Platform](https://img.shields.io/badge/platform-x86-brightgreen.svg)
\![Build](https://img.shields.io/badge/build-passing-brightgreen.svg)

## 🚀 Features

### **Core System**
- **Real Disk I/O**: ATA/IDE driver with actual hardware support
- **FAT32 Filesystem**: Real filesystem operations (read/write/directory navigation)
- **Memory Management**: Dynamic allocation with malloc/free implementation
- **Protected Mode**: 32-bit protected mode with proper memory segmentation
- **Multi-stage Bootloader**: Assembly bootloader transitioning to C kernel

### **User Interface**
- **Enhanced Shell**: Advanced command-line with history, tab completion, and pipes
- **File Utilities**: Complete set of Unix-like commands (ls, cat, cp, mv, rm, nano)
- **Text Editor**: Full-featured nano-like editor with syntax highlighting
- **GUI Framework**: Basic windowing system with mouse support
- **Network Tools**: Ping utility and network interface management

### **Development & Debugging**
- **Error Handling**: Comprehensive error reporting with user-friendly messages
- **Logging System**: Multi-level logging with colored output
- **Input Validation**: Security-focused input sanitization and bounds checking
- **Automated Testing**: Build validation and regression testing
- **Cross-platform Build**: Windows PowerShell and Linux/macOS Bash scripts

## 🛠️ Getting Started

### **Prerequisites**

#### **Windows**
```powershell
# Install via winget (recommended)
winget install nasm
winget install tdm-gcc.tdm-gcc
```

#### **Linux/macOS**
```bash
# Ubuntu/Debian
sudo apt update
sudo apt install nasm gcc-multilib qemu-system-x86 make

# macOS with Homebrew
brew install nasm gcc qemu make
xcode-select --install
```

### **Building the OS**

```bash
# Clone the repository
git clone https://github.com/majlando/dev-os.git
cd dev-os

# Build and run (Linux/macOS)
make run-c

# Build and run (Windows)
pwsh -File scripts/build-c.ps1
```

## 📚 Usage

### **Shell Commands**
```bash
ls [-l]              # List directory contents
cd <directory>       # Change directory  
pwd                  # Print working directory
cat <file>           # Display file contents
nano <filename>      # Open text editor
ps                   # Show processes
df                   # Display disk space
ping <host>         # Test network connectivity
gui                 # Enter graphical mode
```

## 📖 Educational Value

This OS demonstrates:
- **Boot Process**: From BIOS to protected mode kernel
- **Memory Management**: Dynamic allocation and segmentation
- **File Systems**: FAT32 structure and operations
- **Hardware Interface**: Direct hardware programming
- **System Architecture**: Layered design and modularity

Perfect for Computer Science students and systems programming enthusiasts\!

## 🤝 Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes with proper testing
4. Submit a Pull Request

## 📄 License

MIT License - see LICENSE file for details.

---

**dev-os** - Educational Operating System for Learning and Exploration
