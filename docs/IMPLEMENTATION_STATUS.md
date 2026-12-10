# Implementation status

**Snapshot:** 2026-12-10 source review. This is a conservative static-source
assessment, not a production-readiness certification.

## Summary

- The repository is a native C++ vSRO-era source reconstruction/port with
  GatewayServer, AgentServer, GlobalManager, SR_ShardManager, SR_GameServer,
  launcher/client, and SMC projects.
- Existing native flows include login/session relay and filters, ODBC database
  abstractions and async game queries, punishment/login failure paths, native
  SMC plugins, and original game systems for job, fortress/siege, Battle Arena,
  quests, items/alchemy, and market.
- The full requested premium platform is **not implemented**. Custom security,
  command coverage, world-rule engine, event framework, progression/economy
  extensions, custom client UI, protocol additions, and full admin features
  need individual implementation and tests.
- No `.sql` deployment scripts are present in this checkout. The external
  database contract is therefore a blocker for schema-changing work.
- No custom opcode assignment is made by this documentation.
- Nothing is labeled `TESTED` based on this source-only review.

## Implementation increment and Phase 0 verification

- **Baseline CI:** GitHub Actions run `48412081082` passed at the checked-out
  baseline commit `209eeccc2c807463a9a9e8d44b83103caa23e5e4`. The `servers`,
  `gameserver`, `client`, `launcher`, `gfxfilemanager`, `smc_all`,
  `certification`, `toolchain`, `dxsdk`, and `release` jobs succeeded. This
  verifies the baseline only, not the local implementation changes.
- **Local native build:** Not verified. This Linux host lacks the supported
  Windows/VC++ 2005 toolchain; the Ninja generator also stops on Windows-style
  source paths before compilation.
- **Runtime:** Server startup and original-client login/world entry were not
  exercised; this environment has no supported native runtime or configured
  game/database deployment.
- **SQL dependencies:** Native services use SQL Server through ODBC. Source
  connection roles include Gateway account DB, GlobalManager default/account
  and optional Silk DB, and ShardManager/GameServer shard and log DBs. This
  checkout contains no SQL deployment scripts; deployed schemas and procedure
  definitions, and a disposable integration database, remain unavailable.
- **Current change:** `SEC-003` is `IMPLEMENTING`: an opt-in fixed-window
  per-session/per-opcode limiter runs for authenticated Agent client relay
  traffic and the handled Agent login request. Exceeding a configured limit
  logs and disconnects that client session; no new packet response is sent.
  Unconfigured opcodes retain the original path, while malformed configured
  policies fail closed. These are fixed windows, so a client can use nearly
  twice the configured budget around a boundary. Each limiter is capped at
  65,536 keys; new keys fail closed when full, with expired buckets swept no
  more than once per second at capacity. The standalone C++98 tests pass for
  policy parsing and invalid values, key isolation, window boundaries,
  tick-wraparound, capacity and cleanup, malformed login layouts, missing-peer
  policy, trusted JID selection, and captcha threshold/expiration/capacity.
- Agent and Gateway now have opt-in per-IP connection rate and concurrent
  connection limits, plus per-IP/per-session Gateway login limits. Agent
  session-to-IP accounting is removed on disconnect and shutdown; Gateway
  accounting follows the same lifecycle. Admission hooks distinguish
  client-role sessions from server cords. The standalone C++98 test exercises
  the shared per-IP counter's isolation, duplicate-session rejection, cleanup
  and capacity bound. Malformed Agent/Gateway login packet layouts are rejected
  before field extraction. These source changes remain `IMPLEMENTING`: no
  native target build or live login/runtime test has run.
- Agent's authenticated relay fallback now supports an opt-in per-opcode
  blacklist via `opcode_blacklist_<4-hex-opcode>=0|1`. Only value `1` denies;
  invalid values fail closed for that opcode, while absent/zero values preserve
  original behavior. Dedicated Agent handlers and other processes are not yet
  covered, so the catalog records this as `PARTIAL`.
- GameServer command dispatch now checks that a relayed JID's recorded Agent
  server session matches the sender session before queueing the command.
  Existing GlobalManager duplicate-JID and per-IP active-user checks remain
  in place. Native build and cross-session integration verification are
  pending.
