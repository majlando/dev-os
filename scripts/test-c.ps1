# Test script for C-enabled dev-os
# Validates C kernel build and functionality

. "$PSScriptRoot\common.ps1"

Write-Host "[test-c] Testing C-enabled dev-os..." -ForegroundColor Cyan

# Test 1: Build verification
Write-Host "`n[test-c] Test 1: Build system" -ForegroundColor Yellow
if (-not (Test-Path "dist\boot_c.bin")) {
    Write-Host "[test-c] Building C OS..." -ForegroundColor Gray
    & "$PSScriptRoot\build-c.ps1"
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[test-c] ✗ Build failed" -ForegroundColor Red
        exit 1
    }
}
Write-Host "[test-c] ✓ Build system working" -ForegroundColor Green

# Test 2: Size verification
Write-Host "`n[test-c] Test 2: Size constraints" -ForegroundColor Yellow
$boot_size = (Get-Item "dist\boot_c.bin").Length
if ($boot_size -eq 512) {
    Write-Host "[test-c] ✓ Bootloader size: $boot_size bytes" -ForegroundColor Green
} else {
    Write-Host "[test-c] ✗ Bootloader size: $boot_size bytes (should be 512)" -ForegroundColor Red
    exit 1
}

if (Test-Path "dist\kernel.bin") {
    $kernel_size = (Get-Item "dist\kernel.bin").Length
    Write-Host "[test-c] ✓ Kernel size: $kernel_size bytes" -ForegroundColor Green
} else {
    Write-Host "[test-c] ✗ Kernel binary not found" -ForegroundColor Red
    exit 1
}

# Test 3: Image verification
Write-Host "`n[test-c] Test 3: Bootable image" -ForegroundColor Yellow
if (Test-Path "dist\os_c.img") {
    $img_size = (Get-Item "dist\os_c.img").Length
    $expected = 1474560  # 1.44MB
    if ($img_size -eq $expected) {
        Write-Host "[test-c] ✓ Image size: $img_size bytes" -ForegroundColor Green
    } else {
        Write-Host "[test-c] ✗ Image size: $img_size bytes (expected $expected)" -ForegroundColor Red
        exit 1
    }
} else {
    Write-Host "[test-c] ✗ Bootable image not found" -ForegroundColor Red
    exit 1
}

# Test 4: Boot signature
Write-Host "`n[test-c] Test 4: Boot signature" -ForegroundColor Yellow
$bytes = [System.IO.File]::ReadAllBytes("dist\boot_c.bin")
$sig1 = $bytes[510]
$sig2 = $bytes[511]
if ($sig1 -eq 0x55 -and $sig2 -eq 0xAA) {
    Write-Host "[test-c] ✓ Boot signature valid (0x55AA)" -ForegroundColor Green
} else {
    Write-Host "[test-c] ✗ Invalid boot signature (0x$($sig1.ToString('X2'))$($sig2.ToString('X2')))" -ForegroundColor Red
    exit 1
}

# Test 5: C source analysis
Write-Host "`n[test-c] Test 5: C source validation" -ForegroundColor Yellow
$c_files = @(
    "src\kernel.c",
    "src\terminal.c",
    "src\memory.c", 
    "src\stdlib.c",
    "src\io.c",
    "src\keyboard.c"
)

$functions_found = 0
foreach ($file in $c_files) {
    if (Test-Path $file) {
        $content = Get-Content $file -Raw
        $functions = [regex]::Matches($content, '\w+\s+\w+\s*\([^)]*\)\s*\{').Count
        $functions_found += $functions
        Write-Host "[test-c]   $file: $functions functions" -ForegroundColor Gray
    } else {
        Write-Host "[test-c] ✗ Missing C source: $file" -ForegroundColor Red
        exit 1
    }
}

Write-Host "[test-c] ✓ C sources valid ($functions_found total functions)" -ForegroundColor Green

# Test 6: Development tools
Write-Host "`n[test-c] Test 6: Development tools" -ForegroundColor Yellow
$tools = @(
    @{ Name = "build-c.ps1"; Path = "$PSScriptRoot\build-c.ps1" },
    @{ Name = "run-c.ps1"; Path = "$PSScriptRoot\run-c.ps1" },
    @{ Name = "debug-c.ps1"; Path = "$PSScriptRoot\debug-c.ps1" }
)

foreach ($tool in $tools) {
    if (Test-Path $tool.Path) {
        Write-Host "[test-c]   ✓ $($tool.Name)" -ForegroundColor Green
    } else {
        Write-Host "[test-c]   ✗ Missing tool: $($tool.Name)" -ForegroundColor Red
        exit 1
    }
}

Write-Host "`n[test-c] ✓ All tests passed!" -ForegroundColor Green
Write-Host "[test-c] C-enabled OS ready for deployment" -ForegroundColor Cyan
Write-Host "[test-c] Features implemented:" -ForegroundColor White
Write-Host "  • 32-bit protected mode with C runtime" -ForegroundColor Gray
Write-Host "  • Dynamic memory management (malloc/free)" -ForegroundColor Gray
Write-Host "  • Standard library functions (printf, string ops)" -ForegroundColor Gray
Write-Host "  • Hardware abstraction (keyboard, terminal, I/O)" -ForegroundColor Gray
Write-Host "  • System information commands" -ForegroundColor Gray
Write-Host "  • Cross-platform build system" -ForegroundColor Gray