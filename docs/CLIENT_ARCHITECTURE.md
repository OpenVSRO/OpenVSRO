# Client architecture baseline

## Scope

The client source is a native C++ port/reconstruction targeting the existing
vSRO 1.188 client behavior. The root client implementation lives in
`SilkroadOnline/Client/client/`; launcher code is a separate project in
`SilkroadOnline/Client/Launcher/`, and map/landscape code is under
`SilkroadOnline/Client/Landscape/`. Project source lists are defined by
`targets.py` and the Visual Studio projects in `ide/`.

The source is not a finished all-feature client port. The client handover says
there were 68,421 analyzed functions, with 2,443 classified as ported and
13,519 pending at its 2026-12-03 snapshot; those counts describe the external
analysis/port state recorded there, not a current runtime compatibility test.
See [`docs/HANDOVER_client_port.md`](HANDOVER_client_port.md) and the strict
porting constraints in [`docs/PORTING_RULES.md`](PORTING_RULES.md).

## Main components

| Area | Source location | Current responsibility evidenced |
|---|---|---|
| Client application and game loop | `SilkroadOnline/Client/client/` | Native game process, UI, world/object systems and client network code |
| Inbound packet dispatcher | `client/CNetProcessIn.*` | Maps inbound opcodes to handlers; registered table currently contains 219 entries |
| Other network phases | `client/CNetProcessSecond.*`, `client/CNetProcessThird.*` | Additional packet-processing phases and opcode maps |
| Launcher | `SilkroadOnline/Client/Launcher/` | Separate launcher executable and client startup/configuration |
| Landscape/map | `SilkroadOnline/Client/Landscape/` | Client map and landscape components |
| Shared libraries | `JMX_Library/` | Shared network, resource, graphics, and common runtime code |

## Network and authority

The client has native inbound opcode dispatch and existing vSRO message
handlers. The repository does not establish a custom feature opcode namespace
for the requested additions. Do not assign new opcodes by guesswork. Before
adding an extension, document the opcode, direction, packet layout, state
validity, authorization, compatibility behavior, and server-side validation.

Client UI controls are presentation only. The server must independently check
ownership, permission, character state, event membership, item identity,
balances, cooldowns, region rules, and persistence results.

## Extension constraints

- Keep launcher and game-client projects separated; do not create cross-project
  includes or source dependencies.
- Follow `docs/PORTING_RULES.md`: exact structure sizes/offsets, original
  library types, build target boundaries, and source evidence are required.
- UI and client-side systems must follow the existing client framework and
  behavior rather than assume a web surface or injected third-party module.
- Do not describe a requested interface as available until the code is
  connected to a live UI, network request/response, and server behavior.

## Current gaps

The requested custom event schedule/registration UI, ranking/points panels,
custom titles/colors, DPS meter, filters, extended tooltips, and other listed
custom UI features are not established by the inspected source. Existing
client systems and ported classes must be evaluated individually; code
presence alone is not proof of complete original-client compatibility.
