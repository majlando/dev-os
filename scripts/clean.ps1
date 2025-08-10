$ErrorActionPreference = 'Stop'

$dist = Join-Path $PSScriptRoot '..' | Join-Path -ChildPath 'dist' | Resolve-Path -ErrorAction SilentlyContinue
if ($dist) {
    Write-Host "[clean] Removing $dist" -ForegroundColor Cyan
    Remove-Item -Recurse -Force $dist
}
$distPath = Join-Path $PSScriptRoot '..' | Join-Path -ChildPath 'dist'
New-Item -ItemType Directory -Path $distPath -Force | Out-Null
Write-Host '[clean] Done.' -ForegroundColor Green
