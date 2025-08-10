# Common functions for dev-os build scripts
$ErrorActionPreference = 'Stop'

function Find-Nasm() {
    # Check PATH first
    $cmd = Get-Command 'nasm' -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    
    # Common installation paths
    foreach ($p in @('C:\Program Files\NASM\nasm.exe','C:\Program Files (x86)\NASM\nasm.exe', (Join-Path $env:LOCALAPPDATA 'Programs\NASM\nasm.exe'))) {
        if (Test-Path $p) { return $p }
    }
    
    # Registry-based detection for NASM
    foreach ($k in @('HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall','HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall','HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall')) {
        try {
            Get-ChildItem $k -ErrorAction SilentlyContinue | ForEach-Object {
                try {
                    $dn = (Get-ItemProperty $_.PsPath -ErrorAction SilentlyContinue).DisplayName
                    $il = (Get-ItemProperty $_.PsPath -ErrorAction SilentlyContinue).InstallLocation
                    if ($dn -and (($dn -like '*NASM*') -or ($dn -like '*Netwide Assembler*')) -and $il) {
                        $exe = Join-Path $il 'nasm.exe'
                        if (Test-Path $exe) { return $exe }
                    }
                } catch {}
            }
        } catch {}
    }
    return $null
}

function Find-Qemu() {
    # Check common QEMU commands
    foreach ($cmd in @('qemu-system-i386','qemu-system-x86_64')) {
        $found = Get-Command $cmd -ErrorAction SilentlyContinue
        if ($found) { return $found.Source }
    }
    
    # Common installation paths
    foreach ($p in @('C:\Program Files\qemu\qemu-system-i386.exe','C:\Program Files\qemu\qemu-system-x86_64.exe')) {
        if (Test-Path $p) { return $p }
    }
    return $null
}

function Ensure-DistDir() {
    if (-not (Test-Path "dist")) {
        New-Item -ItemType Directory -Path "dist" | Out-Null
    }
}

function Create-FloppyImage($bootSectorPath, $imagePath) {
    $imageSize = 1474560  # 1.44MB floppy
    $bootSector = [System.IO.File]::ReadAllBytes($bootSectorPath)
    $image = New-Object byte[] $imageSize
    [Array]::Copy($bootSector, 0, $image, 0, 512)
    [System.IO.File]::WriteAllBytes($imagePath, $image)
}