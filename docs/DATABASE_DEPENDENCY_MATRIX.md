# Database dependency matrix

## Findings

The repository has a native ODBC database layer and database-backed runtime
paths, but this checkout contains **no `.sql` deployment files**. Therefore,
table/procedure names and migration state cannot be independently established
for every path from repository assets. The matrix below names only source-
evidenced database areas; it does not fabricate schemas or procedures.

`CShardDB` in `SilkroadOnline/Server/ServerCommon/ShardDB.*` owns ODBC
environment/session and connection-pool setup, reference-table registration,
instance/log table registration, and SQL keyword screening. Game-server
operations are commonly expressed through `AsyncQuery_*`; shard-manager
operations through `AQ*`, `AdminQueryJobs`, and `ShardDBQueries`.

## Existing database areas

| Area | Source path | Evidence and dependency | Deployment assets |
|---|---|---|---|
| Reference data | `ServerCommon/ShardDB.*`, `ReferenceData.*` | Registered and loaded by database table keepers | Not checked in |
| Character and inventory state | `SR_GameServer/AsyncQuery_CharDataLoader.*`, `AsyncQuery_Storage.*`, `GObjPC_*` | Async read/write paths for character load and storage | External DB schema required |
| Quest state | `AsyncQuery_QuestDataManager.*`, `Quest/*` | Quest manager and query path exist | External DB schema/procedures required |
| Item mutation / alchemy | `MakeStuff*`, `Enchant*`, `AsyncQuery_MutatedItem.*`, `AsyncQuery_BindOptionWithItem.*` | Native item mutation code and DB support paths exist | External DB schema/procedures required |
| Job/trijob | `AsyncQuery_Trijob.*`, `TrijobMgr.*`, shard manager job files | Native job state and async persistence paths exist | External DB schema/procedures required |
| Fortress/siege | `AsyncQuery_Siege.*`, `SiegeFortress*`, shard manager siege files | Native siege state and persistence paths exist | External DB schema/procedures required |
| Events/scheduled jobs | `AQServerEvent.*`, `ServerEvent*`, `AQScheduleJobs.*` | Existing native event and schedule query code | External DB schema/procedures required |
| Open market | `AsyncQuery_OpenMarket.*`, `OpenMarket*`, `FleaMarket.*` | Native market/stall paths and async query code exist | External DB schema/procedures required |
| Account/login/punishment | `GlobalManager/GlobalManagerDB.*`, `PunishmentMgr.*`, `UserValidationHistory.*` | Account DB, active punishment and login failure paths | External account DB required |
| Logs/monitoring | `AsyncQuery_LogWriter.*`, shard DB log tables, `AQLogSelector.*` | Native log persistence and SMC reading support | External log DB required |

## Proposed feature persistence (not present as schema)

| Feature family | Likely ownership boundary | Schema / stored-procedure status | Required work before implementation |
|---|---|---|---|
| Security evidence and graduated enforcement | GlobalManager/account DB plus game-server logs | Missing / unknown | Define retention, privacy, dedupe, appeal/audit and atomic enforcement semantics |
| GM command history | GlobalManager or dedicated log DB | Missing / unknown | Define actor, target, result, reason, correlation and tamper-resistant append semantics |
| Rules, custom events and scheduling | Native config first; DB only if operators require live persistence | Missing / unknown | Define source-of-truth, reload consistency and schedule timezone semantics |
| Job/fortress extensions | Existing shard/game data boundary | Missing / unknown | Reuse existing mechanics; define atomic reward and replay-safe counters |
| Custom rewards, progression and rankings | Shard DB/log DB | Missing / unknown | Define idempotent claims, reset windows, uniqueness and ranking snapshots |
| Economy/market extensions | Shard DB and existing item/account transaction paths | Missing / unknown | Balance/item atomicity, concurrency controls, rollback and abuse logging |
| PIN/secondary credential/account lock | Account DB / GlobalManager | Missing / unknown | Credential hashing policy, rate limiting, recovery and lockout audit; never store plaintext |

## Stored procedure inventory status

No authoritative stored-procedure list can be generated from this checkout:
the SQL deployment files are absent, and procedure names/signatures used by the
server are not an installable schema contract. Before adding database
dependencies:

1. Obtain the operator-owned vSRO 1.188 database baseline and confirm its
   provenance and version.
2. Trace the existing C++ statement bindings and parameter/result layouts.
3. Add versioned migration/deployment scripts in-repository for any new object.
4. Document every procedure/table, owner database, parameter types, transaction
   boundary, idempotency behavior, failure/retry behavior, and rollback plan.
5. Test against a disposable SQL Server database; do not test destructive
   mutations against a live shard.

Feature catalog entries use `unknown / external schema` wherever the C++ path
does not provide a complete schema definition.
