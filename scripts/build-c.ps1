# Build script for C-enabled dev-os
# Compiles C kernel and creates bootable image

. "$PSScriptRoot\common.ps1"

Write-Host "[build-c] Building C-enabled dev-os..." -ForegroundColor Cyan

# Check for required tools
$nasm = Find-Nasm
if (-not $nasm) {
    Write-Host "[build-c] ✗ NASM not found. Run setup.ps1 first." -ForegroundColor Red
    exit 1
}

# Check for GCC cross-compiler
$gcc = $null
$gcc_candidates = @("i686-elf-gcc", "gcc")
foreach ($candidate in $gcc_candidates) {
    $cmd = Get-Command $candidate -ErrorAction SilentlyContinue
    if ($cmd) {
        $gcc = $cmd.Source
        break
    }
}

if (-not $gcc) {
    Write-Host "[build-c] ✗ GCC not found. Installing..." -ForegroundColor Yellow
    
    # Try to install GCC via package managers
    $winget = Get-Command winget -ErrorAction SilentlyContinue
    if ($winget) {
        Write-Host "[build-c] Installing GCC via winget..." -ForegroundColor Yellow
        & winget install --id=TDM-GCC.TDM-GCC -e --silent --accept-source-agreements --accept-package-agreements
    } else {
        Write-Host "[build-c] Please install GCC manually:" -ForegroundColor Red
        Write-Host "  1. Install TDM-GCC from https://jmeubank.github.io/tdm-gcc/" -ForegroundColor White
        Write-Host "  2. Or install MinGW-w64" -ForegroundColor White
        Write-Host "  3. Ensure gcc.exe is in PATH" -ForegroundColor White
        exit 1
    }
}

Write-Host "[build-c] ✓ Tools found" -ForegroundColor Green

Ensure-DistDir

# Compile C kernel
Write-Host "[build-c] Compiling C kernel..." -ForegroundColor Yellow

$c_sources = @(
    "src\kernel.c",
    "src\shell.c",
    "src\filesystem.c",
    "src\fat32.c",
    "src\ata.c",
    "src\directory.c",
    "src\file_utils.c",
    "src\nano.c",
    "src\network.c",
    "src\gui.c",
    "src\validation.c",
    "src\errors.c",
    "src\disk_space.c",
    "src\logger.c",
    "src\terminal.c", 
    "src\memory.c",
    "src\stdlib.c",
    "src\io.c",
    "src\keyboard.c"
)

$c_flags = @(
    "-std=c99",
    "-ffreestanding",
    "-nostdlib",
    "-nostartfiles", 
    "-nodefaultlibs",
    "-fno-builtin",
    "-fno-stack-protector",
    "-m32",
    "-O2",
    "-Wall",
    "-Wextra",
    "-c"
)

$object_files = @()

foreach ($source in $c_sources) {
    $basename = [System.IO.Path]::GetFileNameWithoutExtension($source)
    $object = "dist\$basename.o"
    $object_files += $object
    
    Write-Host "[build-c]   Compiling $source -> $object" -ForegroundColor Gray
    $compile_args = @($c_flags) + @("-o", $object, $source)
    & $gcc @compile_args
    
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[build-c] ✗ Compilation failed for $source" -ForegroundColor Red
        exit 1
    }
}

# Link kernel
Write-Host "[build-c] Linking kernel..." -ForegroundColor Yellow

$link_flags = @(
    "-m32",
    "-nostdlib",
    "-nostartfiles",
    "-nodefaultlibs", 
    "-Wl,--nmagic",
    "-Wl,--script=src\linker.ld",
    "-o", "dist\kernel.bin"
)

$link_args = @($link_flags) + $object_files
& $gcc @link_args

if ($LASTEXITCODE -ne 0) {
    Write-Host "[build-c] ✗ Linking failed" -ForegroundColor Red
    exit 1
}

# Build bootloader
Write-Host "[build-c] Building bootloader..." -ForegroundColor Yellow
& $nasm -f bin -o "dist\boot_c.bin" "src\boot_c.asm"

if ($LASTEXITCODE -ne 0) {
    Write-Host "[build-c] ✗ Bootloader assembly failed" -ForegroundColor Red
    exit 1
}

# Check bootloader size
$boot_size = (Get-Item "dist\boot_c.bin").Length
if ($boot_size -ne 512) {
    Write-Host "[build-c] ✗ Bootloader is $boot_size bytes, should be 512" -ForegroundColor Red
    exit 1
}

Write-Host "[build-c] ✓ Bootloader: $boot_size bytes" -ForegroundColor Green

# Check kernel size
$kernel_size = (Get-Item "dist\kernel.bin").Length
Write-Host "[build-c] ✓ Kernel: $kernel_size bytes" -ForegroundColor Green

# Create bootable image
Write-Host "[build-c] Creating bootable image..." -ForegroundColor Yellow

$image_size = 1474560  # 1.44MB floppy
$image = New-Object byte[] $image_size

# Read bootloader and kernel
$boot_data = [System.IO.File]::ReadAllBytes("dist\boot_c.bin")
$kernel_data = [System.IO.File]::ReadAllBytes("dist\kernel.bin")

# Write bootloader to sector 1
[Array]::Copy($boot_data, 0, $image, 0, 512)

# Write kernel starting at sector 2
$kernel_offset = 512
[Array]::Copy($kernel_data, 0, $image, $kernel_offset, $kernel_data.Length)

# Write image
[System.IO.File]::WriteAllBytes("dist\os_c.img", $image)

Write-Host "[build-c] ✓ C-enabled OS created: dist\os_c.img" -ForegroundColor Green
Write-Host "[build-c] Bootloader: $boot_size bytes" -ForegroundColor Cyan
Write-Host "[build-c] C Kernel: $kernel_size bytes" -ForegroundColor Cyan
Write-Host "[build-c] Total: $($boot_size + $kernel_size) bytes" -ForegroundColor Cyan
Write-Host "[build-c] Run with: pwsh -File scripts\run-c.ps1" -ForegroundColor White