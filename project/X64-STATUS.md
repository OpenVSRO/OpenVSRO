# AMD64 status and verified limits

Upstream baseline: `438cdc709afe55e323c835a49fc3a654b6e18c54`.
Source build results and operational readiness are tracked separately.

## ASGS layout and upstream integration (2026-12-13)

The local working tree incorporates upstream through `2a0c19ed` with AMD64
conflict adaptations. The complete AMD64 package and native/client contract
suites pass. The same contract suites pass on x86. The live layout uses GS1..GS8
on ports 6422..6429 and AG1..AG8 on ports 4732..4739, with root MachineManager
count/port/directory settings. See [CLUSTER.md](CLUSTER.md) for operations and
[UPSTREAM-REVIEW.md](UPSTREAM-REVIEW.md) for validation scope and source history.
All sixteen live instances completed initialization. Each Agent maintains eight
established GS connections; the 64 routes and current reports were checked with
no ambiguity, route lookup or overlap errors. This verifies startup and routing,
not character travel or a player load test.
This entry supersedes historical missing-binary statements below; it does not
establish cross-server gameplay or player-load capacity.

## Spawn retention, population counters and academy follow-up (2026-12-12)

The overlap failure in SR_GameServer.exe-33128-20261212-205705-208-13.dmp
occurred in CGObjNPCNPC::LoadQuotations during StartHives. It read an STL set at
x86 reference-data offset 0x22C. The set, quotation item price, object lookup and
code name now use typed members. The native instance reference helper is also
corrected. Startup now completes AI and manager initialization.

Live tracing found the rapid despawn loop in CGObjMob::SetRegion: Egypt nests
place monsters inside town_Alex regions (including 23347), and the old method
immediately changed their life state to removed when IsBattleField was zero.
Valid safe-region spawns now stay alive. Missing regions still remove objects;
death and event lifetime timers remain. This deliberately changes the old rule
that removed monsters merely for being in a safe region. The latest observed
runtime initialized 359 hives / 12,089 nests in world 1 with configured nest
capacity 53,378, and showed no overlap exceptions or spawn lifecycle releases
during the observed idle interval. This is not a player combat or load test.

AMD64 hive population totals, live aggregate counts and hive kill progress use
native-width counters. Per-nest database counts and network IDs keep their fixed
widths. Unsigned remaining-count comparisons no longer reject values above
INT_MAX. Elapsed tick subtraction prevents delayed spawns from breaking when the
DWORD clock wraps. Native-width loops no longer truncate world/layer vector sizes.
Region-online assignment and both movement region-reference helpers now use
native members. AI population and object totals are reported every 30 seconds.
Object/message pools already expand in blocks; 500 and 10,000 were allocation
batch/initial sizes, not global monster limits. No million-object capacity or
throughput claim is established by these changes.

Academy fixes: compare camp IDs through CTrainingCampCommon instead of casting
camps to guilds; answer dissolution errors with B471; format saved buff-point
logs as decimal text; retain full signed 32-bit honor values at ShardManager
instead of truncating to BYTE; release pending board applications on failure;
validate honor-rank and honor-addition arithmetic. Requests/failures are logged.
The production gameplay self-test covers aggregate counts above DWORD_MAX,
empty-hive spawn-rate handling, safe-region retention, native region-online
fields, camp ID comparisons, and honor values above 65,535. A rollback-only SQL
integration check created a camp, added a trainee, graduated it and observed
39 leader honor points, one graduate and evaluation 5; no camp remained after
rollback. Four honor skill references are active in the supplied database.
There were zero persistent camps during the audit, so an empty ranking and no
honor buffs were expected then. Live academy UI, ranked-leader buffs and long
player sessions still require end-to-end verification.

The map audit uses the production media/text readers with --map-data-check.
Supplied active text tables lacked 57 English label keys used by 130 overlays.
Source fallback translations now fill these keys only when resource text is
missing/empty. The full audit reads 1,081 records and 395 text labels with zero
missing labels. This validates lookup, not visual placement. Details are written
to Client/Report/MapDataCheck.txt. Existing bad nest references/navmesh positions
from the preceding audit were not replaced with guessed destinations or AI.

## Quick-bar tutorial independence and spawn audit (2026-12-12)

Saved valid quick slots now suppress default-slot initialization driven by the
quest/guide mask. The old code could overwrite saved slots on every login when
the guide bit was absent. Default-slot saving uses the actual slot index rather
than the incremented loop index. QuestID 1 and other quest data were not deleted
or fabricated. Immediate server config persistence from the previous change is
retained. Relog UI verification remains outstanding.

Optional teleport lower/upper level bounds are enforced independently, inclusive;
zero means no bound on that side. Service=0 rows remain excluded by the existing
loader. Tests cover each single bound and combined bounds. Region membership and
world/entry restrictions remain enforced.

CNest reads TypeID, Rarity and Lvl from native reference members rather than old
x86 offsets. Invalid navmesh nest positions are logged with hive/nest/tactics,
region and XYZ. Read-only SQL validation found 112 nests with missing tactics
and 41 with missing regions (114 distinct nests); no missing hive links or
inverted spawn delays. Active optional teleports have no missing region or
inverted bounded level range. Detailed unresolved nest rows were saved to
ServerFiles/Report/SpawnDataIssues.json. Their intended destinations/AI cannot be
inferred safely and no database replacement rows were invented.
Both x64 applications build; gameplay and teleport boundary tests pass. Binaries
were backed up, deployed and restarted. Complete map/navmesh and live spawn,
travel and relog behavior are not established by these checks.

## Immediate quick bar persistence (2026-12-12)

Live report confirmed receipt of 0x7158 configuration updates. _ClientConfig has
51 quick-slot rows (0..50), including the four pages and extended bar, and a valid
marker 7. Previously OnClientConfigRequest updated memory only. It now snapshots
dirty configuration queries through CollectUpdates and posts them to the existing
asynchronous SQL job queue after reset, slot change and option change. It does not
invoke character logout/save-completion callbacks. ResetOptions also writes zero
to Data fields rather than only resetting the cached UI copies. Changed slot
character/sequence/type/data and queue failures are logged.

AMD64 build and gameplay self-test pass. Server binary was backed up, deployed
and restarted. A real UI change followed by a database read and relog is still
required to verify persistence end to end; asynchronous SQL failures remain visible
in the server report. Existing slot contents were not overwritten with defaults.

## AI scan crash correction (2026-12-12)

Crash SR_GameServer.exe-42580-20261212-203923-213-31.dmp reports c0000005
at RVA 0x10B0D5 in CGObjChar::IsEnemyDefault. The call chain is
CTactics::Handler_5464E0 -> IsEnemy -> CGObjMob::IsEnemyDefault ->
CGObjChar::IsEnemyDefault. The target address was truncated to 0x2BA6ADD8.
Seven scan-handler calls and one tactic-command call narrowed native target
pointers to int. They now pass INT_PTR. The native target vectors already store
DWORD_PTR and were retained. An AMD64 GameServer build and gameplay self-test
pass. The runtime binary was backed up, replaced and restarted; extended live
AI stability has not yet been observed.

