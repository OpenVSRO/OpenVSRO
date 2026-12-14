[CmdletBinding()]
param([ValidateSet('Check','Integrate','Abort')][string]$Action = 'Check')
. "$PSScriptRoot\common.ps1"
Assert-Development
if ($Action -eq 'Abort') { Invoke-Git merge --abort; exit 0 }
Invoke-Git fetch upstream
$base = Invoke-Git merge-base HEAD upstream/master
if (-not $base) { throw 'No common ancestor with upstream/master.' }
if ($Action -eq 'Check') {
    $reportDir = Join-Path $script:RepoRoot 'private\reviews'
    New-Item -ItemType Directory -Force $reportDir | Out-Null
    $report = Join-Path $reportDir 'upstream-review.txt'
    $head = Invoke-Git rev-parse HEAD
    $upstream = Invoke-Git rev-parse upstream/master
    $lines = @("Local: $head", "Upstream: $upstream", "Merge base: $base", '',
        'Incoming commits (patch-equivalent commits are omitted):')
    $statePath = Join-Path $PSScriptRoot 'upstream-state.json'
    if (Test-Path -LiteralPath $statePath) {
        $state = Get-Content -LiteralPath $statePath -Raw | ConvertFrom-Json
        $reviewed = [string]$state.reviewed_upstream
        if ($reviewed -notmatch '^[a-f0-9]{40}$') { throw 'Invalid reviewed upstream revision.' }
        $lines += @("Working-tree review checkpoint: $reviewed", "Status: $($state.status)",
            'This checkpoint does not replace a Git merge commit. Ancestry entries below may already be adapted locally.',
            '', 'Commits newer than the working-tree review checkpoint:')
        $lines += @(Invoke-Git log --oneline "$reviewed..upstream/master")
        $lines += @('', 'Full ancestry comparison:')
    }
    $lines += @(Invoke-Git log --cherry-pick --right-only --no-merges --oneline HEAD...upstream/master)
    $lines += @('', 'Patch equivalence: - means already applied, + means incoming:')
    $lines += @(Invoke-Git cherry HEAD upstream/master)
    $lines += @('', 'Incoming files:')
    $incoming = @(Invoke-Git diff --name-only "$base..upstream/master")
    $lines += $incoming
    $local = @(Invoke-Git diff --name-only "$base..HEAD")
    $lines += @('', 'Files changed on both sides (review before integration):')
    $lines += @($incoming | Where-Object { $local -contains $_ })
    $lines | Set-Content -LiteralPath $report -Encoding UTF8
    Get-Content -LiteralPath $report
    Write-Host "Review report: $report"
    exit 0
}
Assert-Clean
# Merge history once. Do not cherry-pick the same upstream fixes individually.
$backup = 'backup/before-upstream-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
Invoke-Git branch $backup HEAD
Write-Host "Recovery branch: $backup"
& git -C $script:RepoRoot merge --no-ff --no-commit upstream/master
if ($LASTEXITCODE) {
    throw 'Merge stopped. Resolve conflicts, review and build, then commit; or run Sync-Upstream.cmd -Action Abort.'
}
Write-Host 'Review git diff --cached and build before committing the integration. Nothing was pushed.'
