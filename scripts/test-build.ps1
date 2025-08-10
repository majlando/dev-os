# Automated build testing for dev-os (PowerShell version)
# Tests compilation, file sizes, and basic functionality

param(
    [switch]$Verbose = $false
)

. "$PSScriptRoot\common.ps1"

$ErrorActionPreference = "Stop"

Write-Host "[test-build] Starting automated build tests..." -ForegroundColor Cyan

# Test counters
$TestsPassed = 0
$TestsFailed = 0

# Function to run a test
function Run-Test {
    param(
        [string]$TestName,
        [scriptblock]$TestCommand
    )
    
    Write-Host "[TEST] $TestName" -ForegroundColor Yellow
    
    try {
        $result = & $TestCommand
        if ($result -eq $false) {
            throw "Test returned false"
        }
        Write-Host "[PASS] $TestName" -ForegroundColor Green
        $script:TestsPassed++
        return $true
    }
    catch {
        Write-Host "[FAIL] $TestName - $($_.Exception.Message)" -ForegroundColor Red
        $script:TestsFailed++
        return $false
    }
}

# Test 1: Clean build from scratch
Run-Test "Clean build" {
    Remove-Item -Path "dist" -Recurse -Force -ErrorAction SilentlyContinue
    & pwsh -File "$PSScriptRoot\build-c.ps1"
    return $LASTEXITCODE -eq 0
}

# Test 2: Check if all required files were created
Run-Test "Boot sector created" {
    return Test-Path "dist\boot_c.bin"
}

Run-Test "Kernel binary created" {
    return Test-Path "dist\kernel.bin"
}

Run-Test "OS image created" {
    return Test-Path "dist\os_c.img"
}

# Test 3: Verify file sizes
Run-Test "Boot sector size (512 bytes)" {
    if (Test-Path "dist\boot_c.bin") {
        $size = (Get-Item "dist\boot_c.bin").Length
        return $size -eq 512
    }
    return $false
}

Run-Test "Kernel size reasonable" {
    if (Test-Path "dist\kernel.bin") {
        $size = (Get-Item "dist\kernel.bin").Length
        return $size -gt 1024
    }
    return $false
}

Run-Test "OS image size reasonable" {
    if (Test-Path "dist\os_c.img") {
        $size = (Get-Item "dist\os_c.img").Length
        return $size -gt 10240
    }
    return $false
}

# Test 4: Check for common issues
Run-Test "No object files left in src/" {
    $objectFiles = Get-ChildItem -Path "src" -Filter "*.o" -ErrorAction SilentlyContinue
    return $objectFiles.Count -eq 0
}

# Test 5: Verify source file compilation
Run-Test "All C source files exist" {
    $sourceFiles = @(
        "src\kernel.c",
        "src\shell.c", 
        "src\filesystem.c",
        "src\fat32.c",
        "src\ata.c",
        "src\directory.c",
        "src\file_utils.c",
        "src\nano.c",
        "src\network.c",
        "src\gui.c",
        "src\validation.c",
        "src\errors.c",
        "src\disk_space.c",
        "src\terminal.c",
        "src\memory.c",
        "src\stdlib.c",
        "src\io.c",
        "src\keyboard.c"
    )
    
    foreach ($file in $sourceFiles) {
        if (!(Test-Path $file)) {
            Write-Warning "Missing source file: $file"
            return $false
        }
    }
    return $true
}

# Test 6: Check header files exist
Run-Test "All header files exist" {
    $headerFiles = @(
        "src\kernel.h",
        "src\shell.h",
        "src\filesystem.h", 
        "src\fat32.h",
        "src\ata.h",
        "src\directory.h",
        "src\validation.h",
        "src\errors.h",
        "src\disk_space.h"
    )
    
    foreach ($file in $headerFiles) {
        if (!(Test-Path $file)) {
            Write-Warning "Missing header file: $file"
            return $false
        }
    }
    return $true
}

# Test 7: Build script validation
Run-Test "Build scripts exist" {
    return (Test-Path "scripts\build-c.ps1") -and (Test-Path "scripts\build-c.sh")
}

Run-Test "Makefile exists" {
    return Test-Path "Makefile"
}

# Test 8: Basic file content validation
Run-Test "Kernel binary not empty" {
    if (Test-Path "dist\kernel.bin") {
        $content = Get-Content -Path "dist\kernel.bin" -Raw -Encoding Byte
        return $content.Length -gt 0
    }
    return $false
}

# Test 9: Build reproducibility test
Write-Host "[TEST] Build reproducibility" -ForegroundColor Yellow
try {
    if (Test-Path "dist\kernel.bin") {
        $hash1 = (Get-FileHash "dist\kernel.bin" -Algorithm MD5).Hash
        
        # Clean and rebuild
        Remove-Item -Path "dist" -Recurse -Force -ErrorAction SilentlyContinue
        & pwsh -File "$PSScriptRoot\build-c.ps1" | Out-Null
        
        if (Test-Path "dist\kernel.bin") {
            $hash2 = (Get-FileHash "dist\kernel.bin" -Algorithm MD5).Hash
            
            if ($hash1 -eq $hash2) {
                Write-Host "[PASS] Build reproducibility" -ForegroundColor Green
                $TestsPassed++
            } else {
                Write-Host "[FAIL] Build reproducibility - Hashes don't match" -ForegroundColor Red
                $TestsFailed++
            }
        } else {
            Write-Host "[FAIL] Build reproducibility - Second build failed" -ForegroundColor Red  
            $TestsFailed++
        }
    } else {
        Write-Host "[FAIL] Build reproducibility - No kernel binary to test" -ForegroundColor Red
        $TestsFailed++
    }
}
catch {
    Write-Host "[FAIL] Build reproducibility - $($_.Exception.Message)" -ForegroundColor Red
    $TestsFailed++
}

# Summary
Write-Host ""
Write-Host "====== BUILD TEST RESULTS ======" -ForegroundColor White
Write-Host "Tests passed: $TestsPassed" -ForegroundColor Green  
Write-Host "Tests failed: $TestsFailed" -ForegroundColor Red

if ($TestsFailed -eq 0) {
    Write-Host "[SUCCESS] All build tests passed!" -ForegroundColor Green
    exit 0
} else {
    Write-Host "[FAILURE] Some build tests failed!" -ForegroundColor Red
    exit 1
}