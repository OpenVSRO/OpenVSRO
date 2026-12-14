[CmdletBinding()]
param(
    [ValidateSet('Prepare','Apply','ExpandAgents','Refresh','Deploy','Start','Stop','Status','VerifyRoutes','Rollback','PlanCount','SetCount')][string]$Action = 'Status',
    [string]$RuntimeRoot = 'C:\Joymax_Bins_VT\ServerFiles',
    [string]$SqlServer = '.\SQLSERVER',
    [string]$ShardDatabase = 'SRO_VT_SHARD',
    [string]$CertificationDatabase = 'SRO_VT_CERTIFICATION',
    [ValidateRange(1,8)][int]$Count = 8,
    [switch]$ValidateOnly
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
$RuntimeRoot = [IO.Path]::GetFullPath($RuntimeRoot).TrimEnd('\')
$stateRoot = Join-Path $RuntimeRoot 'cluster'
$manifestPath = Join-Path $stateRoot 'cluster.json'
$buildRoot = Join-Path $repo 'build\x64'
foreach ($database in @($ShardDatabase,$CertificationDatabase)) {
    if ($database -notmatch '^[A-Za-z0-9_]+$') { throw 'Invalid database identifier.' }
}
function Connect-ClusterSql {
    $connection = New-Object System.Data.SqlClient.SqlConnection "Server=$SqlServer;Database=$CertificationDatabase;Integrated Security=True;TrustServerCertificate=True"
    $connection.Open()
    return $connection
}
function Read-Table($connection,[string]$sql) {
    $command = $connection.CreateCommand()
    $command.CommandText = $sql
    $adapter = New-Object System.Data.SqlClient.SqlDataAdapter $command
    $table = New-Object System.Data.DataTable
    [void]$adapter.Fill($table)
    return ,$table
}
function Table-Rows($table) {
    $rows = @()
    foreach ($row in $table.Rows) {
        $item = [ordered]@{}
        foreach ($column in $table.Columns) {
            $item[$column.ColumnName] = if ($row[$column.ColumnName] -is [DBNull]) { $null } else { $row[$column.ColumnName] }
        }
        $rows += [pscustomobject]$item
    }
    return $rows
}
function Write-Json($path,$value) {
    $value | ConvertTo-Json -Depth 30 | Set-Content -LiteralPath $path -Encoding UTF8
}
function Read-Manifest {
    if (-not (Test-Path -LiteralPath $manifestPath)) { throw 'Run Configure-Cluster.cmd first.' }
    return Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
}
function Enabled-Count($manifest) {
    if ($manifest.PSObject.Properties['EnabledCount']) { return [int]$manifest.EnabledCount }
    return [int]$manifest.GameServers.Count
}
function Count-Plan($manifest,[int]$selected) {
    if (-not $manifest.Applied -or $manifest.GameServers.Count -lt $selected -or $manifest.AgentServers.Count -lt $selected) { throw 'The requested count exceeds the prepared cluster topology.' }
    return [pscustomobject]@{EnabledCount=$selected;GameServers=@($manifest.GameServers | Where-Object Index -le $selected);AgentServers=@($manifest.AgentServers | Where-Object Index -le $selected)}
}
function Set-ClusterCount {
    $manifest=Read-Manifest
    $plan=Count-Plan $manifest $Count
    $running=@(Get-CimInstance Win32_Process | Where-Object {
        $_.Name -in @('CertificationServer.exe','GlobalManager.exe','MachineManager.exe','DownloadServer.exe','GatewayServer.exe','FarmManager.exe','SR_ShardManager.exe','SR_GameServer.exe','AgentServer.exe') -and
        $_.ExecutablePath -and $_.ExecutablePath.StartsWith($RuntimeRoot+'\',[StringComparison]::OrdinalIgnoreCase)
    })
    if ($running.Count -and -not $ValidateOnly) { throw 'Stop the cluster, including CertificationServer, before changing the certified instance count.' }
    $script:SqlServer=[string]$manifest.SqlServer
    $script:CertificationDatabase=[string]$manifest.CertificationDatabase
    $script:ShardDatabase=[string]$manifest.ShardDatabase
    foreach($identifier in @($CertificationDatabase,$ShardDatabase)) { if($identifier -notmatch '^[A-Za-z0-9_]+$'){throw 'Invalid database identifier in cluster manifest.'} }
    $rootConfig=Join-Path $RuntimeRoot 'Server.cfg'
    $text=[IO.File]::ReadAllText($rootConfig)
    $options=@{GameServerCount=$Count;AgentServerCount=$Count;MyPort=$manifest.MachineManagerPort;MachineManagerAsWindowsApplication=1}
    foreach($instance in $plan.GameServers){$options["GameServer$($instance.Index)_Port"]=$instance.MyPort;$options["GameServer$($instance.Index)_Path"]='"'+$instance.Directory+'"'}
    foreach($instance in $plan.AgentServers){$options["AgentServer$($instance.Index)_Port"]=$instance.MyPort;$options["AgentServer$($instance.Index)_Path"]='"'+$instance.Directory+'"'}
    $block=Get-ModuleBlock $text 'MachineManager'
    $clean=[regex]::Replace($block,'(?im)^\s*(?:ProcessBody_\d+|(?:GameServer|AgentServer)(?:Count|\d+_(?:Port|Path)))\s+[^\r\n]*','')
    $text=Set-ModuleOptions ($text.Replace($block,$clean)) 'MachineManager' $options
    $connection=Connect-ClusterSql
    $transaction=$null;$saved=@();$committed=$false
    try {
        $bodies=@(Table-Rows (Read-Table $connection 'SELECT * FROM dbo.ServerBody ORDER BY ID'))
        $bindings=@(Table-Rows (Read-Table $connection "SELECT * FROM [$ShardDatabase].dbo._RefRegionBindAssocServer ORDER BY AreaName"))
        $owners=@($bindings | ForEach-Object {
            if([int]$_.AssocServer -lt 0 -or [int]$_.AssocServer -gt $manifest.GameServers.Count){throw 'A region is assigned outside the prepared GameServer range.'}
            [pscustomobject]@{AreaName=$_.AreaName;GameServerIndex=[int]$_.AssocServer}
        })
        foreach($instance in @($manifest.GameServers)+@($manifest.AgentServers)) {
            if(@($bodies | Where-Object ID -eq $instance.BodyID).Count -ne 1){throw "Missing certified body $($instance.BodyID)."}
        }
        $backup=''
        if(-not $ValidateOnly){
            $backup=Join-Path $RuntimeRoot ('_Backup\InstanceCount-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
            New-Item -ItemType Directory -Path $backup -Force | Out-Null
            Write-Json (Join-Path $backup 'ServerBody.json') $bodies
            Write-Json (Join-Path $backup 'RegionBindings.json') $bindings
            $index=0
            foreach($path in @($rootConfig,(Join-Path $stateRoot 'Server.cfg'),$manifestPath,(Join-Path $repo 'runtime\x64\Server.cfg'))){
                $exists=Test-Path -LiteralPath $path;$copy=Join-Path $backup ("file-$index.bak");$index++
                if($exists){Copy-Item -LiteralPath $path -Destination $copy -Force}
                $saved += [pscustomobject]@{Path=$path;Exists=$exists;Backup=$copy}
            }
            Write-Json (Join-Path $backup 'files.json') $saved
        }
        $transaction=$connection.BeginTransaction()
        Execute-Sql $connection $transaction "IF COL_LENGTH('dbo.ServerBody','OpenVSROEnabled') IS NULL ALTER TABLE dbo.ServerBody ADD OpenVSROEnabled bit NOT NULL CONSTRAINT DF_ServerBody_OpenVSROEnabled DEFAULT(1);"
        foreach($instance in @($manifest.GameServers)+@($manifest.AgentServers)){
            Execute-Sql $connection $transaction 'UPDATE dbo.ServerBody SET OpenVSROEnabled=@enabled WHERE ID=@id' @{'@enabled'=[int]([int]$instance.Index -le $Count);'@id'=[int]$instance.BodyID}
        }
        $check=$connection.CreateCommand();$check.Transaction=$transaction
        $ids=(@($manifest.GameServers)+@($manifest.AgentServers) | ForEach-Object { [int]$_.BodyID }) -join ','
        $check.CommandText="SELECT COUNT(*) FROM dbo.ServerBody WHERE ID IN ($ids) AND OpenVSROEnabled=1"
        if([int]$check.ExecuteScalar() -ne 2*$Count){throw 'Certification enabled count does not match the requested number.'}
        if($ValidateOnly){$transaction.Rollback();$transaction=$null;Write-Output "Validated $Count Agent/GameServer pairs in a rolled-back SQL transaction. Region ownership is preserved.";return}
        $manifest | Add-Member NoteProperty EnabledCount $Count -Force
        $manifest | Add-Member NoteProperty FullRegionOwners $owners -Force
        $manifest.PSObject.Properties.Remove('ActiveRegionOwners')
        Write-InstanceConfig $rootConfig $text
        Write-InstanceConfig (Join-Path $stateRoot 'Server.cfg') $text
        Write-InstanceConfig (Join-Path $repo 'runtime\x64\Server.cfg') $text
        Write-Json $manifestPath $manifest
        $transaction.Commit();$committed=$true
        Write-Output "Applied $Count certified AgentServers and $Count GameServers. Inactive bodies and cords are preserved. Backup: $backup"
    } catch {
        if($transaction -and -not $committed){try{$transaction.Rollback()}catch{}}
        if(-not $committed){foreach($file in $saved){if($file.Exists){Copy-Item -LiteralPath $file.Backup -Destination $file.Path -Force}}}
        throw
    } finally {$connection.Close()}
}
function Get-ModuleBlock([string]$text,[string]$module) {
    $match = [regex]::Match($text,'(?im)^\s*'+[regex]::Escape($module)+'\s*\{')
    if (-not $match.Success) { throw "Missing config section: $module" }
    $end = $match.Index + $match.Length
    $depth = 1
    while ($end -lt $text.Length -and $depth) {
        if ($text[$end] -eq '{') { $depth++ }
        if ($text[$end] -eq '}') { $depth-- }
        $end++
    }
    if ($depth) { throw "Unbalanced config section: $module" }
    return $text.Substring($match.Index,$end-$match.Index).Trim()
}
function Instance-Config([string]$text,[string]$module) {
    return '// Instance configuration. Shared assets are selected explicitly.' + [Environment]::NewLine +
        (Get-ModuleBlock $text 'Common') + [Environment]::NewLine + [Environment]::NewLine + (Get-ModuleBlock $text $module) + [Environment]::NewLine
}
function Write-InstanceConfig([string]$path,[string]$text) {
    $depth = 0
    $lines = foreach ($line in ($text -split '\r?\n')) {
        $value = $line.Trim()
        if (-not $value) { continue }
        $code = [regex]::Replace($value, '"[^"\r\n]*"|//.*$', '')
        $leadingClose = [regex]::Match($code, '^\s*(}+)').Groups[1].Length
        $indent = $depth - $leadingClose
        if ($indent -lt 0) { throw "Unbalanced configuration: $path" }
        ('    ' * $indent) + $value
        $depth += ([regex]::Matches($code, '{').Count - [regex]::Matches($code, '}').Count)
        if ($depth -lt 0) { throw "Unbalanced configuration: $path" }
    }
    if ($depth) { throw "Unbalanced configuration: $path" }
    [IO.File]::WriteAllText($path, ($lines -join "`r`n") + "`r`n", [Text.UTF8Encoding]::new($false))
}
function Set-ModuleOptions([string]$text,[string]$module,[hashtable]$values) {
    $match = [regex]::Match($text,'(?im)^\s*'+[regex]::Escape($module)+'\s*\{')
    if (-not $match.Success) { throw "Missing config section: $module" }
    $start = $match.Index + $match.Length
    $depth = 1
    $end = $start
    while ($end -lt $text.Length -and $depth) {
        if ($text[$end] -eq '{') { $depth++ }
        if ($text[$end] -eq '}') { $depth-- }
        $end++
    }
    if ($depth) { throw "Unbalanced config section: $module" }
    $body = $text.Substring($start,$end-$start-1)
    $orderedKeys = $values.Keys | Sort-Object @{Expression={
        if ($_ -eq 'GameServerCount') { return 0 }
        if ($_ -match '^GameServer(\d+)_(Port|Path)$') { return 1 + 2*[int]$Matches[1] + [int]($Matches[2] -eq 'Path') }
        if ($_ -eq 'AgentServerCount') { return 200000 }
        if ($_ -match '^AgentServer(\d+)_(Port|Path)$') { return 200001 + 2*[int]$Matches[1] + [int]($Matches[2] -eq 'Path') }
        return 400000
    }}, @{Expression={$_}}
    foreach ($key in $orderedKeys) {
        $body = [regex]::Replace($body,'(?im)^\s*'+[regex]::Escape($key)+'\s+[^\r\n]*','')
        $body += [Environment]::NewLine + '    ' + $key + ' ' + $values[$key] + [Environment]::NewLine
    }
    return $text.Substring(0,$start) + $body + $text.Substring($end-1)
}
function Copy-InstanceFiles([string]$destination,[string]$exe) {
    New-Item -ItemType Directory -Path $destination -Force | Out-Null
    Copy-Item -Force -LiteralPath (Join-Path $buildRoot "ServerFiles\$exe") -Destination $destination
    foreach ($name in @('GFXFileManager.dll','ServerFrameworkRes.dll','dbghelp.dll','AbuseFilter.txt','regioninfo.txt')) {
        $source = Join-Path $RuntimeRoot $name
        if (Test-Path -LiteralPath $source) { Copy-Item -Force -LiteralPath $source -Destination $destination }
    }
}
function Prepare-Cluster {
    foreach ($name in @('SR_GameServer.exe','SR_ShardManager.exe','GlobalManager.exe','FarmManager.exe','AgentServer.exe','MachineManager.exe')) {
        if (-not (Test-Path -LiteralPath (Join-Path $buildRoot "ServerFiles\$name"))) { throw "Build missing: $name" }
    }
    if (-not (Test-Path -LiteralPath (Join-Path $RuntimeRoot 'Data\navmesh\mapinfo.mfo'))) { throw 'Shared Data/navmesh/mapinfo.mfo is missing.' }
    if (-not (Test-Path -LiteralPath (Join-Path $RuntimeRoot 'Script\VIETNAM'))) { throw 'Shared Script/VIETNAM is missing.' }
    if (Test-Path -LiteralPath $manifestPath) {
        $existing = Read-Manifest
        if ($existing.Applied) { throw 'Cluster already applied. Use Start, Stop, Status or Rollback; preserve its original backup.' }
    }
    New-Item -ItemType Directory -Path $stateRoot -Force | Out-Null
    $connection = Connect-ClusterSql
    try {
        $bodies = @(Table-Rows (Read-Table $connection 'SELECT * FROM dbo.ServerBody ORDER BY ID'))
        $cords = @(Table-Rows (Read-Table $connection 'SELECT * FROM dbo.ServerCord ORDER BY ID'))
        $modules = @(Table-Rows (Read-Table $connection 'SELECT * FROM dbo.Module'))
        $machines = @(Table-Rows (Read-Table $connection 'SELECT * FROM dbo.ServerMachine'))
        $bindings = @(Table-Rows (Read-Table $connection "SELECT * FROM [$ShardDatabase].dbo._RefRegionBindAssocServer ORDER BY AreaName"))
        $regions = @(Table-Rows (Read-Table $connection "SELECT ContinentName,COUNT(*) RegionCount FROM [$ShardDatabase].dbo._RefRegion GROUP BY ContinentName"))
    } finally { $connection.Close() }
    $gameModule = @($modules | Where-Object Name -eq 'SR_GameServer')[0].ID
    $agentModule = @($modules | Where-Object Name -eq 'AgentServer')[0].ID
    $machineModule = @($modules | Where-Object Name -eq 'MachineManager')[0].ID
    $certModule = @($modules | Where-Object Name -eq 'Certification')[0].ID
    $originalGames = @($bodies | Where-Object ModuleID -eq $gameModule)
    if ($originalGames.Count -ne 1) { throw 'Initial setup expects one existing GameServer; refusing to replace a pre-existing cluster.' }
    $template = $originalGames[0]
    $agent = @($bodies | Where-Object { $_.ModuleID -eq $agentModule -and $_.ShardID -eq $template.ShardID })
    $manager = @($bodies | Where-Object { $_.ModuleID -eq $machineModule -and $_.MachineID -eq $template.MachineID })
    if ($agent.Count -ne 1 -or $manager.Count -ne 1) { throw 'Expected one public AgentServer and one MachineManager on this physical machine.' }
    $agent = $agent[0]; $manager = $manager[0]
    $cert = @($bodies | Where-Object ModuleID -eq $certModule)[0]
    $machine = @($machines | Where-Object ID -eq $template.MachineID)[0]
    $certMachine = @($machines | Where-Object ID -eq $cert.MachineID)[0]
    $mapping = @()
    foreach ($binding in $bindings) {
        $target = [int]$binding.AssocServer
        if ($target -lt 0 -or $target -gt 8) { throw "Area $($binding.AreaName) has an invalid GameServer index: $target" }
        $regionCount = @($regions | Where-Object ContinentName -eq $binding.AreaName)
        $mapping += [pscustomobject]@{AreaName=$binding.AreaName;OriginalIndex=[int]$binding.AssocServer;GameServerIndex=$target;RegionCount=if($regionCount.Count){[int]$regionCount[0].RegionCount}else{0}}
    }
    $nextID = 1 + [int](($bodies | Measure-Object ID -Maximum).Maximum)
    $instances = @()
    for ($index=1; $index -le 8; $index++) {
        $id = if ($index -eq 1) { [int]$template.ID } else { $allocated=$nextID; $nextID++; $allocated }
        $instances += [pscustomobject]@{
            Index=$index;BodyID=$id;MyPort=6421+$index;MachineID=[int]$template.MachineID
            MachineManagerBodyID=[int]$manager.ID;AgentBodyID=[int]$agent.ID
            Directory=(Join-Path $RuntimeRoot "ASGS\GameServer\GS$index")
        }
    }
    if (@($instances | Where-Object { $_.BodyID -lt 1 -or $_.MyPort -lt 1 }).Count -or
        @($instances.BodyID | Select-Object -Unique).Count -ne 8 -or @($instances.MyPort | Select-Object -Unique).Count -ne 8) {
        throw 'Instance IDs and ports must be eight nonzero unique values.'
    }
    $agentDirectory = Join-Path $RuntimeRoot 'ASGS\AgentServer\AG1'
    $manifest = [pscustomobject]@{
        Version=2;Architecture='AMD64';Applied=$false;RuntimeRoot=$RuntimeRoot;SqlServer=$SqlServer
        ShardDatabase=$ShardDatabase;CertificationDatabase=$CertificationDatabase
        PublicIP=$machine.PublicIP;PrivateIP=$machine.PrivateIP
        CertificationIP=$certMachine.PrivateIP;CertificationPort=32001;OriginalCertificationPort=[int]$cert.BindPort
        CertificationBodyID=[int]$cert.ID;GameModuleID=[int]$gameModule;GameTemplate=$template
        AgentBodyID=[int]$agent.ID;AgentPort=[int]$agent.BindPort;AgentDirectory=$agentDirectory
        MachineManagerBodyID=[int]$manager.ID;MachineManagerPort=[int]$manager.BindPort
        MachineManagerDirectory=$RuntimeRoot
        GameServers=$instances;RegionOwners=$mapping
        BackupDirectory='';OriginalBodies=$bodies;OriginalCords=$cords;OriginalBindings=$bindings
    }
    $config = Get-Content -LiteralPath (Join-Path $RuntimeRoot 'Server.cfg') -Raw
    # Preserve quoted values such as ftp:// addresses while removing comments.
    $config = [regex]::Replace($config, '"[^"\r\n]*"|//[^\r\n]*|/\*[\s\S]*?\*/', [Text.RegularExpressions.MatchEvaluator]{
        param($match)
        if ($match.Value.StartsWith('"')) { return $match.Value }
        return [Environment]::NewLine
    })
    $config = Set-ModuleOptions $config 'GlobalManager' @{Certification=('"'+$manifest.CertificationIP+'", '+$manifest.CertificationPort)}
    $machinePaths = @{}
    foreach ($instance in $instances) {
        Copy-InstanceFiles $instance.Directory 'SR_GameServer.exe'
        $instanceConfig = Set-ModuleOptions (Instance-Config $config 'SR_GameServer') 'SR_GameServer' @{
            MyPort=$instance.MyPort;GameServerIndex=$instance.Index
            MapDataPath=('"'+$RuntimeRoot+'"');ScriptDataPath=('"'+$RuntimeRoot+'"')
        }
        Write-InstanceConfig (Join-Path $instance.Directory 'Server.cfg') $instanceConfig
        $machinePaths["ProcessBody_$($instance.BodyID)"] = '"'+(Join-Path $instance.Directory 'SR_GameServer.exe')+'"'
    }
    Copy-InstanceFiles $agentDirectory 'AgentServer.exe'
    $agentConfig = Set-ModuleOptions (Instance-Config $config 'AgentServer') 'AgentServer' @{MyPort=$manifest.AgentPort}
    Write-InstanceConfig (Join-Path $agentDirectory 'Server.cfg') $agentConfig
    $machinePaths["ProcessBody_$($agent.ID)"] = '"'+(Join-Path $agentDirectory 'AgentServer.exe')+'"'
    foreach ($body in $bodies) {
        if ($body.MachineID -ne $template.MachineID -or $machinePaths.ContainsKey("ProcessBody_$($body.ID)")) { continue }
        $module = @($modules | Where-Object ID -eq $body.ModuleID)[0]
        if ($body.ModuleID -eq $machineModule) { continue }
        $machinePaths["ProcessBody_$($body.ID)"] = '"'+(Join-Path $RuntimeRoot ($module.Name+'.exe'))+'"'
    }
    Copy-InstanceFiles $manifest.MachineManagerDirectory 'MachineManager.exe'
    $machineConfig = Set-ModuleOptions (Instance-Config $config 'MachineManager') 'MachineManager' $machinePaths
    $machineConfig = Set-ModuleOptions $machineConfig 'MachineManager' @{MyPort=$manifest.MachineManagerPort}
    Write-InstanceConfig (Join-Path $manifest.MachineManagerDirectory 'Server.cfg') $machineConfig
    $rootConfig = Set-ModuleOptions $config 'MachineManager' $machinePaths
    $rootConfig = Set-ModuleOptions $rootConfig 'MachineManager' @{MyPort=$manifest.MachineManagerPort}
    $rootConfig = Set-ModuleOptions $rootConfig 'SR_GameServer' @{
        MyPort=$instances[0].MyPort;GameServerIndex=1;MapDataPath=('"'+$RuntimeRoot+'"');ScriptDataPath=('"'+$RuntimeRoot+'"')
    }
    $rootConfig = Set-ModuleOptions $rootConfig 'AgentServer' @{MyPort=$manifest.AgentPort}
    Set-Content -LiteralPath (Join-Path $stateRoot 'Server.cfg') -Value $rootConfig -Encoding ASCII
    $certDirectory = Join-Path $RuntimeRoot 'Certificate'
    New-Item -ItemType Directory -Path (Join-Path $certDirectory 'Config') -Force | Out-Null
    Copy-Item -Force -LiteralPath (Join-Path $buildRoot 'Certificate\CertificationServer.exe') -Destination $certDirectory
    [xml]$certificate = Get-Content -LiteralPath (Join-Path $RuntimeRoot 'cert_work\Config\Certification.xml') -Raw
    $root = $certificate.DocumentElement
    foreach ($node in @($root.SelectNodes('Billing|Listen|LocalSqlBridge'))) { [void]$root.RemoveChild($node) }
    $listen = $certificate.CreateElement('Listen')
    $listen.SetAttribute('IP',[string]$manifest.CertificationIP); $listen.SetAttribute('Port',[string]$manifest.CertificationPort)
    [void]$root.AppendChild($listen)
    $bridge = $certificate.CreateElement('LocalSqlBridge')
    $bridge.InnerText = Join-Path $PSScriptRoot 'certification_sql_bridge.ps1'
    [void]$root.AppendChild($bridge)
    $certificate.Save((Join-Path $certDirectory 'Config\Certification.xml'))
    Write-Json $manifestPath $manifest
    Refresh-ClusterLayout
    $mapping | Format-Table AreaName,GameServerIndex,RegionCount -AutoSize
    Write-Output "Prepared eight GameServers, one shared public AgentServer and body-specific MachineManager control: $manifestPath"
}
function Refresh-ClusterLayout {
    $manifest = Read-Manifest
    $active = @(Get-CimInstance Win32_Process | Where-Object {
        $_.Name -in @('MachineManager.exe','SR_GameServer.exe','AgentServer.exe') -and $_.ExecutablePath -and
        $_.ExecutablePath.StartsWith($RuntimeRoot+'\',[StringComparison]::OrdinalIgnoreCase)
    })
    if ($active.Count) { throw 'Stop the cluster before refreshing instance configuration.' }
    $configPath = Join-Path $RuntimeRoot 'Server.cfg'
    $config = [IO.File]::ReadAllText($configPath)
    $oldAgentDirectory = $manifest.AgentDirectory
    $manifest.AgentDirectory = Join-Path $RuntimeRoot 'ASGS\AgentServer\AG1'
    $manifest.MachineManagerDirectory = $RuntimeRoot
    if (-not $manifest.PSObject.Properties['AgentServers']) {
        $manifest | Add-Member NoteProperty AgentServers @([pscustomobject]@{Index=1;BodyID=$manifest.AgentBodyID;MyPort=$manifest.AgentPort;Directory=$manifest.AgentDirectory;GameServerBodyID=$manifest.GameServers[0].BodyID})
    }
    $enabled=Enabled-Count $manifest
    $options = @{GameServerCount=$enabled;AgentServerCount=$enabled;MyPort=$manifest.MachineManagerPort;MachineManagerAsWindowsApplication=1}
    foreach ($instance in @($manifest.GameServers | Where-Object Index -le $enabled)) {
        $options["GameServer$($instance.Index)_Port"] = $instance.MyPort
        $options["GameServer$($instance.Index)_Path"] = '"'+$instance.Directory+'"'
    }
    foreach ($agent in @($manifest.AgentServers | Where-Object Index -le $enabled)) {
        $options["AgentServer$($agent.Index)_Port"] = $agent.MyPort
        $options["AgentServer$($agent.Index)_Path"] = '"'+$agent.Directory+'"'
    }
    $block = Get-ModuleBlock $config 'MachineManager'
    $cleanBlock = [regex]::Replace($block,'(?im)^\s*(?:ProcessBody_\d+|(?:GameServer|AgentServer)(?:Count|\d+_(?:Port|Path)))\s+[^\r\n]*','')
    $config = $config.Replace($block,$cleanBlock)
    $config = Set-ModuleOptions $config 'MachineManager' $options
    $config = Set-ModuleOptions $config 'AgentServer' @{MyPort=$manifest.AgentServers[0].MyPort}
    Write-InstanceConfig $configPath $config
    Write-InstanceConfig (Join-Path $stateRoot 'Server.cfg') $config
    foreach ($agent in $manifest.AgentServers) {
        Copy-InstanceFiles $agent.Directory 'AgentServer.exe'
        $agentConfig = Set-ModuleOptions (Instance-Config $config 'AgentServer') 'AgentServer' @{MyPort=$agent.MyPort}
        Write-InstanceConfig (Join-Path $agent.Directory 'Server.cfg') $agentConfig
    }
    foreach ($instance in $manifest.GameServers) {
        $instanceConfig = Set-ModuleOptions (Instance-Config $config 'SR_GameServer') 'SR_GameServer' @{
            MyPort=$instance.MyPort;GameServerIndex=$instance.Index;MapDataPath=('"'+$RuntimeRoot+'"');ScriptDataPath=('"'+$RuntimeRoot+'"')
        }
        Write-InstanceConfig (Join-Path $instance.Directory 'Server.cfg') $instanceConfig
    }
    Write-Json $manifestPath $manifest
    Write-Output "Configured $($manifest.GameServers.Count) GameServers and $($manifest.AgentServers.Count) AgentServers using count, port and directory keys."
    Save-ClusterLayout $manifest
}
function Save-ClusterLayout($manifest) {
    $snapshot = Join-Path $repo 'runtime\x64\cluster'
    $layout = @()
    foreach ($instance in $manifest.GameServers) {
        $relative = "ASGS\GameServer\GS$($instance.Index)"
        $directory = Join-Path $snapshot $relative
        New-Item -ItemType Directory -Path $directory -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $instance.Directory 'Server.cfg') -Destination $directory -Force
        $layout += [pscustomobject]@{directory=$relative;executable='SR_GameServer.exe'}
    }
    foreach ($agent in $manifest.AgentServers) {
        $relative = "ASGS\AgentServer\AG$($agent.Index)"
        $directory = Join-Path $snapshot $relative
        New-Item -ItemType Directory -Path $directory -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $agent.Directory 'Server.cfg') -Destination $directory -Force
        $layout += [pscustomobject]@{directory=$relative;executable='AgentServer.exe'}
    }
    Write-Json (Join-Path $snapshot 'layout.json') $layout
    Copy-Item -LiteralPath (Join-Path $RuntimeRoot 'Server.cfg') -Destination (Join-Path $repo 'runtime\x64\Server.cfg') -Force
}
function Expand-AgentServers {
    $manifest = Read-Manifest
    if (-not $manifest.Applied) { throw 'Apply the GameServer topology first.' }
    if ($manifest.PSObject.Properties['AgentServers'] -and $manifest.AgentServers.Count -eq 8) { Refresh-ClusterLayout; return }
    Stop-Cluster
    $connection = Connect-ClusterSql
    $bodies = @(Table-Rows (Read-Table $connection 'SELECT * FROM dbo.ServerBody ORDER BY ID'))
    $cords = @(Table-Rows (Read-Table $connection 'SELECT * FROM dbo.ServerCord ORDER BY ID'))
    $template = @($bodies | Where-Object ID -eq $manifest.AgentBodyID)[0]
    $nextID = 1 + [int](($bodies | Measure-Object ID -Maximum).Maximum)
    $agents = @()
    for ($index=1; $index -le 8; $index++) {
        $id = if ($index -eq 1) { [int]$template.ID } else { $allocated=$nextID; $nextID++; $allocated }
        $agents += [pscustomobject]@{Index=$index;BodyID=$id;MyPort=4731+$index;Directory=(Join-Path $RuntimeRoot "ASGS\AgentServer\AG$index");GameServerBodyID=$manifest.GameServers[$index-1].BodyID}
    }
    $backup = Join-Path $RuntimeRoot ('_Backup\BeforeEightAgents-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    New-Item -ItemType Directory -Path $backup -Force | Out-Null
    Copy-Item -LiteralPath $manifestPath -Destination $backup -Force
    Copy-Item -LiteralPath (Join-Path $RuntimeRoot 'Server.cfg') -Destination $backup -Force
    Write-Json (Join-Path $backup 'bodies.json') $bodies
    Write-Json (Join-Path $backup 'cords.json') $cords
    $transaction = $connection.BeginTransaction()
    try {
        foreach ($agent in $agents) {
            if ($agent.Index -eq 1) {
                Execute-Sql $connection $transaction 'UPDATE dbo.ServerBody SET BindPort=@port WHERE ID=@id' @{'@port'=[int]$agent.MyPort;'@id'=[int]$agent.BodyID}
            } else {
                Execute-Sql $connection $transaction @'
SET IDENTITY_INSERT dbo.ServerBody ON;
INSERT dbo.ServerBody (ID,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,BindPort)
SELECT @id,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,@port FROM dbo.ServerBody WHERE ID=@template;
SET IDENTITY_INSERT dbo.ServerBody OFF;
'@ @{'@id'=[int]$agent.BodyID;'@port'=[int]$agent.MyPort;'@template'=[int]$template.ID}
                foreach ($cord in @($manifest.OriginalCords | Where-Object { $_.ChildID -eq $template.ID -and $_.ParentID -ne $manifest.GameTemplate.ID })) {
                    Execute-Sql $connection $transaction 'INSERT dbo.ServerCord (ChildID,ParentID,BindType) VALUES (@child,@parent,@bind)' @{'@child'=[int]$agent.BodyID;'@parent'=[int]$cord.ParentID;'@bind'=[int]$cord.BindType}
                }
            }
            # Every public agent must retain a route to every map owner during travel.
            foreach ($game in $manifest.GameServers) {
                Execute-Sql $connection $transaction @'
IF NOT EXISTS (SELECT 1 FROM dbo.ServerCord WHERE ChildID=@child AND ParentID=@parent)
INSERT dbo.ServerCord (ChildID,ParentID,BindType) VALUES (@child,@parent,1)
'@ @{'@child'=[int]$agent.BodyID;'@parent'=[int]$game.BodyID}
            }
        }
        $transaction.Commit()
    } catch { $transaction.Rollback(); throw } finally { $connection.Close() }
    $manifest | Add-Member NoteProperty AgentServers $agents -Force
    $manifest.AgentPort=$agents[0].MyPort
    $manifest.AgentDirectory=$agents[0].Directory
    for ($i=0; $i -lt 8; $i++) { $manifest.GameServers[$i].AgentBodyID=$agents[$i].BodyID }
    Write-Json $manifestPath $manifest
    Refresh-ClusterLayout
    Write-Output "Applied eight public AgentServer bodies on ports 4732..4739. Backup: $backup"
}
function Stop-Cluster {
    $names = @('SR_GameServer.exe','AgentServer.exe','SR_ShardManager.exe','FarmManager.exe','GatewayServer.exe','DownloadServer.exe','MachineManager.exe','GlobalManager.exe','CertificationServer.exe')
    $processes = @(Get-CimInstance Win32_Process | Where-Object { $_.Name -in $names -and $_.ExecutablePath -and $_.ExecutablePath.StartsWith($RuntimeRoot+'\',[StringComparison]::OrdinalIgnoreCase) })
    foreach ($name in $names) {
        foreach ($process in @($processes | Where-Object Name -eq $name)) {
            $running = Get-Process -Id $process.ProcessId -ErrorAction SilentlyContinue
            if ($running) {
                # Hidden server windows cannot receive Process.CloseMainWindow.
                # Do not wait once per instance when no close request was delivered.
                if (-not $running.CloseMainWindow() -or -not $running.WaitForExit(3000)) { Stop-Process -Id $running.Id -Force; Wait-Process -Id $running.Id -ErrorAction SilentlyContinue }
                Write-Output "Stopped $name PID $($process.ProcessId)"
            }
        }
    }
}
function Execute-Sql($connection,$transaction,[string]$sql,[hashtable]$parameters=@{}) {
    $command = $connection.CreateCommand(); $command.Transaction = $transaction
    $command.CommandText = $sql
    foreach ($key in $parameters.Keys) { [void]$command.Parameters.AddWithValue($key,$parameters[$key]) }
    [void]$command.ExecuteNonQuery()
}
function Apply-Cluster {
    $manifest = Read-Manifest
    if ($manifest.Applied) { throw 'Cluster is already applied.' }
    # Preserve both databases' relevant topology rows and the original runtime config.
    $backup = Join-Path $RuntimeRoot ('_Backup\Cluster-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
    New-Item -ItemType Directory -Path $backup | Out-Null
    Copy-Item -Force -LiteralPath (Join-Path $RuntimeRoot 'Server.cfg') -Destination $backup
    Write-Json (Join-Path $backup 'topology-before.json') $manifest
    foreach ($exe in @('GlobalManager.exe','MachineManager.exe','DownloadServer.exe','GatewayServer.exe','FarmManager.exe','SR_ShardManager.exe','SR_GameServer.exe','AgentServer.exe')) {
        Copy-Item -Force -LiteralPath (Join-Path $RuntimeRoot $exe) -Destination $backup
    }
    Stop-Cluster
    $connection = Connect-ClusterSql
    $transaction = $connection.BeginTransaction()
    try {
        Execute-Sql $connection $transaction 'UPDATE dbo.ServerBody SET BindPort=@port WHERE ID=@id' @{ '@port'=[int]$manifest.CertificationPort;'@id'=[int]$manifest.CertificationBodyID }
        Execute-Sql $connection $transaction 'SET IDENTITY_INSERT dbo.ServerBody ON'
        foreach ($instance in $manifest.GameServers) {
            if ($instance.Index -eq 1) {
                Execute-Sql $connection $transaction 'UPDATE dbo.ServerBody SET BindPort=@port WHERE ID=@id' @{ '@port'=[int]$instance.MyPort;'@id'=[int]$instance.BodyID }
            } else {
                Execute-Sql $connection $transaction @'
INSERT dbo.ServerBody (ID,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,BindPort)
SELECT @id,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,@port
FROM dbo.ServerBody WHERE ID=@template
'@ @{ '@id'=[int]$instance.BodyID;'@port'=[int]$instance.MyPort;'@template'=[int]$manifest.GameTemplate.ID }
            }
        }
        Execute-Sql $connection $transaction 'SET IDENTITY_INSERT dbo.ServerBody OFF'
        $pairs = @()
        foreach ($instance in $manifest.GameServers) {
            $pairs += ,@([int]$instance.BodyID,[int]$manifest.GameTemplate.CertifierID)
            $shard = @($manifest.OriginalBodies | Where-Object { $_.ModuleID -eq 7 -and $_.ShardID -eq $manifest.GameTemplate.ShardID })[0]
            $pairs += ,@([int]$instance.BodyID,[int]$shard.ID)
            $pairs += ,@([int]$manifest.AgentBodyID,[int]$instance.BodyID)
            foreach ($peer in @($manifest.GameServers | Where-Object Index -lt $instance.Index)) {
                $pairs += ,@([int]$instance.BodyID,[int]$peer.BodyID)
            }
        }
        foreach ($pair in $pairs) {
            Execute-Sql $connection $transaction @'
IF NOT EXISTS (SELECT 1 FROM dbo.ServerCord WHERE ChildID=@child AND ParentID=@parent)
INSERT dbo.ServerCord (ChildID,ParentID,BindType) VALUES (@child,@parent,1)
'@ @{ '@child'=[int]$pair[0];'@parent'=[int]$pair[1] }
        }
        $transaction.Commit()
    } catch {
        $transaction.Rollback()
        throw
    } finally { $connection.Close() }
    $manifest.Applied=$true; $manifest.BackupDirectory=$backup
    Write-Json $manifestPath $manifest
    Copy-Item -Force -LiteralPath (Join-Path $stateRoot 'Server.cfg') -Destination (Join-Path $RuntimeRoot 'Server.cfg')
    foreach ($exe in @('GlobalManager.exe','MachineManager.exe','DownloadServer.exe','GatewayServer.exe','FarmManager.exe','SR_ShardManager.exe','SR_GameServer.exe','AgentServer.exe')) {
        Copy-Item -Force -LiteralPath (Join-Path $buildRoot "ServerFiles\$exe") -Destination $RuntimeRoot
    }
    Write-Output "Applied the certification topology and retained SQL region ownership. Backup: $backup"
    Expand-AgentServers
}
function Start-Role([string]$exe,[string]$directory,[int]$port,[string]$ready='') {
    $path = Join-Path $directory $exe
    $existing = @(Get-CimInstance Win32_Process | Where-Object { $_.ExecutablePath -and $_.ExecutablePath.Equals($path,[StringComparison]::OrdinalIgnoreCase) })
    if ($existing.Count -gt 1) { throw "Multiple processes are using the same instance: $path" }
    if ($existing.Count) { $process = Get-Process -Id $existing[0].ProcessId }
    else {
        $window = if ($exe -eq 'CertificationServer.exe') { 'Hidden' } else { 'Normal' }
        $process = Start-Process -FilePath $path -WorkingDirectory $directory -WindowStyle $window -PassThru
    }
    Write-Output "Starting $exe PID $($process.Id) port $port directory $directory"
    $deadline = [DateTime]::UtcNow.AddSeconds(150)
    while ([DateTime]::UtcNow -lt $deadline) {
        $process.Refresh()
        if ($process.HasExited) { throw "$exe exited with code $($process.ExitCode)" }
        $listening = @(Get-NetTCPConnection -State Listen -LocalPort $port -ErrorAction SilentlyContinue | Where-Object OwningProcess -eq $process.Id)
        $readyNow = $ready -eq ''
        if ($ready) {
            $report = Join-Path $directory "Report\$exe-$($process.Id).txt"
            if (Test-Path -LiteralPath $report) { $readyNow = Select-String -LiteralPath $report -SimpleMatch $ready -Quiet }
        }
        if ($listening.Count -and $readyNow) { Write-Output "Ready: $exe PID $($process.Id)"; return }
        Start-Sleep -Milliseconds 300
    }
    throw "$exe did not become ready; inspect its instance Report directory."
}
function Deploy-Cluster {
    $manifest = Read-Manifest
    if (-not $manifest.Applied) { throw 'Apply the cluster topology first.' }
    $report = @(Get-ChildItem -LiteralPath (Join-Path $buildRoot '_Build\reports') -Filter '*complete*.json' |
        ForEach-Object { Get-Content -LiteralPath $_.FullName -Raw | ConvertFrom-Json } |
        Where-Object { $_.targets -contains 'complete' -and $_.architecture -eq 'x64' -and $_.success } |
        Sort-Object finished -Descending | Select-Object -First 1)
    if (-not $report.Count) {
        throw 'A successful complete AMD64 build is required before cluster deployment.'
    }
    $files = @()
    $manager = Join-Path $buildRoot 'ServerFiles\ServerManager.VSRO188.exe'
    if (Test-Path -LiteralPath $manager) {
        $files += [pscustomobject]@{Source=$manager;Target=(Join-Path $RuntimeRoot 'ServerManager.VSRO188.exe')}
    }
    foreach ($name in @('GlobalManager.exe','MachineManager.exe','DownloadServer.exe','GatewayServer.exe','FarmManager.exe','SR_ShardManager.exe','SR_GameServer.exe','AgentServer.exe','GFXFileManager.dll','ServerFrameworkRes.dll')) {
        $files += [pscustomobject]@{Source=(Join-Path $buildRoot "ServerFiles\$name");Target=(Join-Path $RuntimeRoot $name)}
    }
    foreach ($instance in $manifest.GameServers) {
        foreach ($name in @('SR_GameServer.exe','GFXFileManager.dll','ServerFrameworkRes.dll')) {
            $files += [pscustomobject]@{Source=(Join-Path $buildRoot "ServerFiles\$name");Target=(Join-Path $instance.Directory $name)}
        }
    }
    foreach ($agent in $manifest.AgentServers) {
        foreach ($name in @('AgentServer.exe','GFXFileManager.dll','ServerFrameworkRes.dll')) {
            $files += [pscustomobject]@{Source=(Join-Path $buildRoot "ServerFiles\$name");Target=(Join-Path $agent.Directory $name)}
        }
    }
    $files += [pscustomobject]@{Source=(Join-Path $buildRoot 'Certificate\CertificationServer.exe');Target=(Join-Path $RuntimeRoot 'Certificate\CertificationServer.exe')}
    foreach ($file in $files) {
        if (-not (Test-Path -LiteralPath $file.Source)) { throw "Missing package file: $($file.Source)" }
        if (-not ([IO.Path]::GetFullPath($file.Target)).StartsWith($RuntimeRoot+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Deployment escaped the runtime root.' }
    }
    Stop-Cluster
    $backup = Join-Path $RuntimeRoot ('_Backup\ClusterDeploy-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    foreach ($file in $files) {
        if (Test-Path -LiteralPath $file.Target) {
            $saved = Join-Path $backup $file.Target.Substring($RuntimeRoot.Length+1)
            New-Item -ItemType Directory -Path (Split-Path $saved -Parent) -Force | Out-Null
            Copy-Item -LiteralPath $file.Target -Destination $saved -Force
        }
    }
    try {
        foreach ($file in $files) {
            Copy-Item -LiteralPath $file.Source -Destination $file.Target -Force
            if ((Get-FileHash -LiteralPath $file.Source).Hash -ne (Get-FileHash -LiteralPath $file.Target).Hash) { throw "Deployment hash mismatch: $($file.Target)" }
        }
    } catch {
        foreach ($file in $files) {
            $saved = Join-Path $backup $file.Target.Substring($RuntimeRoot.Length+1)
            if (Test-Path -LiteralPath $saved) { Copy-Item -LiteralPath $saved -Destination $file.Target -Force }
        }
        throw
    }
    Save-ClusterLayout $manifest
    Write-Output "Deployed verified binaries and preserved every Server.cfg. Backup: $backup"
}
function Start-Cluster {
    $manifest = Read-Manifest
    if (-not $manifest.Applied) { throw 'Apply the prepared cluster first.' }
    Start-Role 'CertificationServer.exe' (Join-Path $RuntimeRoot 'Certificate') $manifest.CertificationPort
    Start-Role 'GlobalManager.exe' $RuntimeRoot 15880 'GlobalManager is initialized successfully'
    Start-Role 'MachineManager.exe' $manifest.MachineManagerDirectory $manifest.MachineManagerPort 'MachineManager is initialized successfully'
    Start-Role 'DownloadServer.exe' $RuntimeRoot 15881 'DownloadServer is initialized successfully'
    Start-Role 'GatewayServer.exe' $RuntimeRoot 15779 'GatewayServer is initialized successfully'
    Start-Role 'FarmManager.exe' $RuntimeRoot 15882 'FarmManager is initialized successfully'
    Start-Role 'SR_ShardManager.exe' $RuntimeRoot 15883 'SR_ShardManager is initialized successfully'
    $enabled=Enabled-Count $manifest
    foreach ($agent in @($manifest.AgentServers | Where-Object Index -le $enabled | Sort-Object Index)) {
        Start-Role 'AgentServer.exe' $agent.Directory $agent.MyPort 'AgentServer is initialized successfully'
    }
    foreach ($instance in @($manifest.GameServers | Where-Object Index -le $enabled | Sort-Object Index)) {
        Start-Role 'SR_GameServer.exe' $instance.Directory $instance.MyPort 'SR_GameServer is initialized successfully'
    }
    Wait-AgentRoutes
    Show-Status
}
function Wait-AgentRoutes {
    $manifest = Read-Manifest
    $enabled=Enabled-Count $manifest
    $activeAgents=@($manifest.AgentServers | Where-Object Index -le $enabled)
    $ports = @($manifest.GameServers | Where-Object Index -le $enabled | ForEach-Object { [int]$_.MyPort })
    $deadline = [DateTime]::UtcNow.AddSeconds(60)
    while ([DateTime]::UtcNow -lt $deadline) {
        $connections = @(Get-NetTCPConnection -State Established -ErrorAction SilentlyContinue)
        $processes = @(Get-CimInstance Win32_Process -Filter "Name='AgentServer.exe'")
        $ready = 0
        foreach ($agent in $activeAgents) {
            $path = Join-Path $agent.Directory 'AgentServer.exe'
            $owned = @($processes | Where-Object { $_.ExecutablePath -and $_.ExecutablePath.Equals($path,[StringComparison]::OrdinalIgnoreCase) })
            if ($owned.Count -ne 1) { continue }
            $id = [int]$owned[0].ProcessId
            $links = @($connections | Where-Object { $_.OwningProcess -eq $id -and [int]$_.RemotePort -in $ports } | Select-Object -ExpandProperty RemotePort -Unique)
            if ($links.Count -eq $ports.Count) { $ready++ }
        }
        if ($ready -eq $activeAgents.Count) {
            Write-Output "Verified $ready AgentServers, each connected to all $($ports.Count) GameServer ports."
            return
        }
        Start-Sleep -Milliseconds 300
    }
    throw 'Agent-to-GameServer routes did not stabilize; inspect instance reports.'
}
function Show-Status {
    $manifest = Read-Manifest
    $connections = @(Get-NetTCPConnection -State Established -ErrorAction SilentlyContinue)
    $gamePorts = @($manifest.GameServers | ForEach-Object { [int]$_.MyPort })
    $status = @()
    foreach ($instance in $manifest.GameServers) {
        $path = Join-Path $instance.Directory 'SR_GameServer.exe'
        $processes = @(Get-CimInstance Win32_Process -Filter "Name='SR_GameServer.exe'" | Where-Object { $_.ExecutablePath -and $_.ExecutablePath.Equals($path,[StringComparison]::OrdinalIgnoreCase) })
        $pidValue = if($processes.Count){[int]$processes[0].ProcessId}else{0}
        $report = Join-Path $instance.Directory "Report\SR_GameServer.exe-$pidValue.txt"
        $initialized = $false; $overlaps = 0
        if (Test-Path -LiteralPath $report) {
            $initialized = Select-String -LiteralPath $report -SimpleMatch 'SR_GameServer is initialized successfully' -Quiet
            $overlaps = @(Select-String -LiteralPath $report -SimpleMatch 'local overlap job exception').Count
        }
        $status += [pscustomobject]@{
            Index=$instance.Index;BodyID=$instance.BodyID;MyPort=$instance.MyPort;PID=$pidValue
            Initialized=$initialized;OverlapExceptions=$overlaps;AgentBodyID=$instance.AgentBodyID;MachineManagerBodyID=$instance.MachineManagerBodyID
        }
    }
    $status | Format-Table -AutoSize
    Write-Json (Join-Path $stateRoot 'status.json') $status
    $agents = @()
    if ($manifest.PSObject.Properties['AgentServers']) {
        foreach ($instance in $manifest.AgentServers) {
            $path = Join-Path $instance.Directory 'AgentServer.exe'
            $processes = @(Get-CimInstance Win32_Process -Filter "Name='AgentServer.exe'" | Where-Object { $_.ExecutablePath -and $_.ExecutablePath.Equals($path,[StringComparison]::OrdinalIgnoreCase) })
            $pidValue = if ($processes.Count) { [int]$processes[0].ProcessId } else { 0 }
            $report = Join-Path $instance.Directory "Report\AgentServer.exe-$pidValue.txt"
            $initialized = (Test-Path -LiteralPath $report) -and (Select-String -LiteralPath $report -SimpleMatch 'AgentServer is initialized successfully' -Quiet)
            $owned = @($connections | Where-Object OwningProcess -eq $pidValue)
            $gameLinks = @($owned | Where-Object { [int]$_.RemotePort -in $gamePorts } | Select-Object -ExpandProperty RemotePort -Unique).Count
            $routingErrors = 0
            if (Test-Path -LiteralPath $report) {
                $routingErrors = @(Select-String -LiteralPath $report -Pattern 'Ambiguous incoming|FindServerCordToRouteServer Failed|server cord already established').Count
            }
            $agents += [pscustomobject]@{AgentIndex=$instance.Index;BodyID=$instance.BodyID;MyPort=$instance.MyPort;PID=$pidValue;Initialized=$initialized;GameLinks=$gameLinks;RoutingErrors=$routingErrors;GameServerBodyID=$instance.GameServerBodyID}
        }
    }
    $agents | Format-Table -AutoSize
    Write-Json (Join-Path $stateRoot 'agents-status.json') $agents
}
function Rollback-Cluster {
    $manifest = Read-Manifest
    if (-not $manifest.Applied -or -not $manifest.BackupDirectory) { throw 'No applied cluster backup exists.' }
    Stop-Cluster
    $connection = Connect-ClusterSql
    $transaction = $connection.BeginTransaction()
    try {
        foreach ($instance in @($manifest.GameServers | Where-Object Index -gt 1)) {
            Execute-Sql $connection $transaction 'DELETE dbo.ServerCord WHERE ChildID=@id OR ParentID=@id; DELETE dbo.ServerBody WHERE ID=@id AND ModuleID=@module' @{
                '@id'=[int]$instance.BodyID;'@module'=[int]$manifest.GameModuleID
            }
        }
        if ($manifest.PSObject.Properties['AgentServers']) {
            foreach ($agent in @($manifest.AgentServers | Where-Object Index -gt 1)) {
                Execute-Sql $connection $transaction 'DELETE dbo.ServerCord WHERE ChildID=@id OR ParentID=@id; DELETE dbo.ServerBody WHERE ID=@id' @{'@id'=[int]$agent.BodyID}
            }
        }
        foreach ($agent in @($manifest.OriginalBodies | Where-Object ID -eq $manifest.AgentBodyID)) {
            Execute-Sql $connection $transaction 'UPDATE dbo.ServerBody SET BindPort=@port WHERE ID=@id' @{'@id'=[int]$agent.ID;'@port'=[int]$agent.BindPort}
        }
        foreach ($body in @($manifest.OriginalBodies | Where-Object { $_.ID -eq $manifest.GameTemplate.ID -or $_.ID -eq $manifest.CertificationBodyID })) {
            Execute-Sql $connection $transaction 'UPDATE dbo.ServerBody SET BindPort=@port WHERE ID=@id' @{ '@port'=[int]$body.BindPort;'@id'=[int]$body.ID }
        }
        if ($manifest.Version -eq 1) {
            foreach ($owner in $manifest.OriginalBindings) {
                Execute-Sql $connection $transaction "UPDATE [$ShardDatabase].dbo._RefRegionBindAssocServer SET AssocServer=@index WHERE AreaName=@area" @{
                    '@index'=[int]$owner.AssocServer;'@area'=[string]$owner.AreaName
                }
            }
        }
        $transaction.Commit()
    } catch { $transaction.Rollback(); throw } finally { $connection.Close() }
    foreach ($file in Get-ChildItem -LiteralPath $manifest.BackupDirectory -File | Where-Object Extension -in '.cfg','.exe') {
        Copy-Item -Force -LiteralPath $file.FullName -Destination $RuntimeRoot
    }
    $manifest.Applied=$false
    Write-Json $manifestPath $manifest
    Write-Output 'Restored the original topology, region owners, core binaries and root configuration. Generated instance folders and reports were preserved.'
}
switch ($Action) {
    PlanCount { Count-Plan (Read-Manifest) $Count | ConvertTo-Json -Depth 12 }
    SetCount { Set-ClusterCount }
    Prepare { Prepare-Cluster }
    Apply { Apply-Cluster }
    Refresh { Refresh-ClusterLayout }
    ExpandAgents { Expand-AgentServers }
    Deploy { Deploy-Cluster }
    Start { Start-Cluster }
    Stop { Stop-Cluster }
    Status { Show-Status }
    VerifyRoutes { Wait-AgentRoutes; Show-Status }
    Rollback { Rollback-Cluster }
}