## Travel routing follow-up (2026-12-12)

The live trace showed optional travel reaching AJStateChanger's dispatch with a
valid destination (world 1, region 27207) but no transfer. CGObjPC::MoveTo still
read the region's server index at x86 offset 0x10. On AMD64 this is MaxCapacity,
not AssocServer, so the online-server test could reject a valid destination.
MoveTo now obtains a real RefRegionRow through FindRegion and uses AssocServer.
Accepted routing and offline-server rejection are logged explicitly.
The AMD64 build and gameplay self-test pass; the server was backed up, deployed
and restarted. A successful live Return/Reverse transfer has not yet been observed.

## Native teleport records and HWAN presentation (2026-12-12)

_RefOptionalTeleport's resolved region pointer is native-width; its row and record
size assertions were updated for AMD64. AJ_POINT_RECORD adapter readers now use
the actual RefTeleportRow and RefOptionalTeleport layouts rather than a padded
x86 view. Return-to-appointed-town uses RefObjCommon::pTeleport. Fortress gate
selection uses the typed world, object and association fields.

AJStateChanger uses a full GOBJ_POSITION local rather than writing that structure
into a four-byte DWORD. The town-return job completes once and clears teleport
state, rather than remaining scheduled. Teleport errors and dispatched destination
world/region/coordinates are logged. The gameplay self-test exercises both native
record readers, negative coordinates and pointers to region records.

The client checks the HWAN title's country index and records which party-link
berserk effect was activated so removal targets the correct effect. Existing
HWANLevel server data, spawn/update packets and title/effect mappings are retained.
These changes do not establish that every title or red/blue party visual was
observed in live play. No database configuration or gameplay restrictions were
changed to force travel to succeed.

## Cast completion, nest release and sound control (2026-12-12)

CICharactor's cast animation callback compares the full native animation handle.
The old DWORD cast of the event parameter could never equal a live x64 pointer,
preventing hit effects and end-of-cast events from advancing the action state.
CAST_ANIMATION_EVENT trace records whether the handle matches and the skill ID.

CNest::OnLeave reads pOwner->m_WorldContext.m_pLayer rather than x86 offset 0x9C.
This restores the correct nest count update when an object leaves its world.
Spawn lifecycle messages record corpse decay and nest release/count/delay. These
changes do not establish that a live kill/despawn/respawn sequence has completed.

Sound panning now uses IDirectSoundBuffer::SetPan (slot 16), frequency uses slot
17, and control capability checks match DSBCAPS values. A looping buffer is no
longer rejected as lost. When every channel is busy, a new cue no longer randomly
restarts an active channel; zero-channel sounds return failure safely.
Water bump gradients now convert compressed/non-32-bit sources before reading
four-byte pixels, with checked locks.

Both AMD64 applications build. GameServer --gameplay-self-test exits 0. Binaries
were backed up and deployed to the active runtime, then restarted. The user's
combat/corpse/respawn and visual/audio observations remain the end-to-end checks.

## Client packet and stall diagnostics (2026-12-12)

ClientTrace-PID.txt in the executable's Report folder records dispatched incoming
packet boundaries, outgoing gameplay packets, stream read cursor/length, caller RVA,
thread and monotonic tick. Debug output is also persisted, including missing EFP
resources. Credentials and raw packet payloads are not copied into this report.
Each process trace is capped at 64 MiB. The current hooks cover CGame's gameplay
queue and CMsgStreamBuffer readers, not every BSNet transport/control packet or
all internal system state. Unknown skill parameter codes include the skill ID and
parameter slot; logging a code does not implement its semantics.

An update-frame watchdog writes a thread-information minidump and companion text
when a single UpdateProcess call lasts over 15 seconds. It captures once per
stalled frame. It cannot identify a character action that stops while the frame
loop continues normally, or a stall outside that method. Existing crash handling
also emits the shared diagnostic report. --runtime-report-check intentionally
holds an update scope for 18 seconds to exercise the watchdog without login.

The reported first-hit freeze was not captured: the user's previous client process
had exited before the debugger could inspect it. No end-to-end combat fix is
claimed from these diagnostic additions. Skilldata semantic coverage remains open.

## Water, particle frame advancement and sound buffers (2026-12-12)

Water now declares two UV sets for its actual 28-byte vertices, rather than three.
The fixed function water path unbinds a previous vertex shader. Particle rendering
resets stage-0 UV generation/transform and disables stage 1, preventing inherited
terrain/water texture stages from affecting particles. Ribbon screen directions
use the view-projection matrix directly, without a NULL viewport projection call.
NeverExtinct particles advance past frame 1; -1 remains the inactive sentinel.
Looping zero-lifetime elements retire instead of dividing by zero.

DirectSound channel arrays allocate native pointer-sized entries. The old 4-byte
allocation underallocated both buffer arrays on AMD64. Listener panning reads the
real CDxSound pose and distance members. Duration uses bytes per second, not samples
per second. Model sound flags come from the typed ModDataSound descriptor.

The AMD64 client build and 27 representative D3D9 effect regression processes pass.
The binary was backed up and deployed to the active Client folder. Live combat,
water visibility and audible playback still require observation in the world;
standalone tests do not establish that the user's freeze is fully resolved.

## Full effect sweep and table audit (2026-12-12)

The final D3D9 sweep completed all 5,982 EFP files: 5,885 PASS, 75 PARTIAL
(missing resources), 22 FAIL. Runtime rendering was limited to 120 update frames
per effect. This is not a claim that every visual or live combat attachment works.
Detailed local results are in private/effect-suite-final.json and .log.

The table audit found all 1,316 itemoptionefp references and 911 itemrare references
present and nonempty. All 7,164 EFP references in the active server_dep/silkroad/
textdata/skilleffect.txt have existing candidates after basename lookup; folder/file column
resolution still requires a parser-level runtime audit. The resinfo copy is distinct and has 18 unresolved references even
after basename lookup. itemoption.txt maps item identifiers to type numbers rather
than directly naming EFP files. Presence does not prove correct selection in combat.
The skilleffectset reader now preserves target A when target B is '*'; it previously
cleared target A incorrectly. The active files were not rewritten with substitutes.

## Particle renderer corrections (2026-12-12)

The native renderer now handles geometry larger than its 2,500-entry CPU staging
buffers with a separate indexed draw. Shipped meshes include 5,018 vertices and
17,817 indices; copying these into the fixed buffers corrupted memory. The draw
restores the stream and index bindings afterwards. Effect rendering explicitly
selects the fixed function vertex path.

Pooled effects reset hidden state and frame step on reuse, and initialize their
source transforms before the initial emitter update. Mesh loading checks open,
header, counts, exact reads and index bounds before publishing a resource.
Missing textures, meshes and animations are logged by name.

