$ErrorActionPreference = 'Stop'

function Resolve-Tool($candidates, $fallbacks) {
    foreach ($c in $candidates) {
        $cmd = Get-Command $c -ErrorAction SilentlyContinue
        if ($cmd) { return $cmd.Source }
    }
    foreach ($p in $fallbacks) { if (Test-Path $p) { return $p } }
    # Registry-based detection for NASM
    if ($candidates -contains 'nasm') {
        foreach ($k in @('HKLM:\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall','HKLM:\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall','HKCU:\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall')) {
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
    }
    return $null
}

Write-Host '[verify] Resolving tools...' -ForegroundColor Cyan
$nasm = Resolve-Tool @('nasm') @('C:\\Program Files\\NASM\\nasm.exe','C:\\Program Files (x86)\\NASM\\nasm.exe', (Join-Path $env:LOCALAPPDATA 'Programs\\NASM\\nasm.exe'))
$qemu = Resolve-Tool @('qemu-system-i386','qemu-system-x86_64') @('C:\\Program Files\\qemu\\qemu-system-i386.exe','C:\\Program Files\\qemu\\qemu-system-x86_64.exe')

Write-Host ("  - NASM: {0}" -f ($nasm ?? 'MISSING')) -ForegroundColor $(if ($nasm) { 'Green' } else { 'Red' })
Write-Host ("  - QEMU: {0}" -f ($qemu ?? 'MISSING')) -ForegroundColor $(if ($qemu) { 'Green' } else { 'Red' })
$wingetCmd = Get-Command winget -ErrorAction SilentlyContinue
$chocoCmd  = Get-Command choco  -ErrorAction SilentlyContinue
Write-Host ("  - winget: {0}" -f ($wingetCmd.Source ?? 'MISSING'))
Write-Host ("  - choco:  {0}" -f ($chocoCmd.Source  ?? 'MISSING'))

Write-Host "[verify] PATH has NASM?  $([Environment]::GetEnvironmentVariable('Path','User') -split ';' | Where-Object { $_ -match 'NASM' } | Select-Object -First 1)" -ForegroundColor DarkCyan
Write-Host "[verify] PATH has QEMU?  $([Environment]::GetEnvironmentVariable('Path','User') -split ';' | Where-Object { $_ -match 'qemu' } | Select-Object -First 1)" -ForegroundColor DarkCyan

if ($nasm) { try { & $nasm -v } catch {} }
if ($qemu) { try { & $qemu --version | Select-Object -First 1 } catch {} }
