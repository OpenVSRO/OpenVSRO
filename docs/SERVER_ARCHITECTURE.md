# Server architecture baseline

## Scope and evidence

This is a source-level architecture map of the checked-in implementation, not a
claim of production readiness or runtime verification. The repository builds
native x86 C++ projects with the original vSRO-era framework conventions. The
solution and `targets.py` define the build; the server implementation is split
between shared framework code, common server processes, and the game server.
There are no checked-in SQL deployment scripts in this checkout.

## Process topology

| Process | Source area | Responsibility evidenced in source |
|---|---|---|
| GatewayServer | `JMX_CommonServers/GatewayServer/` | Client certification, account login entry, shard state and login handoff |
| AgentServer | `JMX_CommonServers/AgentServer/` | Client session, one-use login tokens, session relay to game server, login/session filtering |
| GlobalManager | `JMX_CommonServers/GlobalManager/` | Account/content-user coordination, login failures and punishment state, SMC protocol, shard and billing coordination |
| SR_ShardManager | `SilkroadOnline/Server/SR_ShardManager/` | Shard-side account/character coordination, scheduled and administrative DB work, social/guild/job/siege state |
| SR_GameServer | `SilkroadOnline/Server/SR_GameServer/` | Runtime world, player/object and NPC behavior, packet handling, quests, storage, trade, combat, events |
| FarmManager | `JMX_CommonServers/FarmManager/` | Legacy farm/server coordination |
| MachineManager | `JMX_CommonServers/MachineManager/` | Host-level service and performance counters |
| DownloadServer | `JMX_CommonServers/DownloadServer/` | Client download service |
| SMC | `JMX_CommonServers/Tools/ServiceManager/` | Native Windows administration console and plugins communicating with server processes |

## Runtime and request flow

1. The client contacts GatewayServer for certification and shard selection.
2. GatewayServer creates/relays a short-lived token; AgentServer validates the
   token, address and account before registering the client with GlobalManager
   and the game server.
3. AgentServer relays client traffic to the user's game-server body. It filters
   allowed pre-login traffic and applies the configured service traffic filter.
4. SR_GameServer dispatches client messages to native handlers. Its runtime
   world objects execute game actions and queue asynchronous database work.
5. SR_ShardManager and GlobalManager coordinate persistent account, shard,
   punishment, event, and administrative state. Exact transaction guarantees
   must be verified per operation before extending economy-changing behavior.
6. SMC plugins use the native server-management protocol; they are not required
   for the game processes to serve clients.

The AgentServer flow and existing limits are described in
[`JMX_CommonServers/AgentServer/README.md`](../JMX_CommonServers/AgentServer/README.md)
and the GlobalManager flow in
[`JMX_CommonServers/GlobalManager/README.md`](../JMX_CommonServers/GlobalManager/README.md).

## Shared technical infrastructure

- `JMX_ServerFramework/ServerFramework/` supplies processes, server bodies,
  configuration, overlapped jobs, monitoring, and service infrastructure.
- `JMX_Library/BSNet/` and `JMX_Library/BSLib/` supply packet/network and
  database primitives.
- `SilkroadOnline/Server/ServerCommon/ShardDB.*` implements ODBC environment,
  connection pools, registered reference/instance/log tables, and SQL text
  filtering. The game server and shard manager use the shared DB layer.
- SQL query work is distributed among `AsyncQuery_*` in SR_GameServer and
  `AQ*`/`AdminQueryJobs` in SR_ShardManager. These are execution paths, not a
  schema migration package. Database names, stored-procedure signatures, and
  transaction contracts are not fully reproducible from this repository alone.
- Server packet handler implementations are primarily in
  `SR_GameServer/Object/GObjPC_MsgHandler.cpp` and related handler files;
  GatewayServer, AgentServer, GlobalManager, and SR_ShardManager have their
  own process message handlers.

## Existing game systems (source evidence, not behavioral certification)

The native game server contains code for player/object state, inventory and
storage, item use and alchemy/enchant operations, quest classes, teleport,
trijob/job, guild/union-related state, fortress/siege, Battle Arena, events,
open market/stall, and combat. Source presence does not establish that every
path is correct, complete, secure, or exercised. See
[`docs/IMPLEMENTATION_STATUS.md`](IMPLEMENTATION_STATUS.md) and
[`docs/FEATURE_CATALOG.md`](FEATURE_CATALOG.md) for scope-level status.

## Extension boundaries

- Keep all game rules and authoritative validation in the native server.
- Keep compatibility changes in existing vSRO 1.188 message flows where
  possible. Any new client/server protocol requires a documented, collision-
  checked opcode allocation and matching implementations on both ends.
- Use SMC for process/configuration visibility and administration; do not make
  server availability depend on an external panel, proxy, filter, or helper.
- Introduce persistence only with explicit schema/procedure ownership,
  transaction and rollback behavior, migration scripts, and tests.
- Avoid conflating connection IP with hardware identity. No trustworthy
  hardware identifier is established by the current source audit.

## Known gaps

- No full deployment-ready database schema/procedure bundle is included.
- No unified new-feature configuration/reload contract or centralized
  WorldRegionRuleEngine exists as evidenced by this audit.
- No unified event registry/state/recovery engine for the requested custom
  event catalog is evidenced.
- Do not infer native GM command coverage from the presence of a special
  command handler: each command and permission must be traced individually.
- A source/build audit is not a protocol interoperability, load, security, or
  production operations test.