`Check-Effects.cmd` runs all EFP files in the selected Client Particles folder
through the real loader, 120 update frames and D3D9 rendering. It records PASS,
PARTIAL (missing resources/draw failure) and FAIL in Client/Report/EffectCheck.txt.
This exercises runtime execution and draw submission; it does not establish
visual correctness of every skill in live combat. The initial complete sweep
processed 5,982 files without an unhandled exception after the staging fix.
Eleven source files are empty, four use F8FILE and seven use the older EFF 0000
format. These contents remain unsupported; no substitute effects were invented.
The Particles.pk2 audit contains 8,068 entries and no missing extracted files;
several referenced assets are absent from that archive too.

## Particle loading, rates and loot diagnostics (2026-12-12)

The client dump `2N[2026-12-12 16-32-24]_51_22 TestShard_TEST.dmp` dereferenced a failed
absorption effect. The underlying load failure was reproduced without login using
`sro_client.exe --effect-check battle\hwan_g.efp`. `SEERefreshParameter<T*>` consumed
eight bytes for a pointer placeholder stored as four bytes in the legacy EFP format,
misaligning subsequent commands. Pointer refresh parameters now consume the legacy DWORD,
discard its stale value and let Evaluate rebuild the native pointer. Saving writes a
four-byte zero placeholder. Absorption effect creation also handles failed loads safely.

Twenty-seven actual effects passed the production loader from the active Particles folder,
covering battle, hit, weapon, Chinese skill, pet and monster effects. Evidence is in
private/effect-check-results.json and Client/Report/EffectCheck.txt. This proves loading;
in-game rendering and every effect in the full catalog remain unverified.

Logged rate settings now preserve configured percentage multipliers instead of silently
capping them to legacy values. The production self-test checks 400/450 percent experience
and 600/700 percent item/gold rates. Gold-drop quantity reads the declared item Data field.
Loot reports now state spawned/rejected/failed counts and player/monster levels plus the
play-time multiplier, so data-dependent drop restrictions can be distinguished from spawn
failures. These changes do not establish that a live monster kill has dropped loot.
Both backed-up executables were deployed and restarted. Active GameServer startup reports
Individual Exp 400, Party Exp 450, Item Drop 300 and Gold Amount 200, matching Server.cfg.
The server and client remained responsive after startup.

## Client attack afterimage exception (2026-12-12)

The client dump `2N[2026-12-12 16-29-37]_60_22 TestShard_TEST.dmp` occurred in
`CCompoundObj::UpdateAfterimageChannel` when sampling a weapon trail. The obsolete
`SCompoundSocketView` placed its transform pointer over native socket transform data,
yielding the invalid pointer 0x3F800000. Both trail endpoints now use the actual
`CRTSocket::m_pPose[1]` matrix and its translation fields. This is the shared trail path
for weapon/skill animations rather than a weapon-specific workaround. The AMD64 client
build and resource/archive tests passed; the backed-up executable was replaced and
startup remained responsive. Successful attacks with every weapon, skill, race and
unarmed animation have not been verified.

## Confirmed attack target exception (2026-12-12)

Live first-chance capture of the repeated character update failure identified
`CGObjPC::CheckAttackableDefault`, called by `Skill_CheckTargets` and the automatic attack
handler. Target and error-result pointers were narrowed to `int` before reaching the
native-width controller interface. Those casts are corrected in skill target checking,
skill-block enemy checking and the AI battle state. Evidence: private/combat-live-failure.log.

The production self-test now calls `CGCharSkillBlock::IsAttackableTarget` with real native
addresses and a controlled virtual target checker that writes the error result. It passed,
along with the native and spot tests. The backed-up active executable was replaced and
restarted. This verifies the captured pointer failure; actual successful hits and pet
combat on the new build still require in-game verification.

## Combat skill parameter migration (2026-12-12)

The skill parser's five `reqi`/`setv` slots still used x86 byte offsets into `RefSkill`.
The parser and the equipment requirements, buff parameter add/remove and active-skill
requirement checks now use the native parameter-pointer array. Cooldown code reads the
declared skill fields, including casting time, action duration, reuse delay and cooldown.
AI battle range and movement-target checks now use declared fields as well. The production
gameplay self-test includes repeated requirement blocks and a parameter effect block,
verifying parser pointer locations and preservation of the original skill row.
The AMD64 build, native tests, spot tests and production `--gameplay-self-test` passed.
The backed-up GameServer executable was replaced and restarted; it initialized and
received all 144 shard worlds. Actual player/pet combat with this build remains unverified.

The client dump `2N[2026-12-12 15-43-22]_41_22 TestShard_TEST.dmp` exposed a remaining
32-bit `InterlockedExchange` clearing a texture pointer. The reset now clears the full
native pointer with `InterlockedExchangePointer`; the rebuilt client passed resource
tests and was deployed with a backup. During investigation debugger sessions left server
threads suspended; their suspension was removed and the server resumed processing packets.

## Gameplay command and reconnect checkpoint (2026-12-12)

Authenticated entry now reaches the world. Inventory and skill database completion jobs
still used the x86 object-ID offset and could not find the owning player to apply their
results. Storage, skill management and item binding jobs now use `GetGameID()`.
Automatic attack, pickup and skill commands now index the real native handler array;
cast locks, item ownership, riding and moving-cast data use their declared members.
Item log SQL now receives actual 64-bit serial and gold arguments rather than separate
DWORD arguments, which misaligned the variadic arguments on AMD64.

The reconnect crash in `SR_GameServer.exe-38328-20261212-152628-565-31.dmp` came from
`RandomizeSpawnPlace` reading the teleport map at an obsolete x86 offset. It now reads
`m_mapTeleport` and the declared `RefTeleportRow` fields instead of a layout overlay.

AMD64 GameServer build, native tests and spot tests passed. The production executable's
`--gameplay-self-test` passed (exit 0), checking all automatic command handler mappings
and exact item-log SQL with nonzero high DWORDs. The executable was backed up and
deployed to the active ServerFiles directory. Startup completed and all 144 shard worlds
were consumed. End-to-end inventory, equipment, mastery and combat remain unverified
with this deployed build; startup success alone does not establish gameplay readiness.

## Zero-length login confirmation image (2026-12-12)

The active GatewayServer configuration sets `IBUVStringSize` to 0. The native renderer
previously rejected the resulting empty text and repeatedly failed to generate an image,
blocking the confirmation stage. It now emits a valid compressed blank image for this
setting; positive lengths retain glyphs and interference lines. The confirmation dialog
and the normal account validation path remain in use; the zero-length response is empty.
A native regression test decodes the packet and verifies every pixel is white. The AMD64
GatewayServer build and native tests passed. The backed-up executable was replaced and
restarted, loaded StringSize 0, and stopped logging image generation failures. End-to-end
login with this setting has not yet been verified.

## Client world-entry checkpoint (2026-12-12)

The subsequent disconnect produced `SR_GameServer.exe-40700-20261212-150642-334-31.dmp`.
This failure moved past world entry to the character login log: `FillCharLog` called
`CGObjPC::GetRecord`, which still read a pointer at the x86 offset 0x34. The accessor
now uses the actual `m_pRecord` member. The adjacent wrappers were audited and converted
to native members for life state, command source, trijob records, region reference data,
guild state, open market, shield buff presence and occupied COS position count. No raw
`this + constant` accesses remain in GObjPC.cpp. AMD64 build, native tests and spot tests
passed; the executable was backed up and deployed. Player entry remains unverified
until a new authenticated session reaches this path.

