#!/bin/bash
# Multi-stage build script for dev-os (Linux/macOS)

set -e

echo "[build-multistage] Building multi-stage dev-os on $(uname -s)..."

# Function to find NASM
find_nasm() {
    if command -v nasm &> /dev/null; then
        echo "nasm"
        return 0
    fi
    
    for path in /usr/bin/nasm /usr/local/bin/nasm /opt/homebrew/bin/nasm; do
        if [ -x "$path" ]; then
            echo "$path"
            return 0
        fi
    done
    
    return 1
}

# Find NASM
if ! NASM=$(find_nasm); then
    echo "[build-multistage] ✗ NASM not found"
    exit 1
fi

echo "[build-multistage] ✓ NASM found: $NASM"

# Create dist directory
mkdir -p dist

# Build stage 1
echo "[build-multistage] Building stage 1..."
$NASM -f bin -o dist/stage1.bin src/boot.asm

# Check stage 1 size
SIZE1=$(stat -c%s dist/stage1.bin 2>/dev/null || stat -f%z dist/stage1.bin 2>/dev/null)
if [ "$SIZE1" -ne 512 ]; then
    echo "[build-multistage] ✗ Stage 1 is $SIZE1 bytes, should be 512"
    exit 1
fi
echo "[build-multistage] ✓ Stage 1: $SIZE1 bytes"

# Build stage 2
echo "[build-multistage] Building stage 2..."
$NASM -f bin -o dist/stage2.bin src/stage2.asm

SIZE2=$(stat -c%s dist/stage2.bin 2>/dev/null || stat -f%z dist/stage2.bin 2>/dev/null)
echo "[build-multistage] ✓ Stage 2: $SIZE2 bytes"

# Create multi-stage image
echo "[build-multistage] Creating multi-stage image..."
dd if=/dev/zero of=dist/os_multistage.img bs=512 count=2880 status=none
dd if=dist/stage1.bin of=dist/os_multistage.img conv=notrunc status=none
dd if=dist/stage2.bin of=dist/os_multistage.img bs=512 seek=1 conv=notrunc status=none

echo "[build-multistage] ✓ Multi-stage OS created: dist/os_multistage.img"
echo "[build-multistage] Stage 1: $SIZE1 bytes (bootloader)"
echo "[build-multistage] Stage 2: $SIZE2 bytes (extended features)" 
echo "[build-multistage] Total size: $((SIZE1 + SIZE2)) bytes"
echo "[build-multistage] Run with: ./scripts/run-multistage.sh"