# Run script for multi-stage dev-os
# Launches QEMU with the multi-stage OS image

. "$PSScriptRoot\common.ps1"

Write-Host "[run-multistage] Launching multi-stage dev-os in QEMU..." -ForegroundColor Yellow

# Check if multi-stage image exists
if (-not (Test-Path "dist\os_multistage.img")) {
    Write-Host "[run-multistage] ✗ Multi-stage image not found. Run build-multistage.ps1 first." -ForegroundColor Red
    exit 1
}

$qemu = Find-Qemu
if (-not $qemu) {
    Write-Host "[run-multistage] ✗ QEMU not found. Run setup.ps1 first." -ForegroundColor Red
    exit 1
}

Write-Host "[run-multistage] ✓ QEMU found" -ForegroundColor Green
Write-Host "[run-multistage] Starting QEMU with multi-stage OS..." -ForegroundColor Cyan
Write-Host "[run-multistage] Commands available in stage 1:" -ForegroundColor White
Write-Host "  - Basic: help, clear, reboot, time, mem, echo, calc, ver" -ForegroundColor Gray
Write-Host "  - stage2: Load extended features (history, tab completion, colors)" -ForegroundColor Gray
Write-Host "[run-multistage] Press Ctrl+Alt+G to release mouse, Ctrl+Alt+Q to quit" -ForegroundColor Yellow

& $qemu -drive format=raw,file=dist\os_multistage.img -m 16