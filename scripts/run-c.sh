#!/bin/bash
# Run script for C-enabled dev-os (Linux/macOS)

set -e

echo "[run-c] Launching C-enabled dev-os in QEMU..."

# Function to find QEMU
find_qemu() {
    for cmd in qemu-system-i386 qemu-system-x86_64; do
        if command -v "$cmd" &> /dev/null; then
            echo "$cmd"
            return 0
        fi
    done
    return 1
}

# Check if C image exists
if [ ! -f "dist/os_c.img" ]; then
    echo "[run-c] ✗ C OS image not found. Run build-c.sh first."
    exit 1
fi

# Find QEMU
if ! QEMU=$(find_qemu); then
    echo "[run-c] ✗ QEMU not found. Please install:"
    echo "  Ubuntu/Debian: sudo apt install qemu-system-x86"
    echo "  macOS: brew install qemu"
    exit 1
fi

echo "[run-c] ✓ QEMU found: $QEMU"
echo "[run-c] Starting C-enabled OS..."
echo "[run-c] Features:"
echo "  - 32-bit protected mode"
echo "  - C kernel with modern OS services"
echo "  - Dynamic memory allocation"
echo "  - Enhanced command set"
echo "  - CPU identification and system info"
echo "[run-c] Commands: help, clear, malloc, calc, cpuid, meminfo, reboot"
echo "[run-c] Press Ctrl+Alt+G to release mouse, Ctrl+Alt+Q to quit"

$QEMU -drive format=raw,file=dist/os_c.img -m 32