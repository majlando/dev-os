# Multi-stage build script for dev-os
# Builds both stage 1 and stage 2 bootloaders

. "$PSScriptRoot\common.ps1"

Write-Host "[build-multistage] Building multi-stage dev-os..." -ForegroundColor Cyan

$nasm = Find-Nasm
if (-not $nasm) {
    Write-Host "[build-multistage] ✗ NASM not found. Run setup.ps1 first." -ForegroundColor Red
    exit 1
}

Ensure-DistDir

# Build stage 1 (main bootloader)
Write-Host "[build-multistage] Building stage 1..." -ForegroundColor Yellow
& $nasm -f bin -o "dist\stage1.bin" "src\boot.asm"
if ($LASTEXITCODE -ne 0) {
    Write-Host "[build-multistage] ✗ Stage 1 build failed" -ForegroundColor Red
    exit 1
}

# Check stage 1 size
$stage1Size = (Get-Item "dist\stage1.bin").Length
if ($stage1Size -ne 512) {
    Write-Host "[build-multistage] ✗ Stage 1 is $stage1Size bytes, should be 512" -ForegroundColor Red
    exit 1
}
Write-Host "[build-multistage] ✓ Stage 1: $stage1Size bytes" -ForegroundColor Green

# Build stage 2 (extended features)
Write-Host "[build-multistage] Building stage 2..." -ForegroundColor Yellow
& $nasm -f bin -o "dist\stage2.bin" "src\stage2.asm"
if ($LASTEXITCODE -ne 0) {
    Write-Host "[build-multistage] ✗ Stage 2 build failed" -ForegroundColor Red
    exit 1
}

$stage2Size = (Get-Item "dist\stage2.bin").Length
Write-Host "[build-multistage] ✓ Stage 2: $stage2Size bytes" -ForegroundColor Green

# Create multi-stage floppy image
Write-Host "[build-multistage] Creating multi-stage image..." -ForegroundColor Yellow

$imageSize = 1474560  # 1.44MB floppy
$image = New-Object byte[] $imageSize

# Read stage 1 and stage 2
$stage1Data = [System.IO.File]::ReadAllBytes("dist\stage1.bin")
$stage2Data = [System.IO.File]::ReadAllBytes("dist\stage2.bin")

# Write stage 1 to sector 1 (first 512 bytes)
[Array]::Copy($stage1Data, 0, $image, 0, 512)

# Write stage 2 to sector 2 (next sectors)
$stage2Offset = 512  # Start at sector 2
[Array]::Copy($stage2Data, 0, $image, $stage2Offset, $stage2Data.Length)

# Write the multi-stage image
[System.IO.File]::WriteAllBytes("dist\os_multistage.img", $image)

Write-Host "[build-multistage] ✓ Multi-stage OS created: dist\os_multistage.img" -ForegroundColor Green
Write-Host "[build-multistage] Stage 1: 512 bytes (bootloader)" -ForegroundColor Cyan
Write-Host "[build-multistage] Stage 2: $stage2Size bytes (extended features)" -ForegroundColor Cyan
Write-Host "[build-multistage] Total size: $($stage1Size + $stage2Size) bytes" -ForegroundColor Cyan
Write-Host "[build-multistage] Run with: pwsh -File scripts\run-multistage.ps1" -ForegroundColor White