#!/bin/bash
# Cross-platform test script for dev-os (Linux/macOS)

set -e

echo "[test] Running dev-os tests on $(uname -s)..."

# Test 1: Build verification
echo "[test] Test 1: Build verification"
if [ ! -f "dist/boot.bin" ]; then
    echo "[test] ✗ boot.bin not found, running build..."
    ./scripts/build.sh
fi

# Test 2: Size verification  
echo "[test] Test 2: Size verification"
SIZE=$(stat -c%s dist/boot.bin 2>/dev/null || stat -f%z dist/boot.bin 2>/dev/null)
if [ "$SIZE" -eq 512 ]; then
    echo "[test] ✓ Boot sector size: $SIZE bytes"
else
    echo "[test] ✗ Boot sector size: $SIZE bytes (should be 512)"
    exit 1
fi

# Test 3: Image verification
echo "[test] Test 3: Image verification"
if [ -f "dist/os.img" ]; then
    IMG_SIZE=$(stat -c%s dist/os.img 2>/dev/null || stat -f%z dist/os.img 2>/dev/null)
    EXPECTED_SIZE=1474560  # 1.44MB
    if [ "$IMG_SIZE" -eq "$EXPECTED_SIZE" ]; then
        echo "[test] ✓ Image size: $IMG_SIZE bytes"
    else
        echo "[test] ✗ Image size: $IMG_SIZE bytes (should be $EXPECTED_SIZE)"
        exit 1
    fi
else
    echo "[test] ✗ OS image not found"
    exit 1
fi

# Test 4: Boot signature verification
echo "[test] Test 4: Boot signature verification"
# Check last 2 bytes of boot sector are 0x55, 0xAA
SIG=$(od -t x1 -N 2 -j 510 dist/boot.bin | head -1 | awk '{print $2 $3}')
if [ "$SIG" = "55aa" ]; then
    echo "[test] ✓ Boot signature verified"
else
    echo "[test] ✗ Invalid boot signature: $SIG (should be 55aa)"
    exit 1
fi

# Test 5: Source code analysis
echo "[test] Test 5: Source code analysis" 
if [ -f "src/boot.asm" ]; then
    LINES=$(wc -l < src/boot.asm)
    FUNCTIONS=$(grep -c '^[a-zA-Z_][a-zA-Z0-9_]*:' src/boot.asm || true)
    COMMANDS=$(grep -c 'cmd_.*db.*".*"' src/boot.asm || true)
    
    echo "[test]   Lines of code: $LINES"
    echo "[test]   Functions: $FUNCTIONS"  
    echo "[test]   Commands implemented: $COMMANDS"
    echo "[test] ✓ Source analysis complete"
else
    echo "[test] ✗ Source file not found"
    exit 1
fi

echo "[test] ✓ All tests passed!"
echo "[test] OS is ready for testing in QEMU"