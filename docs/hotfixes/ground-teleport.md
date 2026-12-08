# Automatic ground teleporter hotfix

## Symptom and cause

Stepping onto a valid ground teleporter, such as a Donwhang Cave entrance/exit or a linked Chin's Tomb gate, could do nothing. Two independent four-byte layout errors in `CGObjPC::UseTeleport()` prevented the common automatic teleport path from selecting its destination.

The reference executable for this repair is the original `SR_GameServer.exe`, SHA-256 `1FE778209F485870F420D81B936540DE5814CACC24A044C0B33E7AFCFDD43707`, analyzed in place with Ghidra during the earlier investigation. The same repair subsequently worked in the previous GameServer build, as confirmed by the user. This repair was initially ported onto `master` commit `81e3146a3eb3f3d11ec41d39428b090f59eadebc`. The refreshed master integration and current combined build are documented in [temple-gate-names.md](temple-gate-names.md).

## Changes

### Read the event type from the declared string member

`RefTeleportLinkedEvent::str20` is a `std::string` at record offset `0x20`. The old code treated offset `0x24` as the string-object base. With the original compiler's string layout, that applies the four-byte internal buffer offset twice: the stored `TELEPORT` value was observed as `PORT`, making the type comparison return without teleporting or sending an error.

`GObjPC.cpp` now includes `ServerCommon/RefData/RefDataTeleport.h` and reads `reinterpret_cast<const RefTeleportLinkedEvent*>(pTarget)->str20`. `RefDataTeleport.h` adds `C_ASSERT(FIELD_OFFSET(RefTeleportLinkedEvent, str20) == 0x20)` so an incompatible record layout fails compilation.

Ghidra evidence in the original `CGObjPC::UseTeleport()` at `0x004EF480`: instruction `0x004EF69B` reads the string capacity at record `+0x38`; `0x004EF6A1` / `0x004EF6A6` select the pointer or inline text at record `+0x24`. These accesses correspond to a string object at `+0x20`.

### Obtain the first link through the typed teleport accessor

`RefTeleportRow::vecLink` starts at record `+0x38`; the original compiler's vector begin/end/capacity pointers are at `+0x3C`, `+0x40`, and `+0x44`. The old `Vector3C_Front()` helper treated `+0x3C` as the vector object itself. It consequently compared the real end and capacity pointers. In the observed one-link records those pointers were equal, so it reported an empty vector and returned null. Correcting only the event-type string would leave this second failure in place.

`CGObjPC::UseTeleport()` now obtains `const RefTeleLink* pLink = pTeleport->GetLink(0)` and uses its declared `pTargetTeleport` field for target checks and `SetTeleportState()`. The existing `RefTeleportRow` declaration already asserts that `vecLink` is at `0x38`. The faulty helper had no other source callers; its definition in `GObjPCTokenMap.cpp` and declaration in `GObjPC.h` were removed, and the historical layout comment was corrected.

Ghidra evidence in the original first-link helper at `0x004F88D0`: instruction `0x004F88D6` reads begin at record `+0x3C`, `0x004F88E0` reads end at `+0x40`, and `0x004F88FE` obtains the first link.

## Preserved behavior and limits

The repair preserves the base character checks, event notification, one-link assertion, riding/trading and teleport-state checks, `CheckTeleportLink()` restrictions, error replies (`0x300C` with `0x0C03` / `0x0C04`, or `0xB05A` for a rejected link), and the destination transition `SetTeleportState(target, 1, 3, 0.01f, 1)`.

The shared automatic ground-teleport path is corrected for zones with valid reference links. A zone without a configured destination still requires separate data investigation. No reference-table rows or restrictions are changed. The separate teenage-shard teleport-name access is outside this two-defect repair.

## Changed source files

- `40-ContentsServers/SR_GameServer/Object/GObjPC.cpp`
- `40-ContentsServers/SR_GameServer/Object/GObjPC.h`
- `40-ContentsServers/SR_GameServer/Object/GObjPCTokenMap.cpp`
- `40-ContentsServers/ServerCommon/RefData/RefDataTeleport.h`

## Validation

The previous implementation was validated against the original instructions and loaded reference records, and the user confirmed the previous deployment's ground teleport retest succeeded. The original executable's two relevant functions were checked again in Ghidra for this hotfix, with the same offsets confirmed.

A clean Windows x86 MSVC 2005 SP1 build of source commit `6826cff76d15aaf0560c2263fff0a7725a1f606b` succeeded. The resulting `SR_GameServer.exe` has SHA-256 `C0417FC3E61CDEE9E15D62E72F57E9E49454245CEDA5533E466DBF001970D8DA`. Its PE format, manifest resource, and static DLL imports were checked. The other seven server EXE hashes were unchanged.

Ghidra verification of the finalized hotfix image located `CGObjPC::UseTeleport()` at `0x004B4CE0` and the typed `RefTeleportRow::GetLink()` at `0x004938E0`:

| Rebuilt instruction | Verified behavior |
| --- | --- |
| `0x004B4DC0` | Reads event-type string capacity at zone record `+0x38`. |
| `0x004B4DC6` / `0x004B4DCB` | Selects its text pointer or inline buffer at zone record `+0x24`. |
| `0x004B4EB3` / `0x004B4EBE` | The inlined typed link accessor reads vector begin/end at teleport record `+0x3C` / `+0x40`. |
| `0x004B4EDF` | Obtains the first link from the real begin pointer. |
| `0x004B4EEC` | Calls the existing `CheckTeleportLink()` at `0x004D4E20` before the destination transition. |

The obsolete `Vector3C_Front` symbol is absent from the rebuilt PDB. Static verification artifacts are `ground-hotfix-original-6826cff7-console.log`, `ground-hotfix-fixed-6826cff7-console.log`, and `ground-hotfix-6826cff7-functions.json`.

## Deployment and gameplay retest

The verified GameServer was deployed to a three-server test farm. Before replacement, each previous EXE was backed up and verified against SHA-256 `D000FBD71A201334777D674E09CDD52BD82E4137B38766BAB8E57412283A9462`. Each GameServer was closed gracefully and replaced while stopped.

At that deployment, all three active images matched the ground-teleport build hash. Each had a fresh successful initialization log entry, its expected listener, and established connections to FarmManager and ShardManager. Configuration checksums remained unchanged. After service activation, SMC reported all server modules active, with no inactive connections. The later combined release, which retains this repair and adds the temple-name fixes, is documented in [temple-gate-names.md](temple-gate-names.md).

Startup and deployment verification passed. The user subsequently confirmed that ground teleportation works in this deployed fork hotfix. This confirms the reported gameplay retest, without claiming an exhaustive test of every gate or eligibility restriction.
