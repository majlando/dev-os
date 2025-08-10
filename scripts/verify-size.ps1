# Size verification tool for dev-os
# Checks if boot sector fits in 512 bytes and reports usage

. "$PSScriptRoot\common.ps1"

param(
    [string]$Source = "src\boot.asm",
    [string]$Output = "dist\boot.bin"
)

Write-Host "[verify-size] Checking boot sector size..." -ForegroundColor Cyan

$nasm = Find-Nasm
if (-not $nasm) {
    Write-Host "[verify-size] ✗ NASM not found" -ForegroundColor Red
    exit 1
}

Ensure-DistDir

try {
    # Assemble to check size
    & $nasm -f bin -o $Output $Source
    
    if (Test-Path $Output) {
        $size = (Get-Item $Output).Length
        $remaining = 512 - $size
        $percentage = [math]::Round(($size / 512.0) * 100, 1)
        
        Write-Host "[verify-size] Boot sector: $size bytes (${percentage}% of 512)" -ForegroundColor Yellow
        Write-Host "[verify-size] Remaining: $remaining bytes" -ForegroundColor $(if ($remaining -gt 50) { 'Green' } elseif ($remaining -gt 0) { 'Yellow' } else { 'Red' })
        
        if ($size -gt 512) {
            Write-Host "[verify-size] ✗ ERROR: Boot sector exceeds 512 bytes!" -ForegroundColor Red
            exit 1
        } elseif ($remaining -lt 20) {
            Write-Host "[verify-size] ⚠ WARNING: Very little space remaining" -ForegroundColor Yellow
        } else {
            Write-Host "[verify-size] ✓ Size check passed" -ForegroundColor Green
        }
        
        # Show detailed breakdown
        Write-Host "`n[verify-size] Size breakdown:" -ForegroundColor Cyan
        Write-Host "  Code + Data: $size bytes" -ForegroundColor White
        Write-Host "  Boot signature: 2 bytes (0xAA55)" -ForegroundColor White  
        Write-Host "  Padding: $($remaining - 2) bytes" -ForegroundColor White
        Write-Host "  Total: 512 bytes" -ForegroundColor White
        
        exit 0
    } else {
        Write-Host "[verify-size] ✗ Assembly failed" -ForegroundColor Red
        exit 1
    }
} catch {
    Write-Host "[verify-size] ✗ Error: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}