# Copy the built plugin into the system VST3 folder (asks for admin rights once).
# Usage:  powershell -ExecutionPolicy Bypass -File scripts\install.ps1
param([string]$Config = "Release")
$root = Split-Path -Parent $PSScriptRoot
$src = "$root\build\VST3\$Config\UptempoKick.vst3"
$dst = "$env:CommonProgramFiles\VST3"

if (-not (Test-Path $src)) { Write-Error "Not built yet: $src"; exit 1 }

$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $isAdmin) {
    $p = Start-Process powershell -Verb RunAs -Wait -PassThru -ArgumentList "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Config $Config"
    exit $p.ExitCode
}
if (Test-Path "$dst\UptempoKick.vst3") { Remove-Item "$dst\UptempoKick.vst3" -Recurse -Force }
Copy-Item $src -Destination $dst -Recurse -Force
Write-Host "Installed to $dst\UptempoKick.vst3"
