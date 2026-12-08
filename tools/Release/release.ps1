# Publishes a release of the rewrite on the public repo (OpenVSRO/OpenVSRO).
#
#   powershell -ExecutionPolicy Bypass -File Tools\Release\release.ps1 [-Version v0.0.2] [-Clean] [-NoBuild]
#                                        [-Obfuscator <exe>] [-ObfuscatorArgs '...'] [-NoAssets] [-DryRun]
#
# A release builds the servers (normal LTCG build) from the private HEAD and attaches the 8 exes built from it,
# one asset each (no zip, no manifest, no config / data). PDBs are never attached (public repo gets no debug
# symbols). GitHub adds the source archives.
#
# Version: -Version if given, else a vX.Y.Z tag on the private HEAD, else the highest vX.Y.Z of the public
# releases and the local tags with the patch number + 1 (v0.0.1 when there is none). The tag is set on the
# private HEAD and pushed to the private remote; the public release gets the same tag on the public default
# branch HEAD.
#
# Obfuscation: -Obfuscator <exe> (or env OPENSRO_OBFUSCATOR) runs that tool on every built exe in place before
# zipping; -ObfuscatorArgs is its argument template ('{in}' = the exe path, default '{in}'). No native
# obfuscator ships here (VMProtect / Themida are separate commercial tools); without one the step is skipped
# with a warning. Point it at your own tool. No certify or silk key is compiled in (the servers read them from
# Server.cfg), so a binary release does not publish them. The .github/workflows/build.yml workflow publishes a
# release the same way after every push to master.
param(
    [string]$Version,
    [switch]$Clean,
    [switch]$NoBuild,
    [string]$Obfuscator = $env:OPENSRO_OBFUSCATOR,
    [string]$ObfuscatorArgs = '{in}',
    [switch]$NoAssets,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'

$PublicRepo = 'OpenVSRO/OpenVSRO'
$PrivateRemote = 'private'
$Root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$Gh = (Get-Command gh -ErrorAction SilentlyContinue).Source
if (-not $Gh) { $Gh = 'C:\Program Files\GitHub CLI\gh.exe' }
if (-not (Test-Path $Gh)) { throw 'GitHub CLI (gh) not found' }

function Git { $ErrorActionPreference = 'Continue'; & git.exe -C $Root @args; if ($LASTEXITCODE) { throw "git $args failed" } }
function Gh { $ErrorActionPreference = 'Continue'; & $Gh @args; if ($LASTEXITCODE) { throw "gh $args failed" } }
function SemVer([string]$Tag) {
    if ($Tag -match '^v(\d+)\.(\d+)\.(\d+)$') { return [version]"$($Matches[1]).$($Matches[2]).$($Matches[3])" }
    return $null
}

# version
$Head = (Git rev-parse HEAD)
if (-not $Version) {
    $Version = Git tag --points-at HEAD | Where-Object { SemVer $_ } | Sort-Object { SemVer $_ } | Select-Object -Last 1
}
if (-not $Version) {
    $Known = @(Git tag) + @(Gh release list --repo $PublicRepo --limit 1000 --json tagName --jq '.[].tagName')
    $Last = $Known | Where-Object { SemVer $_ } | Sort-Object { SemVer $_ } | Select-Object -Last 1
    if ($Last) { $v = SemVer $Last; $Version = "v$($v.Major).$($v.Minor).$($v.Build + 1)" } else { $Version = 'v0.0.1' }
}
if (-not (SemVer $Version)) { throw "version '$Version' is not vX.Y.Z" }
& cmd /c "`"$Gh`" release view $Version --repo $PublicRepo >nul 2>&1"
if ($LASTEXITCODE -eq 0) { throw "public release $Version already exists" }
$Dirty = Git status --porcelain --untracked-files=no
Write-Host "release $Version from private $($Head.Substring(0, 8))$(if ($Dirty) { ' (working tree has changes)' })"

# build
if (-not $NoBuild) {
    Write-Host 'Build.ps1 -Target release'
    if (-not $DryRun) {
        & (Join-Path $Root 'Build.ps1') -Target release -NoOriginals -Clean:$Clean
    }
}

# assets: exe + manifest zip only (never PDBs)
$Assets = @()
if (-not $NoAssets) {
    $Bin = Join-Path $Root 'dist_out\server'
    $ReleaseExeNames = @(
        'AgentServer.exe', 'DownloadServer.exe', 'FarmManager.exe', 'GatewayServer.exe',
        'GlobalManager.exe', 'MachineManager.exe', 'SR_GameServer.exe', 'SR_ShardManager.exe'
    )
    $Exes = @($ReleaseExeNames | ForEach-Object {
        $path = Join-Path $Bin $_
        if (Test-Path -LiteralPath $path) { Get-Item -LiteralPath $path }
    })
    if (-not $Exes) { throw 'dist_out\server has no exe; drop -NoBuild' }
    $HeadTime = [DateTimeOffset]::FromUnixTimeSeconds([long](Git log -1 --format=%ct)).LocalDateTime
    $Old = $Exes | Where-Object { $_.LastWriteTime -lt $HeadTime }
    if ($Old -and $NoBuild) { Write-Warning "older than HEAD: $($Old.Name -join ', ') (drop -NoBuild)" }

    # obfuscation (optional, in place, before zipping)
    if ($Obfuscator) {
        if (-not (Get-Command $Obfuscator -ErrorAction SilentlyContinue)) { throw "obfuscator not found: $Obfuscator" }
        foreach ($exe in $Exes) {
            $a = $ObfuscatorArgs -replace '\{in\}', $exe.FullName
            Write-Host "obfuscate $($exe.Name)"
            if (-not $DryRun) {
                & cmd /c "`"$Obfuscator`" $a"
                if ($LASTEXITCODE) { throw "obfuscator failed on $($exe.Name) (exit $LASTEXITCODE)" }
            }
        }
    } else {
        Write-Warning 'no obfuscator (-Obfuscator / OPENSRO_OBFUSCATOR); exes shipped as built'
    }

    # the exes are attached individually: no zip, no manifest, no config / data
    $Assets = @($Exes.FullName)
    Write-Host "assets: $($Exes.Name -join ', ')"
}

if ($DryRun) { Write-Host 'dry run: no tag, no release'; return }

# tag on the private HEAD
if (-not (Git tag --points-at HEAD | Where-Object { $_ -eq $Version })) { Git tag $Version HEAD }
Git push $PrivateRemote "refs/tags/$Version"

# public release on the default branch HEAD
$Branch = Gh repo view $PublicRepo --json defaultBranchRef --jq .defaultBranchRef.name
Gh release create $Version @Assets --repo $PublicRepo --target $Branch --title $Version --generate-notes
Write-Host "https://github.com/$PublicRepo/releases/tag/$Version"