After the community-window correction, the player reached the world but disconnected.
The server dump `SR_GameServer.exe-9720-20261212-150317-256-31.dmp` identified an access
violation in `CGame::EnterWorld` reading the saved world through x86 offsets. This path
now uses `CInstancePC::WorldID`, `CGObjPC::m_dwPartyMatchingID` and `GetGameID()`.
The same stale game-ID reads were corrected in disconnect cleanup and client-message relay.
The AMD64 GameServer build, native tests and spot tests passed. The deployed server
initialized and received all 144 shard worlds with no unread bytes. A new player entry
through this corrected server has not yet been verified.

The latest captured client failure, `2N[2026-12-12 14-59-44]_12_22 TestShard_TEST.dmp`,
occurred in `CNIFWnd::FindChildById` while `InitializeGameWindows` restored the community
block list. `GetCommunityTabWnd` read the community pointer through an obsolete x86
layout overlay. It now accesses `CNIFGuildWnd::m_pCommunityView` through the actual class.
The AMD64 client and client record tests built successfully; resource layout and production
archive round-trip tests passed. The executable was backed up and deployed to the active
Client directory. Startup remained responsive. Successful world entry with this build
has not yet been verified.

## Live server startup and SMC verification (2026-12-12)

The active runtime now passes AMD64 GameServer and ShardManager startup. Both loaded their
reference tables. GameServer loaded all 144 world-list entries from ShardManager and consumed
the entire packet. SMC logged in and displayed both services on the active shard. The old
reference-data failure described below is historical. The active runtime report is
C:/Joymax_Bins_VT/ServerFiles/Report/Startup-Analysis.txt.

The startup fixes cover unsupported legacy-incompatible reference entries, typed world and
fortress records, quest pointers, native monster-spawn and AI pointer transport, and region
availability. The GameServer executable matches the validated x64 build. The deployed
ShardManager uses the earlier corrected build and remains running. The latest x64 build
includes both targets and passed native and spot tests. A fortress placement warning, other
legacy-data warnings and SMC plugin warnings remain. Character login was not tested.

## Current local checkpoint (2026-12-12)

The requested active runtime directory C:/Joymax_Bins_VT/ServerFiles is now explicitly deployed
from the AMD64 package with original files preserved under its _Backup/BeforeDiagnostics-*.
Deployment hashes are recorded in build/x64/_Build/reports/deployment.json. The certificate
subdirectory and process were not replaced. Builds do not automatically redeploy this directory.

Diagnostics now create actual .txt/.dmp pairs inside that active directory's Report folder.
All eight deployed EXEs passed --diagnostics-self-test; the minidump exception streams contained
the expected 0xE0421880 code. An isolated test with an adjacent x86 dbghelp.dll also passed.
Capture-Report.cmd successfully captured a live GlobalManager from outside the process.
Evidence: build/x64/_Build/reports/diagnostics-validation.json and the actual runtime files.

Two additional dump failures were corrected: loading an adjacent x86 dbghelp in an AMD64
process, and using natural alignment instead of the four-byte Windows packing for exception
information. Caught dispatch faults and failed initialization now produce dumps as well.

The first GameServer diagnostics test exposed a genuine Lua shutdown access violation in
CNormalEvent::~CNormalEvent. Multiple static events closed the same temporary interpreter.
Script interpreters now initialize on first use, initialize both pointers, release replaced
temporary states and clear aliases on close. Repeated close/destruction is safe. Tests exercise
the actual Lua implementation and standard libraries, temporary-state replacement and reuse.
All eight native self-tests then exited successfully, including GameServer.
The x86 process-exit probe also found MapDataCleaner running after its map had been destroyed.
Its construction order now makes cleanup run before map destruction on both architectures.
The final eight-process diagnostics/exit probes passed for both x64 and x86 after that fix.
The active runtime's Report/Startup-Analysis.txt summarizes the real loading failure separately
from the intentionally generated self-test dump examples. Source, backup and deployed symbols
remain local; no GitHub changes were uploaded.

Live startup investigation found and corrected stale certification addresses, adapter selection,
missing staged data assets and a four-byte pointer in the local 0x6009 work queue. Local job
messages now retain native addresses while network IDs remain fixed width. Startup checks honor
failed initialization rather than logging success. A fresh/empty _WriteOutResetPlayTime table is
handled by an initial reset and an atomic insert/update, instead of repeated assertions.

All eight servers now have independent startup/runtime text reports under ServerFiles/Report.
Incoming packet metadata is opt-in; bodies are excluded. Reports rotate at 16 MiB. Gateway's
legacy ImageTrans dependency is replaced by an actual native captcha renderer using the format
consumed by CIFBltImage. Renderer decoding, report rotation and native local job pointer tests
pass in both the AMD64 and x86 native suites. The final complete AMD64 build and native tests
passed (private/complete-runtime-final-x64.log). The x86 server suite and native tests also
passed; private/gateway-captcha-verified-x86.log includes the latest Gateway comparison.

The five requested SQL databases are ONLINE. A read-only ODBC integration probe used the
certified shard SQL credentials to call the account silk procedure and compare all three returned
balances to SK_Silk. The values matched. Character loading itself remains unverified because
the shard reference data currently prevents full initialization.

The active SRO_VT_SHARD contains 24 enabled _RefMagicOpt rows with unsupported trade-option
codes: 0x73747274, 0x696E7474, 0x00687074 and 0x006D7074 (MATTR_TRADE_*).
They are absent from this implementation and from the supplied original ShardManager's code
constants. Their associated modern item groups also need compatibility review. They were not
deleted, disabled or silently treated as another stat. GameServer and ShardManager now report
the unsupported IDs/names and abort reference initialization without producing an assertion dump
for every row. Matching reference data or an explicit implementation of those features is still
required. Full server/gameplay readiness has not been achieved.

Runtime evidence: build/x64/_Build/reports/runtime-startup.json and the per-process Report logs.
GlobalManager, MachineManager, GatewayServer, DownloadServer, FarmManager and AgentServer
reached their initialization-complete messages in the native startup probe. Gateway used the
native captcha renderer. Agent's original fallback reported XTrap deactivated because no
native provider is present; that initialization message does not prove anti-cheat readiness.
Build evidence: private/server-captcha-final-x64.log, private/gateway-captcha-verified-x64.log
and private/server-captcha-final-x86.log. Test processes are stopped after the startup probes;
the user's existing Replace.Certification process is left running. No GitHub upload was performed.

Both requested applications now compile and link as genuine AMD64 executables:

- `build/x64/ServerFiles/SR_GameServer.exe`: PE machine `0x8664`.
- `build/x64/Client/sro_client.exe`: PE machine `0x8664`.

