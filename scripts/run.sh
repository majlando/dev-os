#!/bin/bash
# Cross-platform run script for dev-os (Linux/macOS)

set -e

echo "[run] Launching dev-os in QEMU..."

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

# Check if OS image exists
if [ ! -f "dist/os.img" ]; then
    echo "[run] ✗ OS image not found. Run build.sh first."
    exit 1
fi

# Find QEMU
if ! QEMU=$(find_qemu); then
    echo "[run] ✗ QEMU not found. Please install:"
    echo "  Ubuntu/Debian: sudo apt install qemu-system-x86"
    echo "  CentOS/RHEL:   sudo yum install qemu-system-x86"
    echo "  macOS:         brew install qemu"
    exit 1
fi

echo "[run] ✓ QEMU found: $QEMU"
echo "[run] Starting QEMU (press Ctrl+Alt+G to release mouse, Ctrl+Alt+Q to quit)..."

# Launch QEMU
$QEMU -drive format=raw,file=dist/os.img -m 16