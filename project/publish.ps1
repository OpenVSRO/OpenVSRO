[CmdletBinding()]
param(
    [string]$Message,
    [string[]]$Paths,
    [switch]$PushOnly
)
$ErrorActionPreference = 'Stop'
$log = Join-Path ([IO.Path]::GetTempPath()) ('OpenVSRO-Publish-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '.log')
try { Start-Transcript -Path $log -ErrorAction Stop | Out-Null; Write-Host "Log: $log" } catch { Write-Warning 'Could not start log transcript.' }
$env:GIT_PAGER = 'cat'
$env:GIT_TERMINAL_PROMPT = '1'
function Invoke-Git {
    & git --no-pager @args
    if ($LASTEXITCODE -ne 0) { throw "Git failed (exit $LASTEXITCODE): $($args -join ' ')" }
}
try {
    $root = Invoke-Git -C $PSScriptRoot rev-parse --show-toplevel
    Push-Location -LiteralPath $root
    try {
        $target = 'https://github.com/TheRock2007/OpenVSRO.git'
        $branch = Invoke-Git symbolic-ref --quiet --short HEAD
        if ($branch -ne 'development') { throw "Expected development branch; current branch: $branch" }
        $destinations = @(Invoke-Git remote get-url --push --all origin)
        if ($destinations.Count -ne 1 -or $destinations[0] -notmatch '^(https://github\.com/|git@github\.com:|ssh://git@github\.com/)TheRock2007/OpenVSRO(?:\.git)?/?$') {
            throw "Unexpected origin push destination: $destinations. Expected $target"
        }
        foreach ($state in @('MERGE_HEAD','CHERRY_PICK_HEAD','REVERT_HEAD','rebase-merge','rebase-apply','sequencer')) {
            if (Test-Path -LiteralPath (Invoke-Git rev-parse --git-path $state)) { throw "Finish pending operation: $state" }
        }
        # Fetch from the actual publishing destination, not a potentially different fetch URL.
        $remoteRefs = @(Invoke-Git ls-remote --heads $target refs/heads/development)
        if ($remoteRefs.Count -gt 0) {
            Invoke-Git fetch --no-tags $target refs/heads/development
            & git merge-base --is-ancestor FETCH_HEAD HEAD
            if ($LASTEXITCODE -ne 0) { throw 'Remote development contains commits missing locally. Integrate them before publishing.' }
        }
        if (-not $PushOnly) {
            if (@(Invoke-Git diff --cached --name-only).Count -gt 0) {
                if ($Paths) { throw 'Existing staged changes with explicit -Paths. Run without -Paths to publish all changes.' }
                Write-Host 'Existing staged changes found. Including them in this publish.'
            }
            if (-not $Paths) { $Paths = @('.') }
            if ([string]::IsNullOrWhiteSpace($Message)) { $Message = 'Update source ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') }
            try {
                foreach ($path in $Paths) {
                    if ([IO.Path]::IsPathRooted($path) -or $path -match '[*?\[\]]|(^|[\\/])\.\.([\\/]|$)|^:') { throw "Invalid repository-relative path: $path" }
                    Invoke-Git -c core.safecrlf=false add -A -- ":(literal)$path"
                }
                $staged = @(Invoke-Git -c core.quotePath=false diff --cached --name-only --diff-filter=ACMRT)
                foreach ($file in $staged) {
                    if ($file -match '(?i)(^|/)(build|logs|private|runtime|node_modules|\.git)(/|$)|\.(cfg|ini|env|bak|mdf|ldf|dmp|key|pem|pfx)$|(^|/)\.env($|\.)') { throw "Protected file staged: $file. Add local files to .gitignore or use -Paths." }
                }
                if (@(Invoke-Git diff --cached --name-only).Count -gt 0) {
                    # CRLF is valid for legacy Windows source. Whitespace findings are advisory.
                    & git --no-pager -c core.whitespace=cr-at-eol diff --cached --check | Out-Null
                    if ($LASTEXITCODE -ne 0) { Write-Warning 'Whitespace findings are advisory; continuing.' }
                    Invoke-Git diff --cached --stat
                    Invoke-Git commit -m $Message
                } else { Write-Host 'No new changes to commit; publishing existing commits.' }
            } catch {
                Write-Host "Publish stopped. Staged and working files remain available for review."
                throw
            }
        }
        Invoke-Git push --set-upstream origin HEAD:refs/heads/development
        Write-Host 'Publish successful.' -ForegroundColor Green
    } finally { Pop-Location }
    $result = 0
} catch {
    Write-Host ("ERROR: " + $_.Exception.Message) -ForegroundColor Red
    $result = 1
} finally {
    try { Stop-Transcript | Out-Null } catch {}
    Write-Host "Log: $log"
}
exit $result
