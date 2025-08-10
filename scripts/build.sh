#!/bin/bash
# Cross-platform build script for dev-os (Linux/macOS)

set -e

echo "[build] Building dev-os on $(uname -s)..."

# Function to find NASM
find_nasm() {
    if command -v nasm &> /dev/null; then
        echo "nasm"
        return 0
    fi
    
    # Check common installation paths
    for path in /usr/bin/nasm /usr/local/bin/nasm /opt/homebrew/bin/nasm; do
        if [ -x "$path" ]; then
            echo "$path"
            return 0
        fi
    done
    
    return 1
}

# Find NASM assembler
if ! NASM=$(find_nasm); then
    echo "[build] ✗ NASM not found. Please install:"
    echo "  Ubuntu/Debian: sudo apt install nasm"
    echo "  CentOS/RHEL:   sudo yum install nasm" 
    echo "  macOS:         brew install nasm"
    exit 1
fi

echo "[build] ✓ NASM found: $NASM"

# Create dist directory
mkdir -p dist

# Build boot sector
echo "[build] Assembling src/boot.asm -> dist/boot.bin"
$NASM -f bin -o dist/boot.bin src/boot.asm

# Verify size
SIZE=$(stat -c%s dist/boot.bin 2>/dev/null || stat -f%z dist/boot.bin 2>/dev/null)
if [ "$SIZE" -ne 512 ]; then
    echo "[build] ✗ Boot sector is $SIZE bytes, should be 512"
    exit 1
fi

echo "[build] ✓ Boot sector: $SIZE bytes"

# Create floppy image
echo "[build] Creating 1.44MB image dist/os.img"
dd if=/dev/zero of=dist/os.img bs=512 count=2880 status=none
dd if=dist/boot.bin of=dist/os.img conv=notrunc status=none

echo "[build] ✓ Done. OS image created: dist/os.img"
echo "[build] Run with: ./scripts/run.sh"