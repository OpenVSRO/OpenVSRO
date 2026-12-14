$ErrorActionPreference='Stop'
$cluster=Join-Path (Split-Path $PSScriptRoot -Parent) 'cluster.ps1'
$tokens=$null;$errors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile($cluster,[ref]$tokens,[ref]$errors)
if($errors.Count){throw ($errors|Out-String)}
$function=$ast.Find({param($node) $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Start-Cluster'},$true)
. ([scriptblock]::Create($function.Extent.Text))
$script:events=[Collections.Generic.List[string]]::new()
$RuntimeRoot='C:\VSRO188_ManagerTest'
function Read-Manifest {
    [pscustomobject]@{Applied=$true;CertificationPort=32001;MachineManagerDirectory=$RuntimeRoot;MachineManagerPort=25880;
        AgentServers=@(2,3,1|ForEach-Object{[pscustomobject]@{Index=$_;Directory="AG$_";MyPort=(4731+$_)}});
        GameServers=@(3,2,1|ForEach-Object{[pscustomobject]@{Index=$_;Directory="GS$_";MyPort=(6421+$_)}})}
}
function Enabled-Count($manifest){2}
function Start-Role($exe,$directory,$port,$ready){$script:events.Add("$exe@$port")}
function Wait-AgentRoutes {$script:events.Add('VerifyRoutes')}
function Show-Status {$script:events.Add('Status')}
Start-Cluster
$expected=@('CertificationServer.exe@32001','GlobalManager.exe@15880','MachineManager.exe@25880','DownloadServer.exe@15881','GatewayServer.exe@15779','FarmManager.exe@15882','SR_ShardManager.exe@15883','AgentServer.exe@4732','AgentServer.exe@4733','SR_GameServer.exe@6422','SR_GameServer.exe@6423','VerifyRoutes','Status')
if(($script:events -join '|') -ne ($expected -join '|')){throw ('Unexpected startup sequence: '+($script:events -join ', '))}
$stopFunction=$ast.Find({param($node) $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Stop-Cluster'},$true)
. ([scriptblock]::Create($stopFunction.Extent.Text))
$script:killed=[Collections.Generic.List[int]]::new()
$script:fakeProcesses=@{}
foreach($entry in @(@(101,$false),@(102,$true))){
    $fake=[pscustomobject]@{Id=[int]$entry[0];HasWindow=[bool]$entry[1]}
    $fake|Add-Member ScriptMethod CloseMainWindow {return $this.HasWindow}
    $fake|Add-Member ScriptMethod WaitForExit {param($timeout) if(-not $this.HasWindow){throw 'Shutdown waited even though no close request was delivered'};return $false}
    $script:fakeProcesses[$fake.Id]=$fake
}
function Get-CimInstance {
    @([pscustomobject]@{Name='SR_GameServer.exe';ExecutablePath="$RuntimeRoot\ASGS\GameServer\GS1\SR_GameServer.exe";ProcessId=101},
      [pscustomobject]@{Name='AgentServer.exe';ExecutablePath="$RuntimeRoot\ASGS\AgentServer\AG1\AgentServer.exe";ProcessId=102},
      [pscustomobject]@{Name='GlobalManager.exe';ExecutablePath='C:\Unrelated\GlobalManager.exe';ProcessId=103})
}
function Get-Process {param([int]$Id) $script:fakeProcesses[$Id]}
function Stop-Process {param([int]$Id,[switch]$Force) $script:killed.Add($Id)}
function Wait-Process {param([int]$Id)}
$null=Stop-Cluster
if(($script:killed -join ',') -ne '101,102'){throw 'Shutdown order or runtime path isolation failed'}
[pscustomobject]@{Success=$true;RealServicesStarted=$false;Sequence=$script:events;ShutdownChecks=@('GameServer before Agent','Unrelated runtime excluded','No delay for hidden processes','Visible unresponsive process is terminated')}|ConvertTo-Json
