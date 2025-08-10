# Debug script for C-enabled dev-os
# Launches QEMU with debugging support

. "$PSScriptRoot\common.ps1"

Write-Host "[debug-c] Starting C-enabled dev-os with debugging..." -ForegroundColor Cyan

# Check if C image exists
if (-not (Test-Path "dist\os_c.img")) {
    Write-Host "[debug-c] ✗ C OS image not found. Run build-c.ps1 first." -ForegroundColor Red
    exit 1
}

$qemu = Find-Qemu
if (-not $qemu) {
    Write-Host "[debug-c] ✗ QEMU not found." -ForegroundColor Red
    exit 1
}

Write-Host "[debug-c] QEMU debugging features enabled:" -ForegroundColor Yellow
Write-Host "  - Monitor console available" -ForegroundColor Gray
Write-Host "  - CPU state logging" -ForegroundColor Gray  
Write-Host "  - Memory dump capabilities" -ForegroundColor Gray
Write-Host "[debug-c] QEMU monitor commands:" -ForegroundColor Yellow
Write-Host "  info registers  - Show CPU registers" -ForegroundColor Gray
Write-Host "  info mem        - Show memory mappings" -ForegroundColor Gray
Write-Host "  x /10i \$pc      - Disassemble at PC" -ForegroundColor Gray
Write-Host "  c               - Continue execution" -ForegroundColor Gray
Write-Host "  q               - Quit QEMU" -ForegroundColor Gray

# Launch QEMU with debugging
& $qemu `
    -drive format=raw,file=dist\os_c.img `
    -m 32 `
    -monitor stdio `
    -no-reboot `
    -d cpu_reset