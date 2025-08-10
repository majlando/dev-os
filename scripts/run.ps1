# Run script for dev-os
# Launches QEMU with the OS image

. "$PSScriptRoot\common.ps1"

Write-Host "[run] Launching dev-os in QEMU..." -ForegroundColor Yellow

# Check if image exists
if (-not (Test-Path "dist/os.img")) {
    Write-Host "[run] ✗ OS image not found. Run build.ps1 first." -ForegroundColor Red
    exit 1
}

$qemu = Find-Qemu
if (-not $qemu) {
    Write-Host "[run] ✗ QEMU not found. Run setup.ps1 first." -ForegroundColor Red
    exit 1
}
Write-Host "[run] ✓ QEMU found" -ForegroundColor Green

Write-Host "[run] Starting QEMU (press Ctrl+Alt+G to release mouse, Ctrl+Alt+Q to quit)..." -ForegroundColor Cyan
& $qemu -drive format=raw,file=dist/os.img -m 16
