#!/bin/bash
# Automated build testing for dev-os
# Tests compilation, file sizes, and basic functionality

set -e

echo "[test-build] Starting automated build tests..."

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Test results
TESTS_PASSED=0
TESTS_FAILED=0

# Function to run a test
run_test() {
    local test_name="$1"
    local test_command="$2"
    
    echo -e "${YELLOW}[TEST]${NC} $test_name"
    
    if eval "$test_command"; then
        echo -e "${GREEN}[PASS]${NC} $test_name"
        ((TESTS_PASSED++))
        return 0
    else
        echo -e "${RED}[FAIL]${NC} $test_name"
        ((TESTS_FAILED++))
        return 1
    fi
}

# Test 1: Clean build from scratch
run_test "Clean build" "make clean && make build-c"

# Test 2: Check if all required files were created
run_test "Boot sector created" "test -f dist/boot_c.bin"
run_test "Kernel binary created" "test -f dist/kernel.bin"
run_test "OS image created" "test -f dist/os_c.img"

# Test 3: Verify file sizes
run_test "Boot sector size (512 bytes)" "test $(stat -c%s dist/boot_c.bin 2>/dev/null || stat -f%z dist/boot_c.bin) -eq 512"
run_test "Kernel size reasonable" "test $(stat -c%s dist/kernel.bin 2>/dev/null || stat -f%z dist/kernel.bin) -gt 1024"
run_test "OS image size reasonable" "test $(stat -c%s dist/os_c.img 2>/dev/null || stat -f%z dist/os_c.img) -gt 10240"

# Test 4: Check for common issues
run_test "No object files left in src/" "! find src/ -name '*.o' | grep -q ."
run_test "All source files compile" "make build-c 2>&1 | grep -v 'warning:' | ! grep -q 'error:'"

# Test 5: Verify critical components exist in kernel
if [ -f dist/kernel.bin ]; then
    # Check for key function names in the binary (basic smoke test)
    run_test "Kernel contains filesystem functions" "strings dist/kernel.bin | grep -q 'filesystem'"
    run_test "Kernel contains shell functions" "strings dist/kernel.bin | grep -q 'shell'"
    run_test "Kernel contains memory functions" "strings dist/kernel.bin | grep -q 'malloc'"
fi

# Test 6: Build reproducibility
echo "[test-build] Testing build reproducibility..."
HASH1=$(md5sum dist/kernel.bin 2>/dev/null | cut -d' ' -f1 || md5 dist/kernel.bin | cut -d' ' -f4)
make clean && make build-c >/dev/null 2>&1
HASH2=$(md5sum dist/kernel.bin 2>/dev/null | cut -d' ' -f1 || md5 dist/kernel.bin | cut -d' ' -f4)
run_test "Build is reproducible" "test '$HASH1' = '$HASH2'"

# Test 7: Cross-platform build test
if command -v docker >/dev/null 2>&1; then
    echo "[test-build] Testing cross-platform compatibility..."
    # This would test building in different environments
    # run_test "Docker build test" "docker run --rm -v $(pwd):/workspace ubuntu:20.04 /bin/bash -c 'cd /workspace && apt-get update && apt-get install -y nasm gcc make && make build-c'"
else
    echo "[test-build] Skipping cross-platform test (Docker not available)"
fi

# Summary
echo ""
echo "[test-build] ====== BUILD TEST RESULTS ======"
echo -e "${GREEN}Tests passed: $TESTS_PASSED${NC}"
echo -e "${RED}Tests failed: $TESTS_FAILED${NC}"

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "${GREEN}[SUCCESS] All build tests passed!${NC}"
    exit 0
else
    echo -e "${RED}[FAILURE] Some build tests failed!${NC}"
    exit 1
fi