- Native GM command entry now rejects a missing command ID and known
  undersized command payloads before dispatch. It also checks the optional
  16-byte Recall User coordinate tuple and the conditional option byte used by
  commands 50/6-7 before reading them. Command 21 now validates the complete
  server-reader structure for event-job version/name/fields and each supported
  spawn/show-message action before constructing `ED_Job`; malformed jobs are
  logged, consumed, and receive the existing failure result. C++98 regression
  tests cover valid empty/show/spawn jobs, truncation, invalid action/mode, and
  excessive show-message count. The four traced siege jobs (10, 11, 12, 21)
  also reject truncated fixed payloads before their native readers. Command 38
  now rejects a truncated rent-code/count tuple before reading the count.
  Native malformed-packet integration and remaining GM command parser coverage
  remain unverified; `CMD-001` stays `PARTIAL`.
- The known GS-853 invalid KillMob target path no longer returns with an
  allocated acknowledgement: it sends `GM_ERROR_STATE`, records the rejected
  target, and follows the common packet cleanup path. Native runtime
  verification remains pending; see `docs/original-bugs/GS-853.md`.
- The GS-854 Invisible/Invincible command log now records the prior mode
  (`Normal`, a recognized body mode, or its numeric value) instead of repeating
  the target mode. Native runtime verification remains pending.
- Training-camp refusals GS-850 and GS-851 now use their request-specific
  response opcodes (0xB471 and 0xB474 respectively). Native runtime
  verification remains pending.
- BSNET-001 string writers now reserve the two-byte length prefix when
  truncating to the message capacity, and BSNET-003 pop-back string reads now
  use the explicit read-failure path instead of silently returning stale data.
  Native build and runtime verification remain pending.
- BSNET-002's server-side short-read failure is caught at the queued
  `CServerProcessBase::Run` dispatch boundary, which disconnects the session and
  releases the message; this was already present in the rewrite. The behavior
  is source-traced, not runtime-verified, and does not cover callers outside
  that protected dispatch.
- CL-011 `FadeOut` now normalizes non-positive step counts before dividing.
  Native client build and runtime verification remain pending.
- CL-0960 clamps negative `CMsgStreamBuffer` constructor sizes to zero, and
  CL-0963 validates non-negative read bounds without signed addition overflow
  and preflights the nodes/data pointers needed by a read. Native client
  build/runtime verification remains pending.
- CL-002 `CLogViewer::Close` no longer reads its object after `DestroyWindow`
  can synchronously delete it. CL-003 `CloseAll` advances its iterator before
  closing the current viewer and reports any close failure. Native client
  runtime verification remains pending.
- CL-006 conversion helpers now check both sizing and conversion results for
  ANSI and UTF-8 conversions, returning an empty string on failure instead of
  underflowing the requested output length. Native client build/runtime
  verification remains pending.
- CL-013 `CArrayList::Remove` now ignores out-of-range indices before changing
  the entry count or calculating the `memmove` size. Native client
  build/runtime verification remains pending.
- GFX-001 `InitExePath` now uses `GetModuleFileNameA` instead of copying the
  command line and validates the path against its fixed destination buffers.
  Native Windows build/runtime verification remains pending.
- GFX-002 now fails container registration/open cleanly when its shared table
  is full, and the managers guard file operations against a missing record.
  Stale records from crashed processes are not reclaimed. GFX-003 resets the
  shared open-file counter and counts `OpenFindData`; GFX-004 validates the
  find record before allocating an open-file ID. Native Windows
  build/runtime verification remains pending.
- GFX-005 `CPFileManager::OpenFile` now rejects unsupported access modes
  before path resolution or locked-mode handling and reports a dedicated
  localized error. Native Windows build/runtime verification remains pending.
- GFX-006 open-file entries now record whether they use a lock-cache name;
  `GetFileName` uses that per-handle state and checks output capacity, while
  `UnlockDirectory` refuses to invalidate names still referenced by open
  handles. Native Windows build/runtime verification remains pending.
