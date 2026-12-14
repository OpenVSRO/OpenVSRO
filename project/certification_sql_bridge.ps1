[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$ConfigPath,
    [ValidateSet('Export','Update')][string]$Operation='Export',
    [int]$ShardID=0,
    [string]$NameHex='',
    [int]$MaxUser=-1
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
[Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)
[xml]$config = Get-Content -LiteralPath $ConfigPath -Raw
$connection = New-Object System.Data.SqlClient.SqlConnection ([string]$config.DocumentElement.CertificationConnectionString)
function Rows([string]$sql,[hashtable]$fields) {
    $command=$connection.CreateCommand(); $command.CommandText=$sql
    $adapter=New-Object System.Data.SqlClient.SqlDataAdapter $command
    $table=New-Object System.Data.DataTable
    [void]$adapter.Fill($table)
    $result=@()
    foreach ($row in $table.Rows) {
        $item=[ordered]@{}
        foreach ($key in $fields.Keys) {
            $source=[string]$fields[$key]
            if ($source -eq '#zero') { $item[$key]=0 }
            elseif ($row[$source] -is [DBNull]) {
                $item[$key]=if($source -in @('DBConfig','LogDBConfig','Name','PublicIP','PrivateIP')){''}else{0}
            } else { $item[$key]=$row[$source] }
        }
        $result += [pscustomobject]$item
    }
    return $result
}
try {
    $connection.Open()
    if ($Operation -eq 'Update') {
        if ($ShardID -lt 1 -or $ShardID -gt 65535) { throw 'Invalid shard ID.' }
        $command=$connection.CreateCommand()
        [void]$command.Parameters.AddWithValue('@id',$ShardID)
        if ($NameHex) {
            if ($NameHex -notmatch '^(?:[0-9a-fA-F]{2}){1,256}$') { throw 'Invalid encoded shard name.' }
            $bytes=New-Object byte[] ($NameHex.Length/2)
            for ($i=0;$i -lt $bytes.Length;$i++) { $bytes[$i]=[Convert]::ToByte($NameHex.Substring(2*$i,2),16) }
            $name=[Text.Encoding]::UTF8.GetString($bytes)
            $command.CommandText='UPDATE dbo.Shard SET Name=@value WHERE ID=@id'
            [void]$command.Parameters.AddWithValue('@value',$name)
        } else {
            if ($MaxUser -lt 0 -or $MaxUser -gt 32767) { throw 'Invalid shard user limit.' }
            $command.CommandText='UPDATE dbo.Shard SET MaxUser=@value WHERE ID=@id'
            [void]$command.Parameters.AddWithValue('@value',$MaxUser)
        }
        Write-Output ([string]$command.ExecuteNonQuery())
        exit 0
    }
    $topology=[ordered]@{
        modules=@(Rows 'SELECT ID,Name FROM dbo.Module' @{id='ID';name='Name'})
        contents=@(Rows 'SELECT ID,Name FROM dbo.Content' @{id='ID';name='Name'})
        divisions=@(Rows 'SELECT ID,Name,DBConfig FROM dbo.Division' @{id='ID';name='Name';db_config='DBConfig';global_manager_id='#zero'})
        farms=@(Rows 'SELECT ID,DivisionID,Name,DBConfig FROM dbo.Farm' @{id='ID';division_id='DivisionID';name='Name';db_config='DBConfig'})
        farm_contents=@(Rows 'SELECT FarmID,ContentID FROM dbo.FarmContent' @{farm_id='FarmID';content_id='ContentID'})
        shards=@(Rows 'SELECT ID,FarmID,ContentID,Name,DBConfig,LogDBConfig,MaxUser,ShardManagerID FROM dbo.Shard' @{id='ID';farm_id='FarmID';content_id='ContentID';name='Name';db_config='DBConfig';log_db_config='LogDBConfig';max_user='MaxUser';shard_manager_id='ShardManagerID'})
        machines=@(Rows 'SELECT ID,DivisionID,Name,PublicIP,PrivateIP FROM dbo.ServerMachine' @{id='ID';division_id='DivisionID';name='Name';public_ip='PublicIP';private_ip='PrivateIP';machine_manager_id='#zero'})
        bodies=@(Rows "IF COL_LENGTH('dbo.ServerBody','OpenVSROEnabled') IS NULL SELECT ID,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,BindPort FROM dbo.ServerBody ELSE EXEC(N'SELECT ID,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,BindPort FROM dbo.ServerBody WHERE OpenVSROEnabled=1')" @{id='ID';division_id='DivisionID';farm_id='FarmID';shard_id='ShardID';machine_id='MachineID';module_id='ModuleID';module_type='ModuleType';certifier_id='CertifierID';bind_port='BindPort';state='#zero'})
        cords=@(Rows "IF COL_LENGTH('dbo.ServerBody','OpenVSROEnabled') IS NULL SELECT ID,ChildID,ParentID,BindType FROM dbo.ServerCord ELSE EXEC(N'SELECT c.ID,c.ChildID,c.ParentID,c.BindType FROM dbo.ServerCord c JOIN dbo.ServerBody child ON child.ID=c.ChildID JOIN dbo.ServerBody parent ON parent.ID=c.ParentID WHERE child.OpenVSROEnabled=1 AND parent.OpenVSROEnabled=1')" @{id='ID';child_id='ChildID';parent_id='ParentID';bind_type='BindType';state='#zero'})
        cert_module_name='Certification'
    }
    # This stream contains database routing strings; the native parent captures it privately.
    $topology | ConvertTo-Json -Depth 10 -Compress
} catch {
    [Console]::Error.WriteLine('Local SQL bridge operation failed: '+$_.Exception.GetType().Name)
    exit 1
} finally { $connection.Close() }
