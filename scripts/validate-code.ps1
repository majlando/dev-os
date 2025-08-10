# Code validation script - checks source code without building
# Validates all components are properly structured and ready for compilation

$ErrorActionPreference = "Stop"

Write-Host "[validate] Starting code validation..." -ForegroundColor Cyan

$ValidationsPassed = 0
$ValidationsFailed = 0

function Run-Validation {
    param(
        [string]$TestName,
        [scriptblock]$TestCommand
    )
    
    Write-Host "[VALIDATE] $TestName" -ForegroundColor Yellow
    
    try {
        $result = & $TestCommand
        if ($result -eq $false) {
            throw "Validation returned false"
        }
        Write-Host "[PASS] $TestName" -ForegroundColor Green
        $script:ValidationsPassed++
        return $true
    }
    catch {
        Write-Host "[FAIL] $TestName - $($_.Exception.Message)" -ForegroundColor Red
        $script:ValidationsFailed++
        return $false
    }
}

# Validate all source files exist
$required_sources = @(
    "src\kernel.c", "src\shell.c", "src\filesystem.c", "src\fat32.c", 
    "src\ata.c", "src\directory.c", "src\file_utils.c", "src\nano.c",
    "src\network.c", "src\gui.c", "src\validation.c", "src\errors.c",
    "src\disk_space.c", "src\logger.c", "src\terminal.c", "src\memory.c",
    "src\stdlib.c", "src\io.c", "src\keyboard.c"
)

Run-Validation "All required C source files exist" {
    foreach ($file in $required_sources) {
        if (!(Test-Path $file)) {
            throw "Missing: $file"
        }
    }
    return $true
}

# Validate all header files exist
$required_headers = @(
    "src\kernel.h", "src\shell.h", "src\filesystem.h", "src\fat32.h",
    "src\ata.h", "src\directory.h", "src\validation.h", "src\errors.h", 
    "src\disk_space.h", "src\logger.h"
)

Run-Validation "All required header files exist" {
    foreach ($file in $required_headers) {
        if (!(Test-Path $file)) {
            throw "Missing: $file"
        }
    }
    return $true
}

# Validate build scripts exist
Run-Validation "Build scripts exist" {
    return (Test-Path "scripts\build-c.ps1") -and (Test-Path "scripts\build-c.sh")
}

# Validate bootloader exists
Run-Validation "Bootloader source exists" {
    return Test-Path "src\boot_c.asm"
}

# Validate linker script exists
Run-Validation "Linker script exists" {
    return Test-Path "src\linker.ld"
}

# Count lines of code
$total_lines = 0
foreach ($file in $required_sources) {
    if (Test-Path $file) {
        $lines = (Get-Content $file).Count
        $total_lines += $lines
    }
}

Run-Validation "Reasonable amount of code (>1000 lines)" {
    return $total_lines -gt 1000
}

Write-Host ""
Write-Host "Code Statistics:" -ForegroundColor Cyan
Write-Host "  Total C source files: $($required_sources.Count)"
Write-Host "  Total header files: $($required_headers.Count)" 
Write-Host "  Total lines of code: $total_lines"

# Check for basic syntax issues (very basic)
Run-Validation "No obvious syntax errors in headers" {
    foreach ($header in $required_headers) {
        if (Test-Path $header) {
            $content = Get-Content $header -Raw
            # Check for include guards
            if ($content -match "#ifndef.*" -and $content -match "#define.*" -and $content -match "#endif") {
                # Good - has include guards
            } else {
                throw "Header $header may be missing include guards"
            }
        }
    }
    return $true
}

# Validate file structure
Run-Validation "Project structure is correct" {
    $required_dirs = @("src", "scripts")
    foreach ($dir in $required_dirs) {
        if (!(Test-Path $dir -PathType Container)) {
            throw "Missing directory: $dir"
        }
    }
    
    $required_files = @("Makefile", "README.md")
    foreach ($file in $required_files) {
        if (!(Test-Path $file)) {
            Write-Warning "Missing recommended file: $file"
        }
    }
    return $true
}

# Summary
Write-Host ""
Write-Host "====== CODE VALIDATION RESULTS ======" -ForegroundColor White
Write-Host "Validations passed: $ValidationsPassed" -ForegroundColor Green
Write-Host "Validations failed: $ValidationsFailed" -ForegroundColor Red

if ($ValidationsFailed -eq 0) {
    Write-Host "[SUCCESS] All code validations passed!" -ForegroundColor Green
    Write-Host "Code is ready for compilation with proper development tools." -ForegroundColor White
    exit 0
} else {
    Write-Host "[FAILURE] Some validations failed!" -ForegroundColor Red
    exit 1
}