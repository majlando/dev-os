# Code analysis tool for dev-os
# Analyzes assembly code for optimization opportunities

. "$PSScriptRoot\common.ps1"

Write-Host "[analyze] Analyzing dev-os code..." -ForegroundColor Cyan

$sourceFile = "src\boot.asm"
if (-not (Test-Path $sourceFile)) {
    Write-Host "[analyze] ✗ Source file not found: $sourceFile" -ForegroundColor Red
    exit 1
}

$code = Get-Content $sourceFile -Raw
$lines = Get-Content $sourceFile

Write-Host "`n[analyze] Code Statistics:" -ForegroundColor Yellow
Write-Host "  Total lines: $($lines.Count)" -ForegroundColor White
Write-Host "  Code lines: $(($lines | Where-Object { $_ -match '\S' -and $_ -notmatch '^\s*;' }).Count)" -ForegroundColor White  
Write-Host "  Comment lines: $(($lines | Where-Object { $_ -match '^\s*;' }).Count)" -ForegroundColor White
Write-Host "  Blank lines: $(($lines | Where-Object { $_ -notmatch '\S' }).Count)" -ForegroundColor White

# Analyze functions
Write-Host "`n[analyze] Functions found:" -ForegroundColor Yellow
$functions = $lines | Where-Object { $_ -match '^[a-zA-Z_][a-zA-Z0-9_]*:' }
foreach ($func in $functions) {
    $funcName = ($func -replace ':', '').Trim()
    Write-Host "  - $funcName" -ForegroundColor White
}

# Analyze commands
Write-Host "`n[analyze] Commands implemented:" -ForegroundColor Yellow
$commands = $lines | Where-Object { $_ -match 'cmd_\w+\s+db\s+"([^"]+)"' }
foreach ($cmd in $commands) {
    if ($cmd -match 'cmd_\w+\s+db\s+"([^"]+)"') {
        Write-Host "  - $($matches[1])" -ForegroundColor White
    }
}

# Size analysis
$nasm = Find-Nasm
if ($nasm) {
    Write-Host "`n[analyze] Size analysis:" -ForegroundColor Yellow
    try {
        Ensure-DistDir
        & $nasm -f bin -o "dist\analyze.bin" $sourceFile 2>$null
        if (Test-Path "dist\analyze.bin") {
            $size = (Get-Item "dist\analyze.bin").Length
            $remaining = 512 - $size
            $efficiency = [math]::Round(($size / 512.0) * 100, 1)
            
            Write-Host "  Current size: $size bytes" -ForegroundColor White
            Write-Host "  Space remaining: $remaining bytes" -ForegroundColor $(if ($remaining -gt 50) { 'Green' } else { 'Yellow' })
            Write-Host "  Space efficiency: ${efficiency}%" -ForegroundColor White
            
            Remove-Item "dist\analyze.bin" -ErrorAction SilentlyContinue
        }
    } catch {
        Write-Host "  ✗ Size analysis failed" -ForegroundColor Red
    }
} else {
    Write-Host "`n[analyze] ⚠ NASM not found, skipping size analysis" -ForegroundColor Yellow
}

# Optimization suggestions
Write-Host "`n[analyze] Optimization opportunities:" -ForegroundColor Yellow

$suggestions = @()

# Check for repeated strings
$stringLiterals = $lines | Where-Object { $_ -match 'db\s+"([^"]+)"' } | ForEach-Object {
    if ($_ -match 'db\s+"([^"]+)"') { $matches[1] }
}
$duplicateStrings = $stringLiterals | Group-Object | Where-Object { $_.Count -gt 1 }
if ($duplicateStrings) {
    $suggestions += "Consider consolidating duplicate strings: $($duplicateStrings.Name -join ', ')"
}

# Check for long instruction sequences
$longFunctions = @()
$currentFunction = ""
$instructionCount = 0

foreach ($line in $lines) {
    if ($line -match '^([a-zA-Z_][a-zA-Z0-9_]*):') {
        if ($instructionCount -gt 20 -and $currentFunction) {
            $longFunctions += "$currentFunction ($instructionCount instructions)"
        }
        $currentFunction = $matches[1]
        $instructionCount = 0
    } elseif ($line -match '^\s+(mov|add|sub|cmp|jmp|call|int)') {
        $instructionCount++
    }
}

if ($longFunctions) {
    $suggestions += "Consider optimizing large functions: $($longFunctions -join ', ')"
}

# Check for inefficient patterns
if ($code -match 'pusha.*popa') {
    $suggestions += "Consider using specific register saves instead of pusha/popa"
}

if ($code -match 'mov\s+(\w+),\s*0\s*$') {
    $suggestions += "Consider using 'xor reg, reg' instead of 'mov reg, 0'"
}

if ($suggestions) {
    foreach ($suggestion in $suggestions) {
        Write-Host "  • $suggestion" -ForegroundColor Cyan
    }
} else {
    Write-Host "  ✓ No obvious optimization opportunities found" -ForegroundColor Green
}

Write-Host "`n[analyze] Analysis complete" -ForegroundColor Green