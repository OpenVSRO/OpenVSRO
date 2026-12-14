param([string]$ClientDirectory = 'C:\Joymax_Bins_VT\Client')
$ErrorActionPreference = 'Stop'
$sourceRoot = Split-Path $PSScriptRoot -Parent
$executable = Join-Path $sourceRoot 'build\x64\Client\sro_client.exe'
$particles = Join-Path $ClientDirectory 'Particles'
$reportDirectory = Join-Path $ClientDirectory 'Report'
New-Item -ItemType Directory -Path $reportDirectory -Force | Out-Null
$manifest = Join-Path $reportDirectory 'EffectManifest.txt'
$root = (Resolve-Path $particles).Path.TrimEnd('\') + '\'
$files = @(Get-ChildItem -LiteralPath $particles -Recurse -Filter '*.efp' -File | Sort-Object FullName)
$files | ForEach-Object { $_.FullName.Substring($root.Length) } | Set-Content -LiteralPath $manifest -Encoding ascii
Write-Host "Checking $($files.Count) particle effects. Report: $reportDirectory\EffectCheck.txt"
$process = Start-Process -FilePath $executable -WorkingDirectory $ClientDirectory -ArgumentList @('--effect-render-list', ('"' + $manifest + '"')) -WindowStyle Hidden -PassThru
$process.WaitForExit()
Write-Host "Effect check exit code: $($process.ExitCode). PASS means runtime execution; PARTIAL means missing resources or a failed draw."
exit $process.ExitCode
