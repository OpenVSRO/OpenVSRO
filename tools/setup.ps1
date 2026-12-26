<#
.SYNOPSIS
    One-time setup of a build environment for this repository.

.DESCRIPTION
    Checks the compiler and puts everything else the build needs inside the repository
    folder, so no hard-coded path is involved:

      1. Visual Studio 2026   the C++ compiler: any edition with the "MSVC v145 - VS 2026 C++
                              x64/x86 build tools" component, and "C++ MFC for latest v145
                              build tools (x86 & x64)" for the launcher. Installed with the
                              Visual Studio Installer (this script only checks it, see
                              docs\INSTALL.md); toolchain\env.cmd finds it with vswhere.
         toolchain\ninja      the Ninja build tool build.cmd runs (toolchain\fetch_ninja.ps1)
      2. toolchain\d3dx       D3DX 9 for the client (toolchain\fetch_d3dx.py; the other DirectX
                              libraries are in the Windows SDK)
      3. toolchain\local.cmd  the machine specific variables (with -Originals CLIENT_RES /
                              LAUNCHER_RES); toolchain\env.cmd calls it, so both
                              the command line build and the IDE projects see them

    With -Originals it also finds the original executables whose resources the client and the
    launcher builds copy. No original data is stored in the repository. The keys of the servers
    are not part of the build: they are read at run time from Server.cfg (docs\INSTALL.md,
    tools\gen_silk_constants.py and tools\gen_certify_constants.py).

.PARAMETER Originals
    One or more folders holding your own original binaries (sro_client.exe, silkroad.exe).
    Every folder is searched for every file, so several folders can be passed together. Each
    file is optional; whatever is found is used.

.PARAMETER SkipToolchain
    Do not download Ninja and D3DX, even when they are missing.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\setup.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\setup.ps1 -Originals D:\vSRO\originals
#>
[CmdletBinding()]
param(
    [string[]] $Originals,
    [switch] $SkipToolchain
)

$ErrorActionPreference = 'Stop'
$here      = Split-Path -Parent $MyInvocation.MyCommand.Path
$root      = Split-Path -Parent $here
$toolchain = Join-Path $root 'toolchain'

function Write-Head($text) { Write-Host ''; Write-Host "==> $text" -ForegroundColor Cyan }
function Write-Good($text) { Write-Host "    [ok]   $text" -ForegroundColor Green }
function Write-Skip($text) { Write-Host "    [--]   $text" -ForegroundColor Yellow }
function Write-Fail($text) { Write-Host "    [!!]   $text" -ForegroundColor Red }

function Find-Original($folders, $name) {
    foreach ($f in $folders) {
        $p = Join-Path $f $name
        if (Test-Path $p) { return (Resolve-Path $p).Path }
    }
    return $null
}

$summary = New-Object System.Collections.ArrayList

# ---------------------------------------------------------------- 1. the compiler
Write-Head 'Visual Studio 2026 C++ toolchain (MSVC v145, x64)'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = $null
if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products * -version '[18.0,19.0)' `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if ($vs) {
    Write-Good "Visual Studio 2026 C++ build tools: $vs"
    $mfc = & $vswhere -latest -products * -version '[18.0,19.0)' `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        Microsoft.VisualStudio.Component.VC.ATLMFC -property installationPath
    if ($mfc) {
        Write-Good 'C++ MFC for the v145 build tools (the launcher)'
    } else {
        Write-Fail 'C++ MFC for the v145 build tools is missing: the launcher cannot be built'
        Write-Host '           Visual Studio Installer > Modify > Individual components >'
        Write-Host '           "C++ MFC for latest v145 build tools (x86 & x64)" (docs\INSTALL.md).'
        [void]$summary.Add('build.cmd launcher needs the MFC component of Visual Studio 2026')
    }
} else {
    Write-Fail 'no Visual Studio 2026 with the "MSVC v145 - VS 2026 C++ x64/x86 build tools" found'
    Write-Host '           Install Visual Studio 2026 or the Build Tools for Visual Studio 2026 with'
    Write-Host '           the "Desktop development with C++" workload and the MFC component, then'
    Write-Host '           run this script again (docs\INSTALL.md).'
    [void]$summary.Add('nothing can be built until Visual Studio 2026 with the C++ tools is installed')
}

