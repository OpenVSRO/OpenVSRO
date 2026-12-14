[CmdletBinding()]
param(
    [string]$SqlServer = '.\SQLSERVER',
    [string]$Database = 'SRO_VT_SHARD',
    [string]$ClientRoot = 'C:\Joymax_Bins_VT\Client',
    [switch]$Apply
)

$ErrorActionPreference = 'Stop'
$ClientRoot = (Resolve-Path -LiteralPath $ClientRoot).Path
$textRoot = Join-Path $ClientRoot 'Media\server_dep\silkroad\textdata'
$reportRoot = Join-Path (Split-Path $PSScriptRoot -Parent) 'build\x64\_Build\reports'
[void](New-Item -ItemType Directory -Force -Path $reportRoot)

$connection = [Data.SqlClient.SqlConnection]::new()
$settings = [Data.SqlClient.SqlConnectionStringBuilder]::new()
$settings['Data Source'] = $SqlServer
$settings['Initial Catalog'] = $Database
$settings['Integrated Security'] = $true
$connection.ConnectionString = $settings.ConnectionString
$command = $connection.CreateCommand()
$command.CommandText = @'
SELECT ID FROM dbo._RefObjCommon
WHERE TypeID1=3 AND TypeID2=1 AND TypeID3=14 AND TypeID4=1;

SELECT a.Service,a.ID,a.RefItemID,a.ItemOptLevel
INTO #DevilAbility
FROM dbo._RefAbilityByItemOptLevel a
JOIN dbo._RefObjCommon o ON o.ID=a.RefItemID
WHERE o.Service=1 AND a.Service=1 AND o.TypeID1=3 AND o.TypeID2=1 AND o.TypeID3=14 AND o.TypeID4=1;

SELECT Service,ID,RefItemID,ItemOptLevel FROM #DevilAbility ORDER BY RefItemID,ItemOptLevel;

SELECT s.Link,s.RefSkillID
FROM dbo._RefSkillByItemOptLevel s JOIN #DevilAbility a ON a.ID=s.Link
ORDER BY s.Link,s.RefSkillID;

SELECT m.Link,m.RefMagicOptID,m.MagicOptValue,m.TooltipType,COALESCE(NULLIF(m.TooltipCodename,''),'xxx')
FROM dbo._RefMagicOptByItemOptLevel m JOIN #DevilAbility a ON a.ID=m.Link
ORDER BY m.Link,m.RefMagicOptID,m.MagicOptValue;

SELECT k.* FROM dbo._RefSkill k WHERE k.Service=1 AND EXISTS (
    SELECT 1 FROM dbo._RefSkillByItemOptLevel s JOIN #DevilAbility a ON a.ID=s.Link WHERE s.RefSkillID=k.ID
) ORDER BY k.ID;
'@
$sets = [Data.DataSet]::new()
try {
    $adapter = [Data.SqlClient.SqlDataAdapter]::new($command)
    [void]$adapter.Fill($sets)
} finally {
    $connection.Dispose()
}

function Convert-ToMediaRows([Data.DataTable]$table) {
    foreach ($row in $table.Rows) {
        $fields = foreach ($field in $row.ItemArray) {
            if ($field -is [DBNull]) { throw 'A reference value is NULL.' }
            $value = [Convert]::ToString($field, [Globalization.CultureInfo]::InvariantCulture)
            if ($value -match '[\t\r\n]') { throw 'A reference value contains a media separator.' }
            $value
        }
        $fields -join "`t"
    }
}

$items = [Collections.Generic.HashSet[int]]::new()
foreach ($row in $sets.Tables[0].Rows) { [void]$items.Add([int]$row.ID) }
$ability = $sets.Tables[1]
if (!$ability.Rows.Count) { throw 'The database contains no active Devil Spirit ability tiers.' }
$tiers = [Collections.Generic.HashSet[string]]::new()
$activeLinks = [Collections.Generic.HashSet[int]]::new()
foreach ($row in $ability.Rows) {
    if ([int]$row.ItemOptLevel -ge 255) { throw "Reserved option level on ability $($row.ID)." }
    if (!$tiers.Add("$($row.RefItemID):$($row.ItemOptLevel)") -or !$activeLinks.Add([int]$row.ID)) {
        throw "Duplicate Devil Spirit ability tier or ID at $($row.ID)."
    }
}

$definitions = $sets.Tables[4]
if ($definitions.Columns.Count -ne 118 -or $definitions.Columns[3].ColumnName -ne 'Basic_Code' -or
    $definitions.Columns[68].ColumnName -ne 'Param1' -or $definitions.Columns[117].ColumnName -ne 'Param50') {
    throw 'Unexpected _RefSkill column layout.'
}
$skillIds = [Collections.Generic.HashSet[int]]::new()
foreach ($row in $definitions.Rows) {
    if ([int]$row.Param1 -eq 4) { throw "Skill $($row.ID) is a learned passive. Use a magic option for this bonus." }
    [void]$skillIds.Add([int]$row.ID)
}
foreach ($row in $sets.Tables[2].Rows) {
    if (!$skillIds.Contains([int]$row.RefSkillID)) {
        throw "Ability $($row.Link) references missing or inactive skill $($row.RefSkillID)."
    }
}

