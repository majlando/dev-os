# Build script for dev-os
# Builds the interactive command-line OS

. "$PSScriptRoot\common.ps1"

Write-Host "[build] Checking prerequisites..." -ForegroundColor Yellow

$nasm = Find-Nasm
if (-not $nasm) {
    Write-Host "[build] ✗ NASM not found. Run setup.ps1 first." -ForegroundColor Red
    exit 1
}
Write-Host "[build] ✓ NASM found" -ForegroundColor Green

Ensure-DistDir

# Assemble the boot sector
Write-Host "[build] Assembling src/boot.asm -> dist/boot.bin" -ForegroundColor Yellow
& $nasm -f bin -o "dist/boot.bin" "src/boot.asm"

# Check if the output is exactly 512 bytes
$fileSize = (Get-Item "dist/boot.bin").Length
if ($fileSize -ne 512) {
    Write-Host "[build] ✗ Boot sector is $fileSize bytes, should be 512" -ForegroundColor Red
    exit 1
}

Write-Host "[build] Creating 1.44MB image dist/os.img" -ForegroundColor Yellow
Create-FloppyImage "dist/boot.bin" "dist/os.img"

Write-Host "[build] ✓ Done. OS image created: dist/os.img" -ForegroundColor Green
Write-Host "[build] Run with: pwsh -File scripts/run.ps1" -ForegroundColor Cyan
