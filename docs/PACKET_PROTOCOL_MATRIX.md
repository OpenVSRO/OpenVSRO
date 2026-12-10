# Packet protocol matrix

## Ground rules

This matrix records source-evidenced paths and protocol work still required.
It intentionally does not invent opcode values. Existing vSRO packet values
must be recovered from their handlers and protocol references before changes.
The checked-in client inbound dispatcher registers a table of 219 entries in
`CNetProcessIn::RegisterPacketHandlers`; that is not a complete count of all
client/server opcodes or all three network processing phases.

## Existing native flow

| Flow | Evidence | Current behavior | Extension status |
|---|---|---|---|
| Client → Gateway | Gateway certification/message handlers | Native account certification and shard/login path | Existing; changes require compatibility tests |
| Gateway → Agent | AgentServer README, token manager and message handlers | One-use token relayed with client/account identity and short expiry | Existing; not a new account-security product |
| Client → Agent | `AgentMainProcess` and `User` | Login is checked and session traffic relayed to game-server body | Existing; filter/rate-limit additions need focused validation |
| Agent ↔ GlobalManager | GlobalManager handlers | Content-user registration, logout, login-failure/punishment coordination | Existing |
| Agent ↔ SR_GameServer | Agent relay and game-server body handlers | User packets are relayed with session/JID context | Existing |
| Client → SR_GameServer | `GObjPC_MsgHandler.*`, game-server packet handlers | Existing game requests are dispatched into player/game code | Existing; validate per opcode and state |
| SMC ↔ server processes | Native SMC plugin protocol / GlobalManager service-manager process | Process, account, punishment, notices and other existing administrative surfaces | Existing; requested capabilities are not implied |
| Client custom-feature messages | No complete custom-opcode contract found | No safe allocation or packet layouts established by this audit | Missing |

## Required matrix for each new message

Every extension must add a row here containing: stable feature ID, direction,
opcode and collision review evidence, request/response packet layout, minimum
length and exact-size rules, character/session ownership checks, permission
checks, allowed server states, replay/rate limit policy, persistence effects,
client fallback behavior, and packet-level tests. All custom opcodes remain
`TBD — unallocated` until reviewed against every relevant 1.188 message table.

## Feature protocol coverage

| Feature family | Existing message path reusable? | New message contract | Validation required |
|---|---|---|---|
| Login/session security | Yes: Gateway/Agent/GlobalManager | Do not alter legacy login semantics without compatibility evidence | Token/session ownership, version, lengths, rate limits, duplicate login |
| Player commands/admin | Existing special-command and SMC paths require command-by-command trace | No custom client packet presumed | GM role, target, game state, persistence result and audit |
| World/event rules | Existing game/event messages may provide hooks | Registration/status UI packets are unallocated | Membership, state transition, region, reconnect, reward idempotency |
| Job/fortress/arena | Existing native mechanics and messages exist | Add only after wire-level gap analysis | Native behavior preservation, authority, duplicate/replay protection |
| Alchemy/items/economy | Existing item/game paths exist | New scroll/market UI flows are unallocated | Item identity, ownership, balance transaction, cooldown, rollback |
| Client UI/ranking/progression | Existing server messages may be reusable; no custom UI contract evidenced | Unallocated | Response ownership, bounds, stale data and pagination limits |

## Packet test minimum

- Known-good and malformed frames for each changed handler, including
  truncated, oversized, trailing-data, invalid-enum and boundary-value cases.
- Wrong-session, wrong-character, insufficient-permission and invalid-state
  requests must fail without mutation.
- Duplicate/replayed and rate-limited requests must not duplicate state or
  rewards.
- vSRO 1.188 legacy login, world entry, movement, combat, item use, trade,
  storage, job, fortress, arena and logout smoke flows remain unchanged.
- Client/server version mismatch and unsupported-feature fallback are tested.

No custom message in the request should be considered implemented until both
directions and these validation requirements exist.
