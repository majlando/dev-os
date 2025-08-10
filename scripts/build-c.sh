#!/bin/bash
# Build script for C-enabled dev-os (Linux/macOS)

set -e

echo "[build-c] Building C-enabled dev-os on $(uname -s)..."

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

# Function to find GCC
find_gcc() {
    # Prefer cross-compiler for i686
    for gcc in i686-elf-gcc i386-elf-gcc gcc; do
        if command -v "$gcc" &> /dev/null; then
            echo "$gcc"
            return 0
        fi
    done
    return 1
}

# Find required tools
if ! NASM=$(find_nasm); then
    echo "[build-c] ✗ NASM not found. Please install:"
    echo "  Ubuntu/Debian: sudo apt install nasm"
    echo "  macOS: brew install nasm"
    exit 1
fi

if ! GCC=$(find_gcc); then
    echo "[build-c] ✗ GCC not found. Please install:"
    echo "  Ubuntu/Debian: sudo apt install gcc-multilib"
    echo "  macOS: xcode-select --install"
    exit 1
fi

echo "[build-c] ✓ Tools found: NASM=$NASM, GCC=$GCC"

# Create dist directory
mkdir -p dist

# Compile C sources
echo "[build-c] Compiling C kernel..."

C_SOURCES=(
    "src/kernel.c"
    "src/shell.c"
    "src/filesystem.c"
    "src/fat32.c"
    "src/ata.c"
    "src/directory.c"
    "src/file_utils.c"
    "src/nano.c"
    "src/network.c"
    "src/gui.c"
    "src/validation.c"
    "src/errors.c"
    "src/disk_space.c"
    "src/logger.c"
    "src/terminal.c"
    "src/memory.c"
    "src/stdlib.c"
    "src/io.c"
    "src/keyboard.c"
)

C_FLAGS=(
    "-std=c99"
    "-ffreestanding"
    "-nostdlib"
    "-nostartfiles"
    "-nodefaultlibs"
    "-fno-builtin"
    "-fno-stack-protector"
    "-m32"
    "-O2"
    "-Wall"
    "-Wextra"
    "-c"
)

OBJECT_FILES=()

for source in "${C_SOURCES[@]}"; do
    basename=$(basename "$source" .c)
    object="dist/${basename}.o"
    OBJECT_FILES+=("$object")
    
    echo "[build-c]   Compiling $source -> $object"
    $GCC "${C_FLAGS[@]}" -o "$object" "$source"
done

# Link kernel
echo "[build-c] Linking kernel..."
$GCC -m32 -nostdlib -nostartfiles -nodefaultlibs \
     -Wl,--nmagic -Wl,--script=src/linker.ld \
     -o dist/kernel.bin "${OBJECT_FILES[@]}"

# Build bootloader
echo "[build-c] Building bootloader..."
$NASM -f bin -o dist/boot_c.bin src/boot_c.asm

# Check sizes
BOOT_SIZE=$(stat -c%s dist/boot_c.bin 2>/dev/null || stat -f%z dist/boot_c.bin 2>/dev/null)
KERNEL_SIZE=$(stat -c%s dist/kernel.bin 2>/dev/null || stat -f%z dist/kernel.bin 2>/dev/null)

if [ "$BOOT_SIZE" -ne 512 ]; then
    echo "[build-c] ✗ Bootloader is $BOOT_SIZE bytes, should be 512"
    exit 1
fi

echo "[build-c] ✓ Bootloader: $BOOT_SIZE bytes"
echo "[build-c] ✓ Kernel: $KERNEL_SIZE bytes"

# Create bootable image
echo "[build-c] Creating bootable image..."
dd if=/dev/zero of=dist/os_c.img bs=512 count=2880 status=none
dd if=dist/boot_c.bin of=dist/os_c.img conv=notrunc status=none
dd if=dist/kernel.bin of=dist/os_c.img bs=512 seek=1 conv=notrunc status=none

echo "[build-c] ✓ C-enabled OS created: dist/os_c.img"
echo "[build-c] Bootloader: $BOOT_SIZE bytes"
echo "[build-c] C Kernel: $KERNEL_SIZE bytes"
echo "[build-c] Total: $((BOOT_SIZE + KERNEL_SIZE)) bytes"
echo "[build-c] Run with: ./scripts/run-c.sh"