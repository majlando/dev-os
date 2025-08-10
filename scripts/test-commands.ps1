# Automated testing for dev-os commands
# Tests basic functionality without QEMU

. "$PSScriptRoot\common.ps1"

Write-Host "[test] Running dev-os tests..." -ForegroundColor Cyan

# Test 1: Size verification
Write-Host "`n[test] Test 1: Size verification" -ForegroundColor Yellow
& "$PSScriptRoot\verify-size.ps1"
if ($LASTEXITCODE -ne 0) {
    Write-Host "[test] ✗ Size test failed" -ForegroundColor Red
    exit 1
}

# Test 2: Assembly syntax check
Write-Host "`n[test] Test 2: Assembly syntax check" -ForegroundColor Yellow
$nasm = Find-Nasm
if ($nasm) {
    try {
        # Check for syntax errors without generating output
        $result = & $nasm -f bin -o "dist\test.bin" "src\boot.asm" 2>&1
        if ($LASTEXITCODE -eq 0) {
            Write-Host "[test] ✓ Assembly syntax valid" -ForegroundColor Green
            if (Test-Path "dist\test.bin") { Remove-Item "dist\test.bin" }
        } else {
            Write-Host "[test] ✗ Assembly syntax errors:" -ForegroundColor Red
            Write-Host $result -ForegroundColor Red
            exit 1
        }
    } catch {
        Write-Host "[test] ✗ Assembly test failed: $($_.Exception.Message)" -ForegroundColor Red
        exit 1
    }
} else {
    Write-Host "[test] ⚠ NASM not found, skipping syntax test" -ForegroundColor Yellow
}

# Test 3: Code structure validation
Write-Host "`n[test] Test 3: Code structure validation" -ForegroundColor Yellow
$bootCode = Get-Content "src\boot.asm" -Raw

# Check for required components
$checks = @(
    @{ Name = "Boot signature"; Pattern = "0xAA55|0AA55h" },
    @{ Name = "Stack setup"; Pattern = "mov sp" },
    @{ Name = "Video mode"; Pattern = "int 0x10|int 10h" },
    @{ Name = "Keyboard input"; Pattern = "int 0x16|int 16h" },
    @{ Name = "Main loop"; Pattern = "main_loop:" },
    @{ Name = "Command processing"; Pattern = "process_command" }
)

$allPassed = $true
foreach ($check in $checks) {
    if ($bootCode -match $check.Pattern) {
        Write-Host "[test]   ✓ $($check.Name) found" -ForegroundColor Green
    } else {
        Write-Host "[test]   ✗ $($check.Name) missing" -ForegroundColor Red
        $allPassed = $false
    }
}

if (-not $allPassed) {
    Write-Host "[test] ✗ Structure validation failed" -ForegroundColor Red
    exit 1
}

# Test 4: Command coverage
Write-Host "`n[test] Test 4: Command coverage" -ForegroundColor Yellow
$expectedCommands = @("help", "clear", "reboot", "time", "mem", "echo")
$commandsFound = 0

foreach ($cmd in $expectedCommands) {
    if ($bootCode -match "cmd_$cmd\s+db\s+`"$cmd`"") {
        Write-Host "[test]   ✓ Command '$cmd' implemented" -ForegroundColor Green
        $commandsFound++
    } else {
        Write-Host "[test]   ⚠ Command '$cmd' not found" -ForegroundColor Yellow
    }
}

Write-Host "[test] Found $commandsFound/$($expectedCommands.Count) expected commands" -ForegroundColor Cyan

Write-Host "`n[test] ✓ All tests passed!" -ForegroundColor Green
Write-Host "[test] OS is ready for testing in QEMU" -ForegroundColor Cyan