- GFX-007 `CPageCache::AcquirePage` now recycles a page when the cache is at
  its configured limit instead of allocating one extra page. Native Windows
  build/runtime verification remains pending.
- GFX-008 plain file-system enumeration now skips names longer than the
  `FM_FIND_DATA::szName` capacity rather than overwriting adjacent metadata.
  Native Windows build/runtime verification remains pending.
- GFX-009 `CPFileManager::ImportFile` now closes the source handle before the
  existing-target/no-overwrite failure return. Native Windows runtime
  verification remains pending.
- GFX-010 `ImportDirectory` and `ExportDirectory` now return to the destination
  parent after probing an existing target, preventing the duplicate nested
  directory on overwrite. Native Windows runtime verification remains pending.
- GFX-011 now rounds sub-1-KB file sizes up with 1023. GFX-012's read-only and
  locked-state diagnostics now describe their actual conditions, and GFX-013's
  incomplete `MakeDirectoryPath` diagnostic is complete. Native Windows
  UI/runtime verification remains pending.
- GW-002 now skips shards without AgentServers and recomputes readiness after
  the map build. GW-006 caps the 0xA104 BYTE count and payload at 255 articles.
  GWCERT-004 prepares the configured image reserve before enabling the worker,
  and GWCERT-008 reads the last character from the correct response field.
  Negative reserve configuration is rejected. Native Gateway, packet, and
  external Yahoo-service verification remains pending.
- GWCERT-009 now skips the Joymax failure notice when the response JID cannot
  be parsed or its URL cannot be built. GWCERT-012 certification row queries
  now require an exact success result before consuming data; no-row results
  fail closed, and the optional security-group lookup retains its existing
  restrictive fallback. Portal and SQL Server integration verification
  remains pending.
- NET-007 now attaches a session socket before linking the session or posting
  its connected event. Failed binds clear the socket/session association and
  return the session slot and ID; connected sockets are released back to their
  pool by the caller. Native Windows build and connection-failure runtime
  verification remain pending.
- NET-008 now applies resumed-transfer offsets to the file context's position
  before updating transfer progress. Out-of-range positions fail explicitly,
  and offset validation no longer relies on a potentially narrowing signed
  cast. Native Windows build and transfer runtime verification remain pending.