The client build also stages verified AMD64 D3DX9_43.dll, D3DCompiler_43.dll and
GFXFileManager.dll. Evidence: `private/client-native-tenth-build.log` and
`build/x64/_Build/reports/Fast-client-client_record_tests.json` (`success: true`).
The combined GameServer/native_tests/spot_tests/client_record_tests build passed
(`private/gameserver-quest-native-final.log`). The earlier compile-failure checkpoints
below are historical and are superseded by these actual executable build results.
The root `complete` AMD64 build succeeded and verified all 35 required output paths as
`0x8664`, with no missing outputs (`private/complete-native-final-validation.log` and
`build/x64/_Build/reports/Fast-complete.json`). The final native test suite also passed
(`private/native-final-test-suite.log`): thread/wire/file contracts, encrypted PK2 persistence,
all 16 SMC plugin factories/GUI exports, both engine pools, client allocator, gameplay records
and client archives. Rust certification tests passed 40 tests; two live integration tests
remain intentionally ignored. Layout, Server.cfg and cleanup fixture checks passed.

The full x86 client comparison was started as an additional compatibility check and stopped
after the required AMD64 build and test suite completed. It is not a successful full x86
client build. The completed x86 GameServer and client record regression results below remain
valid; their reports are separate from that interrupted optional build.

Native quest/event buffers, mission server/text addresses, dialog contexts and event
argument readers retain full addresses. Regression tests use addresses above 4 GB while
checking independent 32-bit quest IDs, timers and unchanged event-daemon packet lengths.
The x86 GameServer comparison also rebuilt and passed native_tests and spot_tests
(`private/gameserver-quest-x86-final.log`).

Client regressions pass with both toolchains (`private/client-dialog-tests-x64.log` and
`private/client-dialog-tests-x86.log`). They cover production archive round trips, four
primitive headers, Vorbis rounding, pooled records, native queued actions, animation state
slots, NPC dialog rows, geometry caches and the production message dispatcher. Dispatcher
tests verify HWND/WPARAM/LPARAM and multiple-inheritance adjustment. Quest objective text
uses native varargs slots while preserving the fixed-width packet counter buffer.

Environment-map, bump-map and texture-animation modifiers read their actual ModData
members and texture objects. Geometry/animation caches, skeleton owners, navigation cell
and mesh addresses, script animation handles and local callback arguments retain native
width. Numeric animation indexes, object IDs and wire fields retain their original width.
Two inherited reconstruction errors were corrected: market packets send TidGroupID instead
of a process address, and index-based script animation deletion uses the numeric animation
table instead of a runtime handle.

The earlier compile-only checkpoint did not launch servers. The live startup checks above
supersede that limitation; login, client rendering and gameplay remain unverified. Inherited partial offset views still require runtime
migration review. Binary-only legacy dependencies remain separately inventoried; a native
source build does not establish that those providers are available as AMD64.
In particular, AgentServer requires an AMD64 XTrap4Server.dll; only the original x86 DLL
is available locally and no implementation source is present. It was not relabeled, copied
into the native package, or replaced with a bypass. No changes
have been uploaded to GitHub since the user's upload suspension.

## Build configuration and layout

Root build.cmd/build.ps1 are the only public build entry point. The default is complete/x64/Fast.
The complete graph includes 30 native C++ EXE/DLL outputs plus the Rust CertificationServer.
It includes sro_client.exe, Silkroad.exe, SMC, all 16 SMC plugins, CommonGuiControl.dll,
GFXFileManager.dll and ServerFrameworkRes.dll. Microsoft D3DX runtime DLLs are staged and
verified after a successful native client build.

Only build/x64 and build/x86 exist at the build root. Each architecture has ServerFiles, SMC, Certificate and Client product folders.
Objects, libraries, symbols, imports, logs, reports, requests, tests and Rust caches are under
_Build/. Fast/Release share this
architecture directory; Ninja rebuilds when flags/defines change. The IDE configurations use
these same commands and paths, including the SMC/SMPlugins subdirectory.

Any failed attempt records success=false; old or partial outputs cannot establish a successful
build. Required outputs are verified individually by COFF machine field, including missing files.

## Earlier migration checkpoints (historical)

The entries below record the migration sequence. Their earlier compile failures are superseded
by the current checkpoint above; runtime limitations remain applicable.

### Verified successful work

- Native AMD64 builds now produce GatewayServer.exe, DownloadServer.exe, FarmManager.exe,
  AgentServer.exe, GlobalManager.exe, MachineManager.exe and SR_ShardManager.exe in ServerFiles/.
- All five server variants of BSLib, BSNet and ServerFramework build as AMD64 (15 libraries).
- smc.exe, CommonGuiControl.dll and all 16 SMC plugins build as AMD64. Native loader tests
  load/unload every plugin, resolve its actual factory export, call the reserved-request rejection
  path and verify all 28 GUI ordinal exports. GUI login and live administration remain untested.
- The client pooled STL allocator compiles with modern MSVC. Its native test verifies actual
  standard-string allocations return to the pool, all small-block size classes, repeated reuse,
  container growth/copy/destruction, 32-byte alignment and allocation-size overflow rejection.
- Engine object/instance pools pass x86 and AMD64 tests in both server and client builds:
  block growth/ownership, native links, 32-byte typed alignment, destruction, full-width vtable
  reuse and client size classes. Native block headers reserve separate guard bytes.
- GFXFileManager.dll builds as AMD64 and is staged into ServerFiles/, SMC/ and Client/.
  Native x64 and x86 tests load the actual DLL, create/write/read plain files, and create,
  close/reopen and read an encrypted PK2 container. Cross-architecture tests also passed:
  AMD64 reads an x86-created encrypted PK2/plain file, and x86 reads the AMD64-created files.
- The x86 server_suite built 28 outputs with machine 0x014C: eight server EXEs, smc.exe,
  CommonGuiControl.dll, all 16 SMC plugins, GFXFileManager.dll and ServerFrameworkRes.dll.
  Thread/file/wire, PK2, all plugin factories and pooled client allocator tests passed on x86.
- CertificationServer.exe built natively with machine 0x8664 using portable MSVC-target Rust.
  Its test suite passed 40 tests; two original-server integration tests remain ignored.
- ServerFrameworkRes.dll built as a resource-only AMD64 DLL with machine 0x8664.
- Real 32-bit and 64-bit thread tests passed: suspended startup, resume, pointer context,
  join/handle release, recursive critical sections and scoped locks.
- Thread, synchronization, task and runtime-class declarations now have explicit AMD64
  in-memory layout checks while retaining their original x86 checks. AMD64 does not emit the
  unused x86 thread thunk. Simple-thread lifecycle functions live in SimpleThread.cpp.
- BSDebug uses AMD64 CPU context registers, full-width addresses and the 64-bit DbgHelp
  exports on AMD64. Its base-library translation unit compiles; other framework variants
  still depend on unported client allocators.
- The four client translation units changed by reviewed PRs compile with the x86 baseline.
- Git integration tests passed for review, backup, no-commit merge, conflict stop, abort and
  dirty-tree protection. Configuration tests cover both brace styles and quoted URLs/braces.
