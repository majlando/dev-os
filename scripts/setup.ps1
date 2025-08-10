param(
    [ValidateSet('auto','winget','choco','none')]
    [string]$Method = 'auto',
    [switch]$AddPathOnly
)

$ErrorActionPreference = 'Stop'

function Test-Command($name) {
    return [bool](Get-Command $name -ErrorAction SilentlyContinue)
}

function Add-ToUserPath([string]$dir) {
    if (-not (Test-Path $dir)) { return $false }
    $current = [Environment]::GetEnvironmentVariable('Path','User')
    $parts = @()
    if ($current) { $parts = $current.Split(';') | Where-Object { $_ -ne '' } }
    if ($parts -contains $dir) { return $false }
    $new = @($parts + $dir) -join ';'
    [Environment]::SetEnvironmentVariable('Path', $new, 'User')
    if (-not ($env:Path.Split(';') -contains $dir)) { $env:Path += ";$dir" }
    return $true
}

function Ensure-Paths() {
    $changed = $false
    foreach ($p in @('C:\\Program Files\\NASM','C:\\Program Files (x86)\\NASM','C:\\Program Files\\qemu')) {
        if (Test-Path $p) { $changed = (Add-ToUserPath $p) -or $changed }
    }
    if ($changed) {
        Write-Host '[setup] PATH updated. Reopen terminals/VS Code to inherit user PATH.' -ForegroundColor Yellow
    } else {
        Write-Host '[setup] PATH already contains expected entries or tools not in default locations.' -ForegroundColor DarkYellow
    }

    # Ensure current session sees the tools if installed now (even if PATH didn't change)
    foreach ($probe in @('C:\\Program Files\\NASM','C:\\Program Files (x86)\\NASM','C:\\Program Files\\qemu')) {
        if (Test-Path $probe) {
            if (-not ($env:Path.Split(';') -contains $probe)) { $env:Path += ";$probe" }
        }
    }
}

function Find-ExePath([string]$exe, [string[]]$roots) {
    foreach ($r in $roots) {
        try {
            $found = Get-ChildItem -Path $r -Recurse -Filter $exe -File -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($found) { return $found.FullName }
        } catch {}
    }
    return $null
}

function Find-InstallLocationByName([string]$pattern) {
    $keys = @(
        'HKLM:\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall',
        'HKLM:\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall',
        'HKCU:\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall'
    )
    foreach ($k in $keys) {
        try {
            Get-ChildItem $k -ErrorAction SilentlyContinue | ForEach-Object {
                try {
                    $dn = (Get-ItemProperty $_.PsPath -ErrorAction SilentlyContinue).DisplayName
                    $il = (Get-ItemProperty $_.PsPath -ErrorAction SilentlyContinue).InstallLocation
                    if ($dn -and ($dn -like $pattern) -and $il -and (Test-Path $il)) { return $il }
                } catch {}
            }
        } catch {}
    }
    return $null
}

function Detect-Method() {
    if ($Method -ne 'auto') { return $Method }
    if (Test-Command 'winget') { return 'winget' }
    if (Test-Command 'choco') { return 'choco' }
    return 'none'
}

function Install-WithWinget($id) {
    try {
        & winget install -e --id $id --accept-source-agreements --accept-package-agreements
    } catch {
        Write-Host "[setup] winget install failed for $id. Updating sources and retrying search…" -ForegroundColor Yellow
        try { & winget source update | Out-Null } catch {}
        throw
    }
}

function Install-WithChoco($pkg) {
    & choco install $pkg -y
}

Write-Host "[setup] Method: $(Detect-Method)" -ForegroundColor Cyan

