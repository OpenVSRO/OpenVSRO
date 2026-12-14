# ASGS instance configuration

MachineManager stays in the ServerFiles root. The active directory layout is:

```text
ServerFiles/
  Server.cfg
  MachineManager.exe
  ASGS/
    GameServer/GS1..GS8/Server.cfg
    GameServer/GS1..GS8/SR_GameServer.exe
    AgentServer/AG1..AG8/Server.cfg
    AgentServer/AG1..AG8/AgentServer.exe
  Data/
  Script/VIETNAM/
```

The root MachineManager section uses the Rigid configuration names:

```text
MachineManager
{
    Certification "127.0.0.1", 15880
    GameServerCount 8
    GameServer1_Port 6422
    GameServer1_Path "C:\Joymax_Bins_VT\ServerFiles\ASGS\GameServer\GS1"
    // Continue through GameServer8_Port and GameServer8_Path.
    AgentServerCount 8
    AgentServer1_Port 4732
    AgentServer1_Path "C:\Joymax_Bins_VT\ServerFiles\ASGS\AgentServer\AG1"
}
```

Continue through AgentServer8_Port 4739 and AgentServer8_Path ending in AG8.
Paths identify directories. Counts select active entries. MachineManager matches
the certified body by module and port, then launches its executable in that
directory. Repeated ports are rejected. The eight-agent setup updates certified
Agent ports to 4732 through 4739; Gateway advertises the selected Agent address.

Each GS file contains Common and SR_GameServer only. Its MyPort is unique
(6422 through 6429), and GameServerIndex is 1 through 8. MapDataPath identifies
the shared parent containing Data; ScriptDataPath identifies the parent containing
Script. Each Agent file contains Common and AgentServer only.

Certification ServerBody/ServerCord rows identify instances and connections.
_RefRegionBindAssocServer.AssocServer selects the GS index for each active area.
Changing Agent / GameServer Count changes which pairs can start. It preserves
the owner stored in SQL, so an area whose owner is disabled remains unavailable.
One MachineManager controls this physical machine. GS1..GS8 and AG1..AG8 have
paired indexes, dedicated directories, ports and certification bodies. Gateway
distributes logins across ready Agents in round-robin order. Every Agent retains
routes to every map owner, allowing characters to travel without losing their
existing public connection. Map ownership does not confine an Agent's players
to one city. This adds eight public connection workers; capacity still depends
on hardware, SQL, map population and measured workload.

Run Start-Cluster.cmd, Stop-Cluster.cmd and Cluster-Status.cmd from the source root.
Build with build.cmd. Deploy-Cluster.cmd stops the stack, backs up the installed
binaries, installs the successful AMD64 package and preserves every Server.cfg.
Start-Cluster.cmd then verifies listeners, initialization reports and all 64 Agent-to-GS connections. Deployment
does not publish anything to GitHub.

The first setup uses Configure-Cluster.cmd and Apply-Cluster.cmd. An already
applied single-agent topology expands with project/cluster.ps1 -Action ExpandAgents.
An existing topology can refresh its config layout with project/cluster.ps1 -Action
Refresh while stopped. Rollback-Cluster.cmd restores the original database
ownership, topology, root configuration and original binary backup.

The build stages private instance configurations beneath build/x64/ServerFiles/ASGS.
Logs and dumps remain in each runtime instance's Report directory. Initialization
checks do not establish cross-server character transfer or gameplay correctness.

## Startup and cancellation order

Start follows Certification, Global, Machine, Download, Gateway, Farm, Shard,
Agent 1..N, then GameServer 1..N. Instance groups are sorted by Index and filtered
by EnabledCount. Route verification runs after both groups have started. The
VSRO188 manager starts SMC last. Close All cancels and awaits the full startup
operation, closes SMC first, then stops GameServers, Agents, Shard, Farm, Gateway,
Download, Machine, Global and Certification. Two final manager sweeps catch
processes whose launch was already submitted when cancellation was requested.

The 2026-12-13 manager live cancellation check initialized all eight Agents before
the first GameServer. Close All was pressed during GS2 initialization; no further
GameServer or SMC was launched, and the final managed-process sweep verified zero
survivors. This is a startup/cancellation test, not a gameplay or load test. Hidden
process shutdown now skips the graceful-close delay when no close request can be
delivered. Details: `build/x64/_Build/reports/manager-live-close-all.json`.

Multi-Agent login requires cycle-free shortest routing in the certification mesh.
The 2026-12-13 C10 repair and all-eight-Agent TCP authentication checks are
documented in [LOGIN-ROUTING.md](LOGIN-ROUTING.md).