- Cleanup was run against the real generated build tree, including read-only disposable Git
  fixtures. Separate tests verified tracked-source/private-config and active-build protection.
- Private publisher/silk keys were extracted from the user's originals into ignored runtime
  configuration without printing them. Original game directories/configurations were preserved.

No game server/client was launched, no SQL migration was executed, and no live database or
full gameplay compatibility test was performed.

## GameServer and client source migration (2026-12-11)

The two requested application outputs, SR_GameServer.exe and sro_client.exe, still do not
build as AMD64. A successful launcher or test executable does not substitute for either one.

- Storage links now carry PCData*, CGItem*, STORAGE_UPDATE* and CGStorage* through the
  actual base/derived interfaces. The inventory parameter keeper is accessed by its member,
  rather than by the inherited x86 byte offset.
- Local AI event/action envelopes retain native pointer width. Specific CSNM callbacks keep
  32-bit game IDs, timers, flags and the -1 timer sentinel; only pointer-bearing arguments
  use native width. Current AI skill selection now carries const RefSkill* end to end.
  AI skill helpers use named reference fields and parsed-parameter pointers instead of x86
  offsets into strings, object records or pointer arrays.
- All 484 reconstructed client metadata overrides return SGWndRuntimeClass* for the parent
  link. The root/registry implementation is linked into the real client_record_tests target;
  registration, name lookup and ancestry preserve full native addresses.
- The production message-map encoder copies the native code pointer separately from MSVC's
  32-bit this adjustment. Real callback invocations verify both single and multiple inheritance
  on x86 and AMD64.
- Production message-stream tests copy/read 9,001 bytes across three nodes, distinguish
  owned and borrowed buffers, and verify the actual COS item-move serializer emits exactly
  nine bytes. No network integer was widened to accommodate a local pointer.
- Reviewed in-memory guards now cover message nodes, UI roots, timers, runtime records,
  geometry, dungeon navigation, dynamic vertex/index buffers and texture/effect caches.
  Their original x86 checks remain enabled. These guards alone do not establish gameplay
  or file/network compatibility for the complete applications.
- Client data registries, primitive/runtime branches, visual-change records, resource-manager
  caches and entity links now have measured AMD64 guards alongside their original x86 guards.
  The client regression target compiles these declarations with the real pooled STL settings.
- Quest/event script blocks, normal-event rewards, trigger conditions and timer declarations
  retain measured in-memory checks for both architectures. spot_tests also compiles
  server_port_layouts.cpp as a separate object so the production header checks do not pull
  unrelated asynchronous-job implementations into its runnable test executable.

Both architectures pass client_record_tests with the actual archive, message stream,
item-operation serializer, pooled allocator, metadata registry and callback encoder.
MSVC AMD64 syntax checking also passes AISkill.cpp, AITactics.cpp, AITactics_ExtRoutine.cpp,
AIState.cpp, the three reviewed storage-operation files, and the BasicQuest declaration.
This is translation-unit validation, not a successful GameServer link or runtime test.

The current source also rebuilds SR_GameServer.exe as x86 (machine 0x014C), and its
native_tests, spot_tests and client_record_tests all pass.
The native_tests, spot_tests and client_record_tests targets pass together on AMD64 after
this batch. The full application build still returns failure and reports both requested
executables as missing. The complete compiler inventory reaches independent failures across
remaining event, renderer, resource, gameplay and settings code; some translation units hit
MSVC's 100-error limit. Its diagnostic count is not a migration-completion percentage.

## Remaining source and dependency blockers

The full, client and SMC AMD64 targets were each attempted:

| Target | Current observed blocker |
|---|---|
| complete | Application ports remain in SR_GameServer, client |
| smc_all | Builds successfully; all plugin factory exports pass the native loader test |
| client | Pooled STL allocator tests pass; client interface/engine object layouts and remaining pointer conversions still need migration |

These are actual compiler failures, not missing architecture labels. Thousands of inherited
in-memory assumptions and raw offset accesses still need per-type review. Fixed-width network,
file and DB fields must remain explicit; do not globally widen DWORD or disable assertions.
The source inventory contains 4,256 C/C++ files and more than 13,000 assertion-line candidates;
text matches include false positives and are not a confirmed defect count.

The local ServerFiles/SMC audit found 47 original EXE/DLL inputs, all x86. Some can be rebuilt
from this source; binary-only legacy helpers cannot be converted by relinking them.
A concrete required dependency is XTrap4Server.dll: AgentServer/XTrap.cpp loads it in-process
and initialization fails if loading fails. This repository contains its interface, not its
implementation source. A compatible AMD64 implementation is required to preserve that feature.
AGENT_XTRAP_DETECTION_OFF does not remove the load/initialization. No anti-cheat checks were
disabled. Launcher now uses locally prepared official ATL/MFC packages matching MSVC 14.44.35207.
All five Microsoft payload hashes are verified before extraction. The native launcher
build now succeeds after the application memory-layout and callback ports;
modern compiler selection alone does not resolve source ABI or external binary compatibility.

## Reproduce and inspect

```powershell
./build.ps1
./build.ps1 -Target client
./build.ps1 -Target smc_all
./build.ps1 -Target @('native_tests','framework_resources')
./build.ps1 -Target certification
./build.ps1 -Target certification_tests
./build.ps1 -Architecture x86 -Target server_suite
```

Logs: build/<architecture>/_Build/logs. Required-output and success reports:
build/<architecture>/_Build/reports/Fast-<target>.json. Examples include Fast-complete.json,
Fast-client.json, Fast-smc_all.json, Fast-certification.json and Fast-server_suite.json.
The report also records the compiler and SDK selected by the environment.
Runtime dependency inventory: build/x64/_Build/reports/runtime-dependencies.json.
Reviewed external changes and withheld requests: project/PR-REVIEW.md.

## Follow-up build and product-layout corrections

The System, SockSystem, IFile, CFileMem, CFileLegacy and CFileMM in-memory declarations now
retain x86 checks and validate native pointer/handle layouts explicitly on AMD64. File size,
position and context identifiers remain 32-bit. Native tests verify independent memory-file
contexts, clamped writes, EOF, disk-file writing, mapped-file reading and cleanup.

CertificationServer and ServerFrameworkRes build into Certificate/ and ServerFiles/ respectively;
SMC and plugins build into SMC/, and the client/launcher into Client/. Compiler symbols and DLL
import libraries are kept in _Build/. No legacy x86 DLL is copied into an AMD64 product folder.
The driver records per-component exit codes, first compiler errors and missing outputs.
Independent certification builds continue after a native compilation failure, while the overall
result remains failure. Cargo's normal stderr no longer becomes NativeCommandError in PowerShell.

The complete C++ AMD64 port is still incomplete. Core server libraries and seven server programs
now link, while remaining applications are checked independently. Do not confuse a successful
library or selected-program build with a complete stack or tested gameplay.

