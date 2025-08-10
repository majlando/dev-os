# Development toolkit for dev-os
# One-stop script for development tasks

. "$PSScriptRoot\common.ps1"

param(
    [Parameter(Position=0)]
    [ValidateSet("build", "run", "test", "clean", "size", "setup", "verify", "all", "dev")]
    [string]$Action = "dev",
    
    [switch]$Watch,
    [switch]$Verbose
)

function Show-Help {
    Write-Host "dev-os Development Toolkit" -ForegroundColor Cyan
    Write-Host "Usage: pwsh -File scripts\dev.ps1 [action] [options]" -ForegroundColor White
    Write-Host ""
    Write-Host "Actions:" -ForegroundColor Yellow
    Write-Host "  build   - Build the OS" -ForegroundColor White
    Write-Host "  run     - Run in QEMU" -ForegroundColor White  
    Write-Host "  test    - Run tests" -ForegroundColor White
    Write-Host "  size    - Check size" -ForegroundColor White
    Write-Host "  clean   - Clean build artifacts" -ForegroundColor White
    Write-Host "  setup   - Install tools" -ForegroundColor White
    Write-Host "  verify  - Verify installation" -ForegroundColor White
    Write-Host "  all     - Build, test, and run" -ForegroundColor White
    Write-Host "  dev     - Development mode (build + test + size)" -ForegroundColor White
    Write-Host ""
    Write-Host "Options:" -ForegroundColor Yellow
    Write-Host "  -Watch  - Watch for file changes" -ForegroundColor White
    Write-Host "  -Verbose - Detailed output" -ForegroundColor White
}

function Invoke-Build {
    Write-Host "[dev] Building OS..." -ForegroundColor Green
    & "$PSScriptRoot\build.ps1"
    return $LASTEXITCODE
}

function Invoke-Test {
    Write-Host "[dev] Running tests..." -ForegroundColor Green
    & "$PSScriptRoot\test-commands.ps1"
    return $LASTEXITCODE  
}

function Invoke-Size {
    Write-Host "[dev] Checking size..." -ForegroundColor Green
    & "$PSScriptRoot\verify-size.ps1"
    return $LASTEXITCODE
}

function Invoke-Run {
    Write-Host "[dev] Running in QEMU..." -ForegroundColor Green
    & "$PSScriptRoot\run.ps1"
    return $LASTEXITCODE
}

function Invoke-Clean {
    Write-Host "[dev] Cleaning build artifacts..." -ForegroundColor Green
    & "$PSScriptRoot\clean.ps1"
    return $LASTEXITCODE
}

function Invoke-DevCycle {
    $result = Invoke-Build
    if ($result -ne 0) { return $result }
    
    $result = Invoke-Test
    if ($result -ne 0) { return $result }
    
    $result = Invoke-Size
    return $result
}

# Main execution
switch ($Action) {
    "build" { $exitCode = Invoke-Build }
    "run" { $exitCode = Invoke-Run }
    "test" { $exitCode = Invoke-Test }
    "size" { $exitCode = Invoke-Size }
    "clean" { $exitCode = Invoke-Clean }
    "setup" { & "$PSScriptRoot\setup.ps1"; $exitCode = $LASTEXITCODE }
    "verify" { & "$PSScriptRoot\verify.ps1"; $exitCode = $LASTEXITCODE }
    "dev" { $exitCode = Invoke-DevCycle }
    "all" { 
        $exitCode = Invoke-DevCycle
        if ($exitCode -eq 0) {
            Write-Host "[dev] All checks passed. Starting QEMU..." -ForegroundColor Green
            $exitCode = Invoke-Run
        }
    }
    default { Show-Help; $exitCode = 0 }
}

if ($Watch -and ($Action -eq "dev" -or $Action -eq "build")) {
    Write-Host "`n[dev] Watching for file changes... (Ctrl+C to stop)" -ForegroundColor Cyan
    $watcher = New-Object System.IO.FileSystemWatcher
    $watcher.Path = "src"
    $watcher.Filter = "*.asm"
    $watcher.EnableRaisingEvents = $true
    
    Register-ObjectEvent -InputObject $watcher -EventName Changed -Action {
        Write-Host "`n[dev] File changed, rebuilding..." -ForegroundColor Yellow
        Invoke-DevCycle
    } | Out-Null
    
    try {
        while ($true) { Start-Sleep 1 }
    } finally {
        $watcher.Dispose()
    }
}

exit $exitCode