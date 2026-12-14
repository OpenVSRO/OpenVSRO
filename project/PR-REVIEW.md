# Upstream pull request review

## 2026-12-14 review

GitHub listed 18 open and 22 closed requests. Eight of the closed requests were marked as merged.
The local review checkpoint moved from `2a0c19ed` to `2ed28e3a`, a range of 23 commits.
The integration uses the local AMD64 layout assertions, build entry point and runtime configuration.
GitHub was used as a read-only source.

| PR | Upstream status | Local decision |
|---|---|---|
| [50](https://github.com/OpenVSRO/OpenVSRO/pull/50) | Open | Applied the fortress introduction and permission-field read before the member list. |
| [49](https://github.com/OpenVSRO/OpenVSRO/pull/49) | Open | Applied both SMC reference-index loop fixes. |
| [48](https://github.com/OpenVSRO/OpenVSRO/pull/48) | Open | Integrated the client fixes, preserving the native exchange bounds, item-group IDs, Devil avatar storage mapping and map marker layout. Storage withdraw uses the selected storage item. |
| [47](https://github.com/OpenVSRO/OpenVSRO/pull/47) | Open | Integrated system information and shop reference parsing changes. |
| [46](https://github.com/OpenVSRO/OpenVSRO/pull/46) | Open | Integrated engine and resource corrections. Preserved the local bounded WAV reader, native model-owner pointer and invalid-channel handling. |
| [45](https://github.com/OpenVSRO/OpenVSRO/pull/45) | Open | Added guarded account and shard SQL migrations. The local rental procedure and playtime row already exist. Read-only inspection confirmed the two remaining database differences. |
| [44](https://github.com/OpenVSRO/OpenVSRO/pull/44) | Open | Read the SMC event ID as a DWORD, matching the ShardManager writer. |
| [43](https://github.com/OpenVSRO/OpenVSRO/pull/43) | Open | Integrated playtime ordering, dirty records, rename reporting and item-log values. The storage update pointer stays in typed native context. |
| [42](https://github.com/OpenVSRO/OpenVSRO/pull/42) | Open | Integrated failure replies, package error width and guild GP cleanup. Kept the already corrected B471 response. |
| [41](https://github.com/OpenVSRO/OpenVSRO/pull/41) | Open | Documentation cleanup for already fixed GameServer cards. |
| [40](https://github.com/OpenVSRO/OpenVSRO/pull/40) | Open | Documentation cleanup for already fixed quest cards. |
| [39](https://github.com/OpenVSRO/OpenVSRO/pull/39) | Open | Documentation cleanup for already fixed ShardManager cards. |
| [38](https://github.com/OpenVSRO/OpenVSRO/pull/38) | Open | Documentation cleanup for already fixed network and framework cards. |
| [36](https://github.com/OpenVSRO/OpenVSRO/pull/36) | Open | Integrated the Blowfish short-input fix. The proposed separate dump process requires integration with the local reporting lifecycle. |
| [34](https://github.com/OpenVSRO/OpenVSRO/pull/34) | Open | Integrated duplicate event-zone support and typed NPC/guild lookups. The corresponding ODBC row-size, Lua ownership and keep-alive lock fixes exist locally. The alternate build and broad layout changes need independent verification before replacing any local equivalents. |
| [33](https://github.com/OpenVSRO/OpenVSRO/pull/33) | Open | Integrated transport-local event filtering and the berserk kind guard. Startup, patching and multi-Agent login need live coverage before changing their allowlists. |
| [32](https://github.com/OpenVSRO/OpenVSRO/pull/32) | Closed | Integrated the upstream quickslot/guide, audio preferences, map labels, camera and display fixes, plus compatible client changes from the PR. The previously verified WAV crash fix remains in use. |
| [30](https://github.com/OpenVSRO/OpenVSRO/pull/30) | Merged | BattleArena world classification was already applied locally. |
| [29](https://github.com/OpenVSRO/OpenVSRO/pull/29) | Closed | Arena creation already reads world before layer. |
| [28](https://github.com/OpenVSRO/OpenVSRO/pull/28) | Merged | Siege world methods were already applied locally. |
| [27](https://github.com/OpenVSRO/OpenVSRO/pull/27) | Open | The local final stop update stays in place. Added the latest master fix for source coordinates in destination-move replies. |
| [26](https://github.com/OpenVSRO/OpenVSRO/pull/26) | Merged | Compound-object kind fallback and ride model lookup were already applied locally. |
| [25](https://github.com/OpenVSRO/OpenVSRO/pull/25) | Closed | Its resource set is already local. The upstream replacement certification and billing service uses a different schema and workflow from the local eight-pair setup. |
| [23](https://github.com/OpenVSRO/OpenVSRO/pull/23) | Merged | PML scrollbars, character selection sorting and academy messages were already applied locally. |
| [22](https://github.com/OpenVSRO/OpenVSRO/pull/22) | Open | The standalone compiler migration targets x86. Kept the local AMD64 build and ABI checks. |
| [21](https://github.com/OpenVSRO/OpenVSRO/pull/21) | Closed | The guild emblem lookup already takes a DWORD identifier. |
| [20](https://github.com/OpenVSRO/OpenVSRO/pull/20) | Closed | The local system information implementation is already present. Later compatible changes came through PR #47. |
| [19](https://github.com/OpenVSRO/OpenVSRO/pull/19) | Closed | Checked special-item list access was already present. |
| [18](https://github.com/OpenVSRO/OpenVSRO/pull/18) | Closed | Integrated compatible client UI corrections. Kept the established local AgentServer and XTrap configuration where the versions diverge. |
| [17](https://github.com/OpenVSRO/OpenVSRO/pull/17) | Closed | Attached-effect Y rotation was already present. |
| [15](https://github.com/OpenVSRO/OpenVSRO/pull/15) | Closed | Combo-box row order was already present. |
| [14](https://github.com/OpenVSRO/OpenVSRO/pull/14) | Closed | Integrated remaining compatible UI changes alongside the existing event and selection code. |
| [8](https://github.com/OpenVSRO/OpenVSRO/pull/8) | Closed | Repository-wide layout proposal. Local source paths and build graph take precedence. |
| [7](https://github.com/OpenVSRO/OpenVSRO/pull/7) | Closed | Alternate build and authentication configuration. The local build and cluster configuration cover those roles. |
| [6](https://github.com/OpenVSRO/OpenVSRO/pull/6) | Merged | IDE baseline is already in local history. |
| [5](https://github.com/OpenVSRO/OpenVSRO/pull/5) | Merged | Original market, stall and guild UI fixes are already in local history. |
| [4](https://github.com/OpenVSRO/OpenVSRO/pull/4) | Closed | Compared startup, rendering, effects and UI changes. Integrated a compatible remaining change and retained local launcher, item parsing and reference data behavior where the implementations differ. |
| [3](https://github.com/OpenVSRO/OpenVSRO/pull/3) | Merged | Original install guide is already in local history. |
| [2](https://github.com/OpenVSRO/OpenVSRO/pull/2) | Merged | Initial IDE support is already in local history. |
| [1](https://github.com/OpenVSRO/OpenVSRO/pull/1) | Closed | The current generator locates the key by the executable's code structure, which supersedes a single expected binary hash. |

Master's contributor workflow and stock build files were reviewed alongside the code, while the fork
continues to use its existing workflow and build configuration. The SQL scripts passed SQL Server
parsing and remain separate from the live database. Local binaries are staged in `build/x64`.
The source integration has no merge commit and was not pushed.

Validation includes the full AMD64 build, native contracts, client resource archive round trips,
all 16 SMC plugin loader checks, GameServer gameplay and navigation self-tests, and the client
audio, interface and map data checks.
The map data check resolved all 395 labels. An in-game session on the newly built package remains
unverified.

The package was subsequently deployed to the active ServerFiles, Client and SMC directories.
Certification, the core servers and the single configured AgentServer/GameServer pair initialized.
The installed client passed the audio, interface and map data checks again. The pre-activation
login probe reached GatewayServer and returned code 4. An operator must sign in to SMC and start
the shard service before account and character entry can be verified. The database migrations
remain unapplied.

## 2026-12-11 review

Reviewed the eight open requests returned by GitHub's API on 2026-12-11 against upstream
`438cdc709afe55e323c835a49fc3a654b6e18c54`. Applied changes are separate commits with the PR
number and original head SHA in the message. The original developer's repository was not changed.

| PR | Decision | Evidence and limits |
|---|---|---|
| [30](https://github.com/OpenVSRO/OpenVSRO/pull/30) | Applied | Original BattleArena primary vtable at `0xAFF6F4`, slot 30, points to `0x5ECFD0`, which returns one. The missing override changes world classification. |
| [29](https://github.com/OpenVSRO/OpenVSRO/pull/29) | Applied | Original `CreateArena` at `0x6685E0` reads the first WORD into its world argument and the second into its layer argument at the `SetWorld` call. Source lookups use the same packed world/layer order. |
| [28](https://github.com/OpenVSRO/OpenVSRO/pull/28) | Applied | Original Siege primary vtable at `0xB00FDC` has slot 31=`0x5ECFD0` (returns one) and slot 45=`0x601C80` (reads member `+0x8C`). Both overrides were missing. |
| [27](https://github.com/OpenVSRO/OpenVSRO/pull/27) | Adapted | `CGObjChar::StopMove` sends the final `0xB023` position update only when its notification argument is nonzero. Changed only that argument; kept the baseline's newer `Turn(fElapsed)` and formatting. Needs an in-game movement regression test. |
| [26](https://github.com/OpenVSRO/OpenVSRO/pull/26) | Applied | Original client `0xBE92B0` branches to the simple-compound factory for out-of-range type-three kinds; it does not return a small integer as a pointer. Original `0x9CEC60` reads the rider's LOD through `this`, matching the correction. |
| [23](https://github.com/OpenVSRO/OpenVSRO/pull/23) | Applied missing parts | Original CIFPML secondary vtable at `0xD9D990` points to `0x649D50`; the body links the scrollbar, updates the scrollable flag, then the range. Also supplied the missing member-name formatting argument. Character-selection multimap changes were already in the baseline and were not duplicated. The four changed client translation units compile with the baseline compiler. |
| [25](https://github.com/OpenVSRO/OpenVSRO/pull/25) | Resource-only subset | Imported only the menu/icons needed to build `ServerFrameworkRes.dll`. Rejected the new C++ billing/certification implementation as-is: its 16,384-byte request buffer repeatedly receives 1,024 bytes without limiting the call to the remaining capacity, and writes a terminator before checking overflow. It also waits only two seconds for its listener before destroying shared state; live DB and shutdown behavior need separate validation. No SQL script was executed. |
| [22](https://github.com/OpenVSRO/OpenVSRO/pull/22) | Not applied as a whole | This is an x86 compiler migration, not an AMD64 port. It comments out incompatible layout assertions, changes STL/container behavior, and changes PE protection flags. Importing it wholesale conflicts with this fork's explicit layout checks and does not satisfy x64. |

The vtable and instruction checks used the user's local original executables as read-only input.
No original executable or private game data was committed. Binary comparison and compilation
do not substitute for full client/server gameplay, networking, database, or exploit testing.

When upstream later merges an equivalent change, review `git cherry` and the actual merge
diff. Adapted or partial patches may not have the same patch ID; this table records those cases.
