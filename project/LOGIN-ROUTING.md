# Multi-Agent login routing

The 2026-12-13 live login probe reproduced C10 after Gateway authentication.
Seven of eight Agents returned `0xA103 {2,3}`. The token existed on the correct
Agent and its service state was 5, but forwarding `0x6201` to GlobalManager failed.
One Agent happened to choose a working first hop. Changing credentials or
disabling authentication did not address this failure.

The certification graph contains Agent-to-GameServer links and GameServer mesh
links. Independently choosing the first DFS path can make neighboring servers
forward toward each other. `ServerBody_BuildRouteTable` now builds shortest paths
with `project/server_route_search.h`. Each forwarding step toward a destination
has a smaller shortest-path distance. Existing direct links remain direct;
unreachable bodies do not receive fabricated routes. Body IDs, cord IDs and
wire/database layouts retain their existing widths.

Gateway still selects ready Agents from the shard's complete certified Agent list
in round-robin order. The returned endpoint belongs to the Agent that issued the
token. Service/maintenance state and credential validation remain enforced.
Login diagnostics record body IDs, selected endpoint, state, token presence and
relay progress; passwords and token values are not logged.

The AMD64 server and GameServer builds passed. Native contracts include an
eight-Agent/eight-GameServer mesh, shortest Global/Gateway paths, direct GameServer
paths, disconnected nodes and reversed certification-edge order.

The rolling live repair replaced GatewayServer, FarmManager and all eight active
AgentServer binaries, with snapshots in ServerFiles/_Backup/ShortestRoutes-*.
Other running modules and the existing SMC session were retained. The shared
source repair is also present in the rebuilt server/GameServer package for the
next deployment. Existing server configuration and certification rows were retained.

After deployment, real TCP probes completed Gateway login, the empty configured
captcha, Agent redirection and `0xA103 {1}` through every Agent port 4732..4739.
Temporary low-privilege probe accounts were removed afterward. No existing player
account or character was removed. This verifies authentication and handover; it
does not establish gameplay correctness or player capacity.

Private evidence remains under build/x64/_Build/reports/:

- login-probe-1.json through login-probe-8.json: the seven failing routes before repair.
- login-fixed-1.json through login-fixed-8.json: successful handover through all eight Agents.
- login-fixed-all-agents.json: port-by-port results.

Run source verification from the repository root:

```powershell
.\build.ps1 -Target servers,gameserver,native_tests
.\build.ps1 -Architecture x86 -Target native_tests
```
