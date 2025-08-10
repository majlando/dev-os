# Enhanced Makefile for dev-os with C support

# Default target
all: build

# Build assembly-only OS
build:
	@echo "Building assembly dev-os..."
	@./scripts/build.sh

# Build C-enabled OS
build-c:
	@echo "Building C-enabled dev-os..."
	@./scripts/build-c.sh

# Build multi-stage version
multistage:
	@echo "Building multi-stage dev-os..."
	@./scripts/build-multistage.sh

# Run assembly OS
run: build
	@./scripts/run.sh

# Run C-enabled OS  
run-c: build-c
	@./scripts/run-c.sh

# Run multi-stage version
run-multistage: multistage
	@./scripts/run-multistage.sh

# Debug C-enabled OS
debug-c: build-c
	@echo "Starting C-enabled OS with debugging..."
	@qemu-system-i386 -drive format=raw,file=dist/os_c.img -m 32 -monitor stdio -no-reboot -d cpu_reset

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	@rm -rf dist/

# Test builds
test: build
	@./scripts/test.sh

test-c: build-c
	@echo "Testing C-enabled build..."
	@if [ -f dist/os_c.img ]; then echo "✓ C OS build successful"; else echo "✗ C OS build failed"; exit 1; fi

# Automated build testing
test-build:
	@echo "Running automated build tests..."
	@chmod +x scripts/test-build.sh
	@./scripts/test-build.sh

test-build-windows:
	@echo "Running automated build tests (Windows)..."
	@pwsh -File scripts/test-build.ps1

# Development cycle
dev: build test
	@echo "Development build complete"

dev-c: build-c test-c
	@echo "C development build complete"

# Show size information
size: build
	@echo "Assembly OS sizes:"
	@ls -lh dist/boot.bin dist/os.img 2>/dev/null | awk '{print $$5 " " $$9}' || echo "Build first"

size-c: build-c
	@echo "C-enabled OS sizes:"
	@ls -lh dist/boot_c.bin dist/kernel.bin dist/os_c.img 2>/dev/null | awk '{print $$5 " " $$9}' || echo "Build C version first"

# Install development dependencies
install-deps:
	@echo "Install dependencies for your platform:"
	@echo ""
	@echo "Ubuntu/Debian:"
	@echo "  sudo apt update"
	@echo "  sudo apt install nasm qemu-system-x86 gcc-multilib make"
	@echo ""
	@echo "CentOS/RHEL:"
	@echo "  sudo yum install nasm qemu-system-x86 gcc make"
	@echo ""
	@echo "macOS:"
	@echo "  brew install nasm qemu gcc make"
	@echo "  xcode-select --install"
	@echo ""
	@echo "Arch Linux:"
	@echo "  sudo pacman -S nasm qemu-system-x86 gcc make"

# Help target
help:
	@echo "dev-os Enhanced Makefile"
	@echo ""
	@echo "Assembly OS targets:"
	@echo "  build        Build assembly OS (default)"
	@echo "  run          Build and run assembly OS"
	@echo "  multistage   Build multi-stage version"
	@echo "  run-multistage Run multi-stage version"
	@echo ""
	@echo "C-enabled OS targets:"
	@echo "  build-c      Build C-enabled OS"
	@echo "  run-c        Build and run C-enabled OS"
	@echo "  debug-c      Run C OS with debugging"
	@echo "  test-c       Test C build"
	@echo ""
	@echo "Development targets:"
	@echo "  clean        Remove build artifacts"
	@echo "  test         Run assembly OS tests"
	@echo "  dev          Development build (build + test)"
	@echo "  dev-c        C development build"
	@echo "  size         Show assembly OS file sizes"
	@echo "  size-c       Show C OS file sizes"
	@echo ""
	@echo "Utility targets:"
	@echo "  install-deps Show dependency installation"
	@echo "  help         Show this help"

.PHONY: all build build-c multistage run run-c run-multistage debug-c clean test test-c dev dev-c size size-c install-deps help