Database indicators and row counts use SQLLEN/SQLULEN. Local trigger arguments preserve native
pointers. Gateway/Agent/GlobalManager relay contexts use stable 32-bit correlation IDs instead
of truncating pointers; IDs are invalidated when objects return to pools. Certification record
encoding retains the original six-, 559- and 40-byte wire layouts while keeping native pointers
out of serialized records. Local FILE_DONE events carry native pointers; progress and session
IDs retain their fixed widths. Native tests cover these contracts and known MD5/Blowfish vectors.

Shard reference/instance records and local navigation contexts now retain native pointers.
Native x86/x64 tests verify unchanged 47/53-byte party messages and the 18-byte world-position
message, native skill parameter pointers, and member callbacks with multiple inheritance.
SR_ShardManager links as AMD64; its database/gameplay runtime remains untested.

## GameServer migration checkpoint

Reviewed GameServer in-memory declarations now check both native AMD64 and inherited x86
layouts for AI, world/layer objects, characters, inventories, lobby entries, quests, shops,
social managers and asynchronous database jobs. Network/file fields keep their original widths.
Assertions remain enabled; these changes do not establish complete GameServer runtime support.

Async-query results now pass an AQ_Base pointer through character/player/pet virtual methods
and every query completion caller. Player record lookup and nearest-teleport selection use
named fields rather than x86 byte offsets. Quest persistence uses sQuestManagerData directly;
the obsolete fixed-offset PC_QUEST_DATA_HEAD overlay has been removed.

Map spots use stable 32-bit protocol tokens instead of truncated pooled addresses. Tokens are
invalidated on both release paths and are not reused when a pooled address is recycled.
`./build.ps1 -Target spot_tests` compiles the real spot, message and synchronization code.
It passes on x86 and AMD64 for 1,200 allocation/release cycles, stable live identifiers,
distinct recycled identifiers, and matching 20/24-byte stream/message encodings.

The GameServer schedule notification reader no longer clears live std::string objects with
memset or reads through a NULL massive-message pointer. It uses a shared field-based reader;
native tests verify all three operation values, a 222-byte notification with a 200-byte name,
valid string reuse and rejection of a missing message.

The updated GameServer and quest sources rebuild and link successfully on x86 (PE 0x014C).
The final x86 run also passes native contract and spot serialization tests. The existing
seven AMD64 server programs, SMC/plugins, GFX and both allocation-pool variants were rebuilt
or reverified successfully alongside these changes; their native tests pass.

SR_GameServer.exe and sro_client.exe still do not have successful AMD64 builds.
Silkroad.exe now builds as AMD64; see the launcher validation below.
Remaining GameServer class declarations, raw offsets and local pointer conversions continue
to fail native compilation. The complete target must continue returning failure until all
required AMD64 outputs are produced and verified.

## Native local contexts and world declarations

Region/cache, public-instance, battle-arena, siege, equipment, COS and skill-result declarations
now retain their inherited x86 checks alongside explicit AMD64 checks. This is an in-memory
migration; fixed-width message/file data still requires field-by-field serialization.

Character backup methods take std::list<std::string>* directly throughout players, COS,
pets and the COS manager. Region transitions take CRegion pointers; position queries return
their actual output pointer. Teleport capability calls take GOBJ_SPAWN_INFO pointers. Factory
initialization preserves message/data pointers through native-width local arguments, and
GAME_POINT preserves its local AJ_POINT_RECORD pointer. Identifiers remain DWORD.

Local object events have explicit native pointer writes and matching pointer reads across
world, siege, quest, monster and trigger handlers. Scalar fields remain DWORD/BYTE. Tests mix
native pointers with unaligned scalar fields and verify complete pointer recovery.

STORAGE_UPDATE keeps its original six DWORD values (24 bytes). Separate AMD64-only local
context holds item/owner pointers; reset, copy and pool reuse retain the intended ownership.
StorageUpdate.cpp contains the production initialization/reset methods used by the tests.
Transaction parameter slots that carry strings, objects or reference data preserve native
pointers; their numeric network encoders/readers still explicitly use DWORD. Log formatting
receives native pointer context separately from the fixed-width database log columns.

Character modifier keys preserve the full item/source pointer. CharacterParam.cpp contains
the original calculation/link/pool methods, shared by GameServer and the native tests.
Tests verify two keys with identical low 32 bits remain distinct on AMD64, linked values
update through the complete source pointer, removal keeps the other modifier, and all
parameter/category objects return to their pools. These tests also exercise storage context
copy/reset and the existing spot token/serialization checks through the spot_tests target.

## Local event, storage and client resource validation

The latest GameServer comparison build and native_tests/spot_tests passed on x86.
AMD64 native_tests/spot_tests cover full-width local event pointers, storage-update
context, distinct parameter-modifier keys with identical low 32 bits, spot-token
reuse and fixed-width message serialization. Storage pointer context is separate
from the six original DWORD parameters; database and network fields remain fixed-width.
Production character-parameter and storage-reset methods are linked into these tests.

Client ObjGeneralInfo and SLight now have measured native memory-layout guards,
with all original x86 checks retained. client_record_tests passes on x86 and AMD64
using the production ObjGeneralInfo and CJArchiveFm implementations. Empty, short,
SSO-boundary and heap-backed ASCII names preserve the original 16-byte scalar
framing and round-trip without serializing native string or pointer internals.

The latest full AMD64 GameServer attempt still fails in item pointer conversions,
composite timed jobs, world-controller and arena layouts. The game client EXE is also incomplete; the launcher subsequently built as AMD64. Passing focused tests does not establish gameplay compatibility.

## Typed summon and teleport follow-up

GItemExpendable.cpp now compiles as AMD64 with pointer-truncation errors enabled.
Summoner lookup returns CInstanceCOS*, siege/mercenary lookup vectors hold actual
reference-row pointers, and teleport-state calls pass const void* directly. Collection
book lookups take const char*. Related code uses named inventory, reference ID, level,
HP and resource-name fields rather than inherited byte offsets. Fixed-width IDs and
numeric timed-job log slots retain their original meaning.

Measured AMD64 guards now cover composite item jobs, world controllers, Roc leave
handlers and point-arena/NPC data. The complete updated GameServer links as x86 and
passes native_tests/spot_tests. AMD64 still fails in damage contexts and further
storage-operation/object declarations; no AMD64 GameServer EXE is claimed.

Client dungeon block/object declarations also retain x86 guards beside measured
AMD64 offsets. The client_record_tests translation unit compiles those declarations;
their loader remains field-by-field and fixed-width. The AMD64 resource tests pass.

## Native launcher build and focused validation

Silkroad.exe now builds as AMD64 (PE 0x8664) in build/x64/Client and as x86
(PE 0x014C) in build/x86/Client. Measured native guards cover its MFC UI classes,
network data, peer table, file-transfer policies and archive streams. Original x86
layout guards are retained. Wire IDs, file headers and resource structures remain fixed-width.

CAutoFileManager accepts PFN_FM_CALLBACK directly on both architectures. PackCallback
has the actual three-argument callback signature; callers no longer truncate function
addresses. gfx_tests links the production DLL owner, loads the actual GFX DLL, checks
manager ownership, triggers the callback through the DLL and verifies release/unload,
alongside the existing plain-file and encrypted-PK2 persistence tests. These pass on x86
and AMD64. No test opens a live game resource container.

