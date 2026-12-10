# Testing matrix

## Evidence and limits

This repository contains source/build infrastructure and original-bug records,
but this audit did not establish an integrated runtime test harness covering
server processes, SQL Server, the original 1.188 client, and all network
flows. Do not mark a feature `TESTED` based on compilation or static class
presence.

## Required test layers

| Layer | Applies to | Minimum evidence |
|---|---|---|
| Build | All native projects | Reproducible target build with supported compiler; capture target/defines |
| Unit | Parsers, rule evaluation, scoring, cooldowns, risk thresholds | Boundary, invalid-input, deterministic state-transition tests |
| Packet | Gateway, Agent, shard/game handlers and new messages | Length, ownership, permission, state, replay, flood and compatibility tests |
| Database | Async queries and rewards | Disposable SQL Server integration; failure, retry, concurrency, rollback and idempotency |
| Client integration | Native client/launcher | Build, launch, login, world entry and unsupported-feature fallback |
| Game regression | Existing job, siege, arena, quest, item, trade and storage paths | Baseline scenario compared before/after each change |
| Security | Authentication, permissions, punishments, economy | Unauthorized, duplicate, malformed and false-positive scenarios; evidence review |
| Operations | SMC, config, process lifecycle | Start/stop/restart, reload rollback, DB outage, disconnect recovery, health reporting |
| Load/soak | Connection controls, event concurrency, market | Bounded load, steady-state resource use, timer/reconnect and recovery test |

## Feature-family test criteria

| Family | Negative tests | Persistence/recovery | Compatibility |
|---|---|---|---|
| Login / session controls | Invalid token, address/account mismatch, flood, duplicate session | Logout and stale-token cleanup | Existing login and shard selection |
| Security / anti-bot | False-positive fixtures, spoofed client data, burst and distributed patterns | Evidence retained without automatic permanent ban; restart-safe policy | No client-only enforcement |
| GM / SMC | Insufficient role, invalid target, wrong process state | Result/audit on success and failure; SMC loss does not stop game | Existing native SMC plugin messaging |
| GM event-job packet | Truncated fields/strings, invalid action/mode, excessive action-specific counts | Rejected payload has no event registration side effect | Native vSRO event-job serializer/parser format; supported client build still required |
| World rules | Conflicting rules, boundary coordinates, expired schedules | Atomic reload and deterministic schedule recovery | Legacy action behavior outside restricted regions |
| Job / fortress / events | Duplicate kill/reward, disconnect, concurrent participation | Idempotent claim and event restart/recovery | Original event flow and data structures |
| Item / alchemy / economy | Wrong item owner, stale slot, concurrent spend, replay | Item and balance change atomicity; failed operation has no partial mutation | Existing item identity and client behavior |
| Client UI/protocol | Oversized response, stale IDs, server feature unavailable | No client authority or hidden server state assumptions | vSRO 1.188 legacy opcodes untouched |
| Account security | Brute force, recovery abuse, credential mismatch | No plaintext credential storage; auditable lockout | Legacy account login remains available |

## Status gate

Use the following evidence:

- `EXISTING`: source path is present and connected to a native execution path;
  not necessarily validated in this checkout.
- `VERIFIED`: code-path behavior has been traced and reviewed, but full tests
  may still be pending.
- `PARTIAL`: a related baseline path exists, but requested behavior is not
  complete.
- `IMPLEMENTED`: full requested behavior is connected end-to-end.
- `TESTED`: focused automated/integration tests pass and evidence is recorded.
- `MISSING`: no implementation path is established.
- `IMPLEMENTING`: work is actively in progress.
- `BLOCKED`: a specific prerequisite prevents safe implementation.

Only `TESTED` implies test evidence. A successful build alone is insufficient.