$abilityName = 'refabilitybyitemoptleveldata.txt'
$oldLinks = [Collections.Generic.HashSet[int]]::new($activeLinks)
$files = [ordered]@{}
$files[$abilityName] = @(foreach ($line in Get-Content -LiteralPath (Join-Path $textRoot $abilityName)) {
    $columns = $line.Split("`t")
    $id = 0
    $item = 0
    if ($columns.Count -ge 4 -and [int]::TryParse($columns[1], [ref]$id) -and
        [int]::TryParse($columns[2], [ref]$item) -and $items.Contains($item)) {
        [void]$oldLinks.Add($id)
        continue
    }
    $line
}) + @(Convert-ToMediaRows $ability)

foreach ($entry in @(
    @{File='refskillbyitemoptleveldata.txt';Table=2},
    @{File='refmagicoptbyitemoptleveldata.txt';Table=3}
)) {
    $files[$entry.File] = @(foreach ($line in Get-Content -LiteralPath (Join-Path $textRoot $entry.File)) {
        $link = 0
        if ([int]::TryParse($line.Split("`t")[0], [ref]$link) -and $oldLinks.Contains($link)) { continue }
        $line
    }) + @(Convert-ToMediaRows $sets.Tables[$entry.Table])
}

$overlayName = 'skilldata_refskill.txt'
$overlayPath = Join-Path $textRoot $overlayName
$files[$overlayName] = @(if (Test-Path -LiteralPath $overlayPath) {
    foreach ($line in Get-Content -LiteralPath $overlayPath) {
        $columns = $line.Split("`t")
        $id = 0
        if ($columns.Count -ge 4 -and [int]::TryParse($columns[1], [ref]$id) -and $skillIds.Contains($id)) { continue }
        $line
    }
}) + @(Convert-ToMediaRows $definitions)

$visualCodes = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($line in Get-Content -LiteralPath (Join-Path $textRoot 'charactervisualchange.txt')) {
    $columns = $line.Split("`t")
    if ($columns.Count -ge 21 -and $columns[0] -eq '1' -and $columns[3] -eq '3') {
        [void]$visualCodes.Add($columns[9])
    }
}
$missingVisuals = @(foreach ($row in $definitions.Rows) {
    if ([int]$row.Basic_Activity -eq 2 -and !$visualCodes.Contains([string]$row.Basic_Code)) {
        [string]$row.Basic_Code
    }
})

$stamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$stage = Join-Path $reportRoot "devil-media-$stamp"
[void](New-Item -ItemType Directory -Path $stage)
$backup = Join-Path $ClientRoot "_Backup\DevilMedia-$stamp"
if ($Apply) {
    $client = Get-CimInstance Win32_Process -Filter "Name='sro_client.exe'"
    if ($client.ExecutablePath -contains (Join-Path $ClientRoot 'sro_client.exe')) {
        throw 'Close the client before applying the media update.'
    }
    [void](New-Item -ItemType Directory -Path $backup -Force)
}
$installed = @()
try {
    foreach ($name in $files.Keys) {
        $output = Join-Path $stage $name
        [IO.File]::WriteAllLines($output, [string[]]$files[$name], [Text.Encoding]::Unicode)
        if (!$Apply) { continue }
        $path = Join-Path $textRoot $name
        $saved = Join-Path $backup $name
        if (Test-Path -LiteralPath $path) { [IO.File]::Replace($output, $path, $saved) }
        else { [IO.File]::Move($output, $path) }
        $installed += $name
    }
} catch {
    foreach ($name in $installed) {
        $path = Join-Path $textRoot $name
        $saved = Join-Path $backup $name
        if (Test-Path -LiteralPath $saved) { Copy-Item -LiteralPath $saved -Destination $path -Force }
        else { Move-Item -LiteralPath $path -Destination (Join-Path $stage $name) }
    }
    throw
}

[pscustomobject]@{
    ItemTiers=$ability.Rows.Count
    SkillLinks=$sets.Tables[2].Rows.Count
    MagicOptionLinks=$sets.Tables[3].Rows.Count
    SkillDefinitions=$definitions.Rows.Count
    ActiveSkillsWithoutVisualRules=$missingVisuals
    Applied=$Apply.IsPresent
    Output=if ($Apply) { $textRoot } else { $stage }
    Backup=if ($Apply) { $backup } else { $null }
} | ConvertTo-Json | Tee-Object -FilePath (Join-Path $reportRoot 'devil-media-sync.json')
