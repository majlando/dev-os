# Run script for C-enabled dev-os
# Launches QEMU with the C kernel

. "$PSScriptRoot\common.ps1"

Write-Host "[run-c] Launching C-enabled dev-os in QEMU..." -ForegroundColor Yellow

# Check if C image exists
if (-not (Test-Path "dist\os_c.img")) {
    Write-Host "[run-c] ✗ C OS image not found. Run build-c.ps1 first." -ForegroundColor Red
    exit 1
}

$qemu = Find-Qemu
if (-not $qemu) {
    Write-Host "[run-c] ✗ QEMU not found. Run setup.ps1 first." -ForegroundColor Red
    exit 1
}

Write-Host "[run-c] ✓ QEMU found" -ForegroundColor Green
Write-Host "[run-c] Starting C-enabled OS..." -ForegroundColor Cyan
Write-Host "[run-c] Features:" -ForegroundColor White
Write-Host "  - 32-bit protected mode" -ForegroundColor Gray
Write-Host "  - C kernel with modern OS services" -ForegroundColor Gray
Write-Host "  - Dynamic memory allocation" -ForegroundColor Gray
Write-Host "  - Enhanced command set" -ForegroundColor Gray
Write-Host "  - CPU identification and system info" -ForegroundColor Gray
Write-Host "[run-c] Commands: help, clear, malloc, calc, cpuid, meminfo, reboot" -ForegroundColor Yellow
Write-Host "[run-c] Press Ctrl+Alt+G to release mouse, Ctrl+Alt+Q to quit" -ForegroundColor Yellow

& $qemu -drive format=raw,file=dist\os_c.img -m 32