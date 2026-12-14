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
function Get-LargeOutgoingBlobs([string]$Base) {
    $objects = @(Invoke-Git rev-list --objects "$Base..HEAD")
    if ($objects.Count -eq 0) { return }
    # Send only object IDs to Git; filenames and their encodings are irrelevant.
    $ids = @($objects | ForEach-Object { ($_ -split ' ', 2)[0] })
    $details = @($ids | & git --no-pager cat-file '--batch-check=%(objectname) %(objecttype) %(objectsize)')
    if ($LASTEXITCODE -ne 0 -or $details.Count -ne $ids.Count) { throw 'Could not inspect outgoing Git objects.' }
    $large = @{}
    foreach ($line in $details) {
        if ($line -notmatch '^([0-9a-f]+) (blob|tree|commit|tag) ([0-9]+)$') { throw "Unexpected Git object information: $line" }
        if ($Matches[2] -eq 'blob' -and [long]$Matches[3] -gt 104857600) { $large[$Matches[1]] = [long]$Matches[3] }
    }
    foreach ($entry in $objects) {
        $parts = $entry -split ' ', 2
        if ($large.ContainsKey($parts[0])) {
            [pscustomobject]@{ Id = $parts[0]; Size = $large[$parts[0]]; Path = $(if ($parts.Count -eq 2) { $parts[1] } else { '' }) }
        }
    }
}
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
        if ($remoteRefs.Count -ne 1) { throw 'Expected existing remote development branch.' }
        if ($remoteRefs.Count -gt 0) {
            Invoke-Git fetch --no-tags $target refs/heads/development
            $base = Invoke-Git rev-parse FETCH_HEAD
            & git merge-base --is-ancestor $base HEAD
            if ($LASTEXITCODE -ne 0) { throw 'Remote development contains commits missing locally. Integrate them before publishing.' }
        }
        if (-not $PushOnly) {
            if (@(Invoke-Git diff --cached --name-only).Count -gt 0) {
                if ($Paths) { throw 'Existing staged changes with explicit -Paths. Run without -Paths to publish all changes.' }
                Write-Host 'Existing staged changes found. Including them in this publish.'
            }
            if (-not $Paths) {
                $Paths = @('.')
                $ignore = Join-Path $root '.gitignore'
                $rule = '/SRC_VSRO_188.zip'
                if (-not (Test-Path -LiteralPath $ignore) -or -not (@(Get-Content -LiteralPath $ignore) -contains $rule)) {
                    [IO.File]::AppendAllText($ignore, "`r`n$rule`r`n", [System.Text.UTF8Encoding]::new($false))
                }
                Invoke-Git rm --cached --ignore-unmatch -- SRC_VSRO_188.zip
            }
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
                    Invoke-Git diff --cached --shortstat
                    Invoke-Git commit -m $Message
                } else { Write-Host 'No new changes to commit; publishing existing commits.' }
            } catch {
                Write-Host "Publish stopped. Staged and working files remain available for review."
                throw
            }
        }
        Write-Host 'Checking all unpublished Git objects before push...'
        $large = @(Get-LargeOutgoingBlobs $base)
        if ($large.Count -gt 0) {
            foreach ($blob in $large) { Write-Warning ("Oversized outgoing blob: {0} ({1:N2} MiB)" -f $blob.Path, ($blob.Size / 1MB)) }
            if ($PushOnly -or ($Paths -and ($Paths.Count -ne 1 -or $Paths[0] -ne '.'))) { throw 'Run normal full publish to repair the archive history.' }
            if (@($large | Where-Object { $_.Path -cne 'SRC_VSRO_188.zip' }).Count -gt 0) { throw 'Other oversized files found. Review them before publishing.' }
            if (@(Invoke-Git ls-tree HEAD -- SRC_VSRO_188.zip).Count -gt 0) { throw 'Archive is still present in the final source tree.' }
            if (@(Invoke-Git diff --cached --name-only).Count -gt 0) { throw 'Unexpected staged changes before history repair.' }
            $oldHead = Invoke-Git rev-parse HEAD
            $tree = Invoke-Git rev-parse 'HEAD^{tree}'
            $backup = 'backup/publish-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
            Invoke-Git branch $backup $oldHead
            Write-Host "Local backup created: $backup"
            # Rebuild only unpublished history, with exactly the same final tree.
            # Do not move HEAD until a replacement commit exists.
            $newHead = Invoke-Git commit-tree $tree -p $base -m ('Update OpenVSRO source ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))
            if ((Invoke-Git rev-parse "${newHead}^{tree}") -ne $tree) { throw 'Replacement tree mismatch.' }
            if ((Invoke-Git rev-parse HEAD) -ne $oldHead) { throw 'HEAD changed during repair.' }
            Invoke-Git reset --soft $newHead
            if (@(Get-LargeOutgoingBlobs $base).Count -gt 0) { throw 'Oversized objects remain after repair; push cancelled.' }
            Write-Host 'Unpublished archive history repaired. Final source tree preserved.' -ForegroundColor Green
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