Write-Head 'Ninja build tool (build.cmd)'
$ninja = Join-Path $toolchain 'ninja\ninja.exe'
if (Test-Path $ninja) {
    Write-Good 'toolchain\ninja is present'
} elseif ($SkipToolchain) {
    Write-Skip 'toolchain\ninja is missing (-SkipToolchain)'
} else {
    & (Join-Path $toolchain 'fetch_ninja.ps1')
    if (-not (Test-Path $ninja)) { throw 'the Ninja download did not produce ninja.exe' }
    Write-Good 'toolchain\ninja fetched'
}

# ---------------------------------------------------------------- 2. D3DX
Write-Head 'D3DX 9 (the client)'
$d3dx = Join-Path $toolchain 'd3dx\Lib\x64\d3dx9.lib'
if (Test-Path $d3dx) {
    Write-Good 'toolchain\d3dx is present'
} elseif ($SkipToolchain) {
    Write-Skip 'toolchain\d3dx is missing (-SkipToolchain)'
} else {
    & python -I (Join-Path $toolchain 'fetch_d3dx.py')
    if (-not (Test-Path $d3dx)) { throw 'the D3DX download did not produce d3dx9.lib' }
    Write-Good 'toolchain\d3dx fetched'
}

# ---------------------------------------------------------------- 3. keys from your originals
$clientRes = $null
$launcherRes = $null
if ($Originals) {
    Write-Head 'Resources from your own original binaries'
    # "powershell -File" hands a comma separated list over as one string: split it again.
    $Originals = @($Originals | ForEach-Object { $_ -split '[;,]' } |
                   ForEach-Object { $_.Trim() } | Where-Object { $_ })
    foreach ($o in $Originals) {
        if (-not (Test-Path $o)) { throw "-Originals folder not found: $o" }
    }
    $clientRes = Find-Original $Originals 'sro_client.exe'
    if ($clientRes) { Write-Good 'sro_client.exe supplies the client resources (CLIENT_RES)' }
    $launcherRes = Find-Original $Originals 'silkroad.exe'
    if ($launcherRes) { Write-Good 'silkroad.exe supplies the launcher resources (LAUNCHER_RES)' }
}

# ---------------------------------------------------------------- 4. toolchain\local.cmd
Write-Head 'toolchain\local.cmd'
$lines = New-Object System.Collections.ArrayList
[void]$lines.Add('@echo off')
[void]$lines.Add('rem Written by tools\setup.ps1. Machine specific, never committed.')
[void]$lines.Add('rem toolchain\env.cmd calls this file, so build.cmd and the IDE projects see the values.')
if ($clientRes)   { [void]$lines.Add("set `"CLIENT_RES=$clientRes`"") }
if ($launcherRes) { [void]$lines.Add("set `"LAUNCHER_RES=$launcherRes`"") }
$local = Join-Path $toolchain 'local.cmd'
Set-Content -Path $local -Value $lines -Encoding ASCII
Write-Good "written ($($lines.Count - 3) variable(s))"

# ---------------------------------------------------------------- 5. check
Write-Head 'Check'
if ($vs) {
    $env_cmd = Join-Path $toolchain 'env.cmd'
    $banner = (& cmd /c "call `"$env_cmd`" >nul && cl 2>&1" | Select-Object -First 1)
    if ($banner) { Write-Good $banner.Trim() } else { Write-Fail 'toolchain\env.cmd did not set up cl' }
}
Write-Host ''
Write-Host 'Build from the command line:' -ForegroundColor Cyan
Write-Host '    build.cmd                 the libraries'
Write-Host '    build.cmd servers         every server exe'
Write-Host '    build.cmd gameserver      SR_GameServer.exe'
Write-Host '    build.cmd gfxfilemanager launcher client'
Write-Host ''
Write-Host 'Or open OpenVSRO.sln in Visual Studio 2026 or Rider.' -ForegroundColor Cyan
foreach ($s in $summary) { Write-Host "Note: $s" -ForegroundColor Yellow }