The network start context preserves HWND, and the launcher/client decimal command-line
handshake shares native-width formatting/parsing. client_record_tests checks a value with
nonzero upper pointer bits on AMD64, including parsing followed by ordinary client arguments.
ShellExecute status comparisons also retain their native result width.

test_launcher_resources.py verifies the PE machine, seven dialog templates and main icon
of both launcher outputs by mapping resources without executing application code. GUI startup,
patch-server connectivity, launching the game and live SQL/gameplay remain untested.

Remaining unbuilt AMD64 programs: SR_GameServer.exe and sro_client.exe. The complete target
must continue reporting failure until both build and all required runtime dependencies and
integration checks are satisfied.

## Client effect declaration and lifetime checks

The IInterfaceVariable/SIFTVariable, effect reference/group/element and render-data
memory declarations now retain their original x86 guards beside measured AMD64 guards.
The effect lists retain their actual compiler pointer-to-member representation, including
40-byte lists of complete groups and 56-byte lists of forward-declared elements on AMD64.
Render vertices remain 24 bytes and serialized render states remain nine DWORDs (36 bytes).
SEFRenderData serializes resource names/counts separately, never native resource pointers.

client_record_tests now links the real CEERefObject and engine pool implementations. It
checks immediate/deferred retirement, virtual retirement-hook dispatch, intrusive-list
insert/remove/pop/clear, full-width launcher handles and the original resource archive
round trips. These tests pass on both architectures. Variant payload copying and rendering
are not covered; the inherited SIFTVariable shallow-copy issue remains documented in its header.

The next observed game-client failures are further effect/engine declarations and native
pointer assumptions. sro_client.exe remains unbuilt on AMD64; successful tests of these
components do not imply a working client.

## Damage, party and interaction context follow-up

The damage virtual dispatch chain preserves native attacker/hit-context pointers across
players, NPCs, mobs, COS and world controllers. Numeric damage amounts and flags retain
their original widths. The inherited self-hit result can carry the hit context, so the
local result also uses INT_PTR. Death-result pointers, dealt-damage context and related
world-controller target/error pointers no longer pass through 32-bit argument slots.
Party output takes a local pointer, quest-name achievement lookup takes const char*, and
interaction/drop calls preserve the native pointer arguments while keeping IDs/counts DWORD.

Storage-operation, summoned-COS and pet timed-job declarations have measured AMD64 guards
with the x86 guards retained. The character member-function-pointer guard accounts for the
native multiple-inheritance representation. The skill-parameter presence helper now tests
for NULL directly instead of narrowing a pointer to DWORD; owner presence checks do likewise.

GObjChar.cpp and GCharAbnormalStatusMgr.cpp pass native syntax compilation. The complete
updated GameServer links on x86 and native_tests, spot_tests and client_record_tests all
pass. The newest AMD64 GameServer attempt still fails at GCharAutoCommandActor.cpp lines
970/1044: automatic-command pointers enter the inherited DWORD event/AI dispatch interface.
That event route and additional not-yet-compiled source still require migration. No native
GameServer or game-client runtime success is claimed.

## Latest complete-target audit

The complete AMD64 build verifies 29 produced EXE/DLL paths with machine 0x8664,
including the native launcher, SMC/plugins, seven server programs and CertificationServer.
The two missing required outputs are exactly:

- build/x64/ServerFiles/SR_GameServer.exe
- build/x64/Client/sro_client.exe

Fast-complete.json records success=false and the compiler failures. In the complete graph,
further inventory-operation sources are reached: GPCInventoryOP.cpp still has an inherited
in-use-flag offset guard, a PCData pointer passed through the DWORD linked-storage interface,
and a raw owner/parameter offset and truncated modifier key. These require a coordinated
storage-interface/caller port; widening a cast at the final use would lose the original address.
The separate GameServer attempt also records the automatic-command event/AI dispatch blockers.
Neither executable has been replaced with an x86 file or a placeholder.

The public build root contains only x64/ and x86/. Logs and build reports remain under each
architecture's _Build directory. All source changes through the verified damage/client-effect
batch are published on the fork's development branch.

## Local-only continuation

The user has suspended all GitHub uploads. Changes after dc3e0299 remain local; no push
is authorized until the user explicitly permits it again.

The current local source ports character/monster/COS inventory initialization to CharData*,
proxy chat to string/vector pointers, trap-event outputs to GOBJ_PLACE*/WORD*, item-use
context to native pointer width, and storage operations to CMsg*. The transformation output
uses PC_TRANSFORM* instead of passing an address through DWORD. Local experience-sharing
maps now use pointer keys. The asynchronous character-data loader retains its NPC pointer
without narrowing it. Package orders and player level data also have typed local pointers.

The client font path carries SNGFont* through frame lookup, texture construction and text-board
setters. Native layout checks cover both font implementations, glyph records/caches, UI text
boards, party/guild/mentor records, client settings, render sockets and modifier palettes.
These are in-memory checks; the serializers keep their original scalar widths.

IModData now serializes through the real CJArchiveFm rather than a padded x86 cursor view.
The production reader/writer passes an exact 32-byte resource-encoding regression on AMD64,
including the header, float, five 32-bit words and four trailing bytes.

CProcess.cpp, CGFontTexture.cpp, CNGFontTexture.cpp, CTextBoard.cpp and CNIFTextBoard.cpp pass
native syntax compilation. Updated monster/NPC/character/COS/pet and expendable-item source
also pass individual AMD64 syntax checks. A full native application build remains required;
passing these checks does not establish that SR_GameServer.exe or sro_client.exe links or runs.

The current local continuation additionally replaces x86 window-procedure/user-data casts
with GetWindowLongPtr/SetWindowLongPtr, provides AMD64 C++ bodies for the three empty
CGWndBase assembly hooks while retaining the original x86 bodies, and keeps AI battle
range/delay outputs as DWORD even though its local state-entry envelope carries native pointers.
The corresponding client window-base/message-hook and AI battle translation units pass native
syntax checking. CGItemStorage's empty override now matches the native item-use context
signature; its real pooled translation unit also compiles as AMD64.

A full inventory after these ports still finds missing SR_GameServer.exe and sro_client.exe.
Remaining failures include unreconstructed/native-incompatible gameplay interfaces and many
client UI/resource/animation declarations. Do not infer either application's readiness from
successful isolated translation units or test binaries. All post-suspension changes remain local.

Final validation of this local batch: the x86 gameserver/native_tests/spot_tests/client_record_tests
build completed successfully, including machine 0x014C verification of SR_GameServer.exe and
all three test suites. The same three test suites pass on AMD64 (machine 0x8664). The current
AMD64 application attempt still reports both requested application executables missing.
The current first application failure is a narrowed local parameter-source key in
GObjCOS_Mercenary.cpp; player gameplay/quest pointer interfaces and additional client UI/render
source also remain in the full compiler inventory. This is an incomplete migration.
