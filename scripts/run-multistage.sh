#!/bin/bash  
# Run script for multi-stage dev-os (Linux/macOS)

set -e

echo "[run-multistage] Launching multi-stage dev-os in QEMU..."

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

# Check if image exists
if [ ! -f "dist/os_multistage.img" ]; then
    echo "[run-multistage] ✗ Multi-stage image not found. Run build-multistage.sh first."
    exit 1
fi

# Find QEMU
if ! QEMU=$(find_qemu); then
    echo "[run-multistage] ✗ QEMU not found"
    exit 1
fi

echo "[run-multistage] ✓ QEMU found: $QEMU"
echo "[run-multistage] Starting QEMU with multi-stage OS..."
echo "[run-multistage] Commands available in stage 1:"
echo "  - Basic: help, clear, reboot, time, mem, echo, calc, ver"
echo "  - stage2: Load extended features (history, tab completion, colors)"
echo "[run-multistage] Press Ctrl+Alt+G to release mouse, Ctrl+Alt+Q to quit"

$QEMU -drive format=raw,file=dist/os_multistage.img -m 16