- NET-011 now calls `AcceptPeer` before creating an accepted session. IPv4
  peer-name validation and AcceptEx remote-address validation happen before
  session registration or its connected event, and recycled sockets start with
  a zeroed peer address. Native Windows build and listener runtime verification
  remain pending.
 - NET-012 snapshots disconnected keep-alive targets and performs blocking
   reconnect attempts outside the keep-alive lock. Results are stored under the
   lock only when the matching target still exists and remains disconnected.
   Native Windows build and maintainer-runtime verification remain pending.
 - SEC-001's Blowfish tail-block test now uses the aligned length, preventing
   unsigned underflow for buffers shorter than 7 bytes and zero-padding partial
   blocks in both in-place and copy modes. Native cipher/runtime verification
   remains pending.
 - SOCK-005 removes the datagram dispatcher's double release; the receive
   completion retains sole ownership and performs the existing one-time cleanup
   on missing-task errors. Native datagram/runtime verification remains pending.
 - THREAD-005 now stops task threads before clearing the thread-manager pointer,
   removes tasks from the task map before deletion, and shuts down task
   management before destroying the thread manager. Native thread-shutdown
   runtime verification remains pending.
 - AS-002 now advances the AgentServer 0x220A backward target-session pointer
   after every entry, including invalid session ID 0, so remaining relay
   targets are not skipped. Native AgentServer relay verification remains
   pending.
 - AS-005 is already corrected: the Agent login handler initializes and
   validates the peer-address lookup before token consumption or IP protection,
   discarding the token and disconnecting on lookup failure. Native login
   verification remains pending.
 - SM-002's shared database CHAR trim now scans from the last payload byte
   through index 0, so fixed-width blank values become empty strings for both
   records and stream records. Native SQL Server/ShardManager verification
   remains pending.
 - SM-003's COS owner initialization and copy paths now use update group 3,
   matching `_CHARCOS.OwnerCharID` metadata and marking owner-only changes.
   Native SQL Server/ShardManager verification remains pending.
 - SM-004's server-event reward reset now initializes `RewardID` with update
   group 2, matching `_ServerEventReward` metadata. Native SQL Server/
   ShardManager verification remains pending.
 - SM-009 now rejects out-of-service siege guards, item-forge rows, summoned
   monsters, and fortress rewards in their shared reference readers/loaders.
   Native SQL Server/reference-build verification remains pending.
 - SM-011 now frees and skips `_RefRentItem` rows whose Service column is 0
   instead of returning a failed table-build result. Native SQL Server/
   reference-build verification remains pending.
 - SM-020 now detects package-item currency masks that mix kind 2 with any
   other currency kind, instead of testing two impossible all-currencies
   predicates. Native package-item/reference-build verification remains pending.
 - SM-030 now frees `_RefDropItemGroup` rows rejected by the reader instead of
   inserting them under group 0. Native reference-build and drop-runtime
   verification remain pending.
 - SM-031 now frees `_RefMonster_AssignedItemRndDrop` rows whose reader result
   is 0 instead of looking up monster 0 and failing the reference build.
   Native reference-build and random-drop runtime verification remain pending.
 - SM-033 now treats customizing drop groups 0–15 as valid and rejects 16
   before indexing the monster's vector array, preventing writes into
   `Except[0]`/`Except[1]`. Native reference-build/drop runtime verification
   remains pending.
 - SM-083 now lowercases the formerly mixed-case SQL keyword table names, so
   they match the lower-cased text used by `CheckSqlInjection`. Native input-
   validation and SQL integration verification remain pending.
 - SM-101 now computes climate rain/snow roll totals as integers and clamps
   them to 255 before BYTE assignment, preventing 250 + variance wraparound.
   Native weather/runtime verification remains pending.
 - SM-102 now copies game-world create parameters and replaces the destination
   parameter vector unconditionally, clearing stale values for empty sources.
   Native game-world reuse/runtime verification remains pending.
 - SM-111 now returns -1 for unknown temple reputation codes, so add/get
   helpers cannot accidentally route them to Anubis. Native association-
   reputation/runtime verification remains pending.
 - SM-112 now records a Haroeris equal-score result as `ASSOC_WINNER_DRAW`
   (3), matching Anubis draw handling. Native gate/runtime verification remains
   pending.
 - SM-114 now makes the shared guild siege-authority lookup return 0xFF for
   missing members, and the ShardManager setter compares it directly before
   authority checks. Native guild/runtime verification remains pending.
 - SM-132/SM-145 now give schedule jobs a virtual base destructor and delete
   running copies through the registered prototype that owns the copy pointer.
   Native schedule/destructor runtime verification remains pending.
- The server-side GS-870 event-job cleanup now deletes known action types
  through their concrete classes without changing the `ED_Action` vtable.
  Failed event-job reads also clear prior actions and destroy the current
  action correctly. The client-side CL-1975 cleanup now uses concrete action
  types as well, without changing the shared `ED_Action` vtable. Native
  client/server build and runtime verification remain pending.
- The server GS-872 event-action writer now emits the `m_dw270` field as a
  DWORD, matching the server reader. No checked-in call site for
  `ED_Job::Write` was found, and native round-trip/build verification remains
  pending.
- Competitor source research is not yet verified. Search attempts produced no
  stable first-party documentation; see `COMPETITOR_FEATURE_SOURCES.md`.
  The catalog is therefore a repository/user-scope register, not a confirmed
  union of commercial filter features.
- Gateway pending captcha records are released when their session closes,
  including a late image-generation completion after disconnect. Captcha-IP
  restrictions can optionally expire using
  `IBUVFailureIPBlockDurationMs`; unset or zero retains the original
  restriction-until-restart behavior.
- Captcha failure counts and temporary restrictions now share one bounded
  65,536-IP tracker. Stale sub-threshold counts expire after the configured
  positive duration; active restrictions expire only from their original
  restriction start. With duration unset or zero, counts/restrictions retain
  the original until-restart behavior. At capacity, unknown IPs fail closed
  until stale entries can be reclaimed. Tracker operations and policy changes
  are protected by a critical section because runtime configuration is loaded
  off the Gateway packet worker. Invalid tolerance config aborts startup rather
  than silently disabling this IP policy; invalid duration config is logged
  and retains the stricter no-expiry behavior.
- Gateway login rate limits now apply the per-session bucket even when the
  peer address is unavailable; a configured per-IP policy still rejects an
  unavailable/zero peer address. Invalid policies, capacity exhaustion, and
  security shutdown fail closed. Gateway limiter and concurrent-connection
  state is serialized with a process-lifetime critical section.
- Agent GlobalManager login-response cleanup now emits a JID only when the
  response context matches the session that owns the pending login. A response
  with a mismatched JID may clean up that trusted session's expected JID, but a
  session-ownership mismatch does not disconnect/unregister a potentially
  unrelated session or use the response JID. The C++98 regression test covers
  both outcomes. The captcha tracker’s bounded capacity, timed restriction
  expiry, and capacity reclamation cases also remain covered by that standalone
  test; native Gateway concurrency/runtime tests are pending.
- Native build verification: **BLOCKED**. The requested
  `cmd.exe /c build.cmd agent`, `gateway`, `gameserver`, and `servers` attempts
  could not start because `cmd.exe` is unavailable; `cl` and Wine are also
  unavailable. The standalone C++98 test
  `toolchain/test/agent_opcode_rate_limiter.cpp` passed with the local
  `g++ -std=c++98 -Wall -Wextra -pedantic` runner; this is not MSVC evidence.
- The fixed-window tests demonstrate boundary bursts explicitly: with a budget
  of N, up to N packets immediately before a window expiry and N at/after it
  can be admitted close together. This implementation is not a sliding-window
  limiter.
- **Existing native command path:** GM command permission checks and command
  logging already exist in the GameServer; no parallel dispatcher or audit
  implementation was added.
- **Unified SMC control center:** the existing SMC main window continues to host
  the ServerControl plugin tab and shared log pane; no second management window
  was added. The tab now has Start All/Stop All, Cert start/stop/restart,
  selected-body Start/Stop/Restart, topology refresh, rows for configured bodies
  and loaded modules without bodies, and live Certification topology status.
  The owned Certification process displays PID, uptime, exit status, executable,
  arguments and working directory; its stdout/stderr is forwarded into the SMC
  log. The SMC log renderer now passes log contents as data rather than as a
  format string (SMC-004). Existing architecture-view launch/shutdown routines
  and permissions are reused. Start All waits for Certification topology
  readiness and verifies required MachineManagers are operating; Stop All
  follows the existing reverse-order routine and requests Certification
  shutdown only after dependent bodies report offline. Certification graceful
  stop uses a named event and only targets a child process owned by this SMC.
  Paths use the existing settings map in `ServiceManager.cfg`; see the
  CertificationServer README. `SMC-005` and `SMC-006` remain `IMPLEMENTING`:
  no supported Windows/MSVC build or runtime/process-control tests were
  available.
- The repository Certification component is `tools/CertificationServer` (a
  Rust executable); `UserCertifier` is an in-process Gateway component, not a
  separate executable. The control center does not add a standalone Cert
  manager. It does not provide remote module PID/uptime, executable/config path,
  startup arguments, a remote `Server.cfg` editor/validator, or aggregated
  per-module stdout/log-file access: the existing SMC topology protocol does
  not supply these values or a remote log/configuration interface. Certification
  configuration validation currently checks that the configured file exists;
  it does not invoke CertificationServer's `--check` mode before launch.
  Existing SMC logs and SMC-owned Certification output are visible in the
  shared log pane, but severity/time/module filtering and search are not yet
  implemented.
- Start All/Stop All intentionally reuse the existing ServerControl ordering:
  they do not start GlobalManager, FarmManager, or MachineManager. An offline
  remote MachineManager cannot be bootstrapped over its own control route;
  Start All reports the missing prerequisite and does not claim success.
  The control center cannot guarantee no duplicate Certification process if
  another instance is still starting and has not yet published its topology
  state; it never terminates an unowned process. The Windows runtime behavior
  of these controls remains unverified.
