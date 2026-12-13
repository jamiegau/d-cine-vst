# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
param([Parameter(Mandatory=$true)][ValidateSet('install','uninstall')][string]$Action,
      [string]$StagingRoot)
$ErrorActionPreference = 'Stop'
if ($StagingRoot) {
    $common = Join-Path $StagingRoot 'Common Files'
    $data = Join-Path $StagingRoot 'ProgramData'
} else {
    if (![Environment]::Is64BitProcess -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
        throw 'Use 64-bit Windows x64 PowerShell.'
    }
    $user = [Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent())
    if (!$user.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        throw 'Close Resolve and use Run as administrator on the .cmd file.'
    }
    $common = $env:CommonProgramFiles
    $data = $env:ProgramData
}
$vst = Join-Path $common 'VST3'
$ofx = Join-Path $common 'OFX/Plugins'
$lut = Join-Path $data 'Blackmagic Design/DaVinci Resolve/Support/LUT/D-Cine'
$state = Join-Path $common 'D-Cine/Install'
function Assert-PlainPath($path) {
    while ($path) {
        if ((Test-Path -LiteralPath $path) -and ((Get-Item -Force -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Refusing linked path $path"
        }
        $path = Split-Path -Parent $path
    }
}
function Remove-EmptyDirectory($path) {
    if ([IO.Directory]::Exists($path) -and ![IO.Directory]::GetFileSystemEntries($path).Length) {
        [IO.Directory]::Delete($path)
    }
}
function Update-PluginFile($base, $name, $source, $expected) {
    $src = Join-Path $PSScriptRoot $source
    $dst = Join-Path $base $name
    $marker = Join-Path $state ($name.Replace("/", "_") + "-" + $expected)
    Assert-PlainPath $dst
    Assert-PlainPath $marker
    if ($Action -eq 'install') {
        if ((Get-FileHash -LiteralPath $src -Algorithm SHA256).Hash -ne $expected) { throw "Damaged $src" }
        if (Test-Path -LiteralPath $dst) {
            if ((Get-FileHash -LiteralPath $dst -Algorithm SHA256).Hash -ne $expected) {
                throw "Back up and move this file first: $dst"
            }
            return
        }
        if ($apply) {
            [void][IO.Directory]::CreateDirectory($state)
            [void][IO.Directory]::CreateDirectory((Split-Path -Parent $dst))
            [IO.File]::Copy($src, $dst, $false)
            [IO.File]::WriteAllText($marker, $name)
            Write-Host "Installed $dst"
        }
    } elseif ($apply -and [IO.File]::Exists($marker)) {
        if (Test-Path -LiteralPath $dst) {
            if ((Get-FileHash -LiteralPath $dst -Algorithm SHA256).Hash -ne $expected) {
                Write-Warning "Keeping changed file $dst"
                return
            }
            [IO.File]::Delete($dst)
            Write-Host "Removed $dst"
            $dir = Split-Path -Parent $dst
            while ($dir -and $dir -ne $base) {
                Remove-EmptyDirectory $dir
                $dir = Split-Path -Parent $dir
            }
        }
        [IO.File]::Delete($marker)
    }
}
foreach ($apply in $false,$true) {
@FILES@
}
if ($Action -eq 'uninstall') {
    Remove-EmptyDirectory $lut
    Remove-EmptyDirectory $state
}
Write-Host "D-Cine $Action complete. Restart Resolve and refresh the LUT list."