if ($AddPathOnly) {
    Write-Host '[setup] AddPathOnly requested; will not attempt installs.' -ForegroundColor Cyan
    Ensure-Paths
    $nasmReg = Find-InstallLocationByName '*NASM*'
    if ($nasmReg) { Add-ToUserPath $nasmReg | Out-Null }
    $qemuReg = Find-InstallLocationByName '*QEMU*'
    if ($qemuReg) { Add-ToUserPath $qemuReg | Out-Null }
    # Also try to discover executables and add their directories
    $nasmPath = Find-ExePath 'nasm.exe' @('C:\\Program Files','C:\\Program Files (x86)','C:\\ProgramData')
    if ($nasmPath) { Add-ToUserPath ([System.IO.Path]::GetDirectoryName($nasmPath)) | Out-Null }
    $qemuPath = Find-ExePath 'qemu-system-i386.exe' @('C:\\Program Files','C:\\Program Files (x86)','C:\\ProgramData')
    if (-not $qemuPath) { $qemuPath = Find-ExePath 'qemu-system-x86_64.exe' @('C:\\Program Files','C:\\Program Files (x86)','C:\\ProgramData') }
    if ($qemuPath) { Add-ToUserPath ([System.IO.Path]::GetDirectoryName($qemuPath)) | Out-Null }
} else {
    $m = Detect-Method
    if ($m -eq 'none') {
        Write-Host '[setup] No supported package manager found (winget/choco). Adding default install folders to PATH if present.' -ForegroundColor Yellow
        Ensure-Paths
    } else {
        if (-not (Test-Command 'nasm')) {
            Write-Host '[setup] Installing NASM…' -ForegroundColor Cyan
            if ($m -eq 'winget') { Install-WithWinget 'NASM.NASM' } else { Install-WithChoco 'nasm' }
        } else {
            Write-Host '[setup] NASM already present.' -ForegroundColor DarkGreen
        }
        if (-not (Test-Command 'qemu-system-i386') -and -not (Test-Command 'qemu-system-x86_64')) {
            Write-Host '[setup] Installing QEMU…' -ForegroundColor Cyan
            if ($m -eq 'winget') {
                $qemuIds = @('QEMU.QEMU','SoftwareNetwork.QEMU','QEMU.qemu')
                $installed = $false
                foreach ($qid in $qemuIds) {
                    try { Install-WithWinget $qid; $installed = $true; break } catch { }
                }
                if (-not $installed) {
                    Write-Host '[setup] Could not auto-install QEMU via winget. You can try:' -ForegroundColor Yellow
                    Write-Host '  - winget search qemu' -ForegroundColor Yellow
                    Write-Host '  - choco install qemu -y   (if Chocolatey is available)' -ForegroundColor Yellow
                }
            } else {
                Install-WithChoco 'qemu'
            }
        } else {
            Write-Host '[setup] QEMU already present.' -ForegroundColor DarkGreen
        }
        Ensure-Paths

    # Try to locate executables if PATH hasn't refreshed yet
        $nasmPath = (Get-Command 'nasm' -ErrorAction SilentlyContinue | ForEach-Object Source)
    if (-not $nasmPath) { $nasmPath = Find-ExePath 'nasm.exe' @('C:\\Program Files','C:\\Program Files (x86)','C:\\ProgramData') }
        if (-not $nasmPath) {
            $nasmReg = Find-InstallLocationByName '*NASM*'
            if ($nasmReg) { $nasmPath = Join-Path $nasmReg 'nasm.exe' }
        }
    if ($nasmPath) { Add-ToUserPath ([System.IO.Path]::GetDirectoryName($nasmPath)) | Out-Null }

        $qemuPath = (Get-Command 'qemu-system-i386' -ErrorAction SilentlyContinue | ForEach-Object Source)
    if (-not $qemuPath) { $qemuPath = Find-ExePath 'qemu-system-i386.exe' @('C:\\Program Files','C:\\Program Files (x86)','C:\\ProgramData') }
    if (-not $qemuPath) { $qemuPath = Find-ExePath 'qemu-system-x86_64.exe' @('C:\\Program Files','C:\\Program Files (x86)','C:\\ProgramData') }
        if (-not $qemuPath) {
            $qemuReg = Find-InstallLocationByName '*QEMU*'
            if ($qemuReg) {
                $probe1 = Join-Path $qemuReg 'qemu-system-i386.exe'
                $probe2 = Join-Path $qemuReg 'qemu-system-x86_64.exe'
                if (Test-Path $probe1) { $qemuPath = $probe1 } elseif (Test-Path $probe2) { $qemuPath = $probe2 }
            }
        }
    if ($qemuPath) { Add-ToUserPath ([System.IO.Path]::GetDirectoryName($qemuPath)) | Out-Null }
    }
}

Write-Host '[setup] Final tool status:' -ForegroundColor Cyan
foreach ($c in 'nasm','qemu-system-i386','qemu-system-x86_64','winget','choco') {
    if (Test-Command $c) { Write-Host ("  - FOUND: {0}" -f $c) -ForegroundColor Green } else { Write-Host ("  - MISSING: {0}" -f $c) -ForegroundColor Red }
}