- MachineManager's reused stop/restart route now requires one unique process
  whose loaded image matches the configured module-directory executable path,
  rechecks the image after opening the process handle, and refuses ambiguous or
  same-name foreign processes. This prevents the unified controls from
  terminating unrelated same-name processes; Windows process-control testing
  remains blocked.
- **CertificationServer control hook:** the Rust executable accepts
  `--control-event NAME` and polls the named Windows event alongside its
  existing console exit paths; `_kbhit` is guarded when no console is attached.
  This source change is unverified because this host has no `cargo`/`rustc`;
  MSVC 2005 and Windows runtime verification are also unavailable.

## Area assessment

| Area | Conservative status | Evidence / remaining work |
|---|---|---|
| Native process topology | EXISTING | Project source/build definitions and process implementations exist; runtime deployment not certified |
| Gateway/Agent login and relay | EXISTING | Native handlers and AgentServer flow documentation; regression/security tests required |
| Agent traffic filtering | EXISTING | Service/pre-login filters and configured traffic limits documented in AgentServer README |
| Account login failure/punishment | EXISTING | GlobalManager validation history and punishment manager paths exist; operator policy needs review |
| Generic packet hardening | PARTIAL | Specific login-layout checks and configured Agent relay limits exist; no comprehensive centralized validator/rate-limit matrix established |
| SQL integration | EXISTING | ODBC/connection/table/query paths exist; no checked-in SQL schema/procedure deployment scripts |
| Native SMC | EXISTING | SMC framework/plugins include server control, security, user management, logs, statistics and punishment surfaces |
| GM command platform | PARTIAL | Special-command handler and SMC direct GM facilities exist; requested command/permission/audit coverage is not established |
| Job/trijob | EXISTING | Native manager/query/game paths exist; advanced requested job progression and anti-exploit extensions are unverified |
| Fortress/siege | EXISTING | Native manager, handlers and async persistence paths exist; 2.0 features are not established |
| Event systems | PARTIAL | Native event daemon, server events, Battle Arena and related systems exist; no unified requested event engine/recovery catalog established |
| Quests | EXISTING | Native quest classes/managers and async query path exist; requested custom limits/ranking/rewards are not established |
| Alchemy/items | EXISTING | Native item, enchant/make-stuff and persistence paths exist; requested controls/scrolls need per-operation audit |
| Client native code | PARTIAL | Large native client port and packet dispatch exist; handover records a substantial unported backlog |
| Custom client UI/protocol | MISSING | No complete custom feature wire contract or connected requested UI established |
| Account PIN/HWID/security extensions | MISSING | No trustworthy HWID mechanism or complete requested account security implementation established |
| Production test coverage | BLOCKED | Standalone C++98 helper tests pass; no native MSVC build or integrated client+server+SQL Server test evidence established |

## Client port snapshot caveat

`docs/HANDOVER_client_port.md` reports a 2026-12-03 analysis snapshot:
68,421 analyzed client functions, 2,443 ported, 13,519 pending, with additional
inline/library/dead classifications. Those are handover-reported counts and
must be refreshed from the authoritative analysis artifacts before being
treated as current quantitative coverage. The handover identifies entity/UI
base chains, shared-library wiring, and `SWorld` as remaining prerequisites.

## State and verification policy

Feature-level status is tracked in [`FEATURE_CATALOG.md`](FEATURE_CATALOG.md).
`EXISTING` means source-connected path, not correctness certification.
`VERIFIED` requires reviewed execution-path evidence. `IMPLEMENTED` requires
end-to-end behavior, and `TESTED` additionally requires focused passing tests.
No feature should be promoted solely because a declaration, UI stub, table,
configuration key, or original-system class exists.

## Blocking inputs

1. A versioned, operator-owned 1.188 SQL Server schema/procedure baseline and
   safe disposable test database.
2. A supported end-to-end Windows build/runtime environment for the native
   x86 targets and client.
3. Protocol collision review and trustworthy compatibility evidence before
   assigning any custom opcode.
4. Exact policy decisions for GM roles, PC/IP limits, retention, event rewards
   and graduated security enforcement before implementing stateful changes.
