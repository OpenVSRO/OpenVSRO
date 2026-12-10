# Implementation roadmap

This is a dependency-ordered plan, not a representation that the platform
features are already implemented. Deliver in small, reviewable increments;
each phase must pass its exit criteria before dependent work begins.

## Phase 0 — Baseline and compatibility (current)

- Maintain the source map in `SERVER_ARCHITECTURE.md`,
  `CLIENT_ARCHITECTURE.md`, and this catalog.
- Establish reproducible supported builds and a clean baseline test run for
  server, client, launcher, SMC, and shared libraries.
- Record known client-port backlog from `HANDOVER_client_port.md`.
- Obtain/test operator-owned 1.188 SQL Server schema and identify the exact
  stored procedure contract. Do not invent schema assumptions.

**Exit:** build commands, baseline failures, runtime dependencies and DB
version are recorded; legacy login/world-entry smoke tests pass.

## Phase 1 — Protocol and state safety

- Trace packet entry points for Gateway, Agent, GlobalManager, shard manager,
  game server, and all client inbound phases.
- Add focused packet bounds/state tests around existing high-impact handlers.
- Preserve existing Agent pre-login filtering and configured traffic filter;
  assess the local XTrap dependency and fail-safe behavior explicitly.
- Define custom opcode registry and message contract only after collision
  review; first extension may be read-only event/ranking data.

**Exit:** malformed and unauthorized requests cannot mutate state; legacy
1.188 protocol smoke suite remains green; no opcode guesses.

## Phase 2 — Native administration and audit

- Trace native special-command handling and SMC GM/account/punishment paths.
- Define permission roles, command argument schemas, target/state validation,
  truthful operation results and append-only action audit.
- Implement one low-risk command end-to-end, then expand by command family.
- Preserve direct SMC capability and ensure no extra process is required for
  game-server startup or runtime.

**Exit:** command result matches actual server/DB result; denied actions are
side-effect-free; audit attribution is testable.

## Phase 3 — Configuration and world rules

- Specify configuration format, validation, reload atomicity and logging.
- Build rule evaluation only after rule precedence/conflict semantics are
  agreed; connect rule checks to authoritative server hooks.
- Add schedule activation/deactivation with deterministic timezone handling.

**Exit:** table-driven tests cover priority, conflicts, reload rollback,
schedule boundaries, and each hooked action.

## Phase 4 — Reuse original game systems

- Verify original job/trijob, fortress/siege, arena, quest, alchemy, item,
  teleport, guild/union and market execution paths.
- Add requested enhancements in isolated increments with persistence and
  exploit regression tests.
- Do not replace native systems with parallel hardcoded implementations.

**Exit:** existing game behavior is regression-tested and each extension has
server-side state validation, persistence consistency and recovery behavior.

## Phase 5 — Shared event engine

- Specify lifecycle/state machine, registration, teams, region ownership,
  scheduling, notices, scoring, rewards, disconnect/rejoin and recovery.
- Implement common engine and one event type before onboarding more types.
- Use event-scoped reward idempotency keys and explicit PC/IP policy.

**Exit:** restart/recovery, cancellation, duplicate claims, reconnect and
concurrent-event interactions are covered before adding the requested event
catalog.

## Phase 6 — Client UI and extension protocol

- Port client prerequisites following `PORTING_RULES.md`; keep UI work within
  the native client.
- Add the smallest UI backed by a tested read-only packet contract first.
- Keep security and authoritative decisions server-side.

**Exit:** native 1.188 client still builds and starts; new UI gracefully handles
unsupported server responses and malformed server data.

## Phase 7 — Operations and hardening

- Expand native SMC health/status visibility and configuration diagnostics.
- Add load, soak, SQL failure, network loss and recovery tests.
- Define log retention, operator runbooks, backup/restore and rollback.

**Exit:** server can operate with only its native processes and configured
database; third-party filters, panels and required helper daemons are absent.

## Cross-cutting gates

Every feature must pass code review, static/build checks, focused unit or
integration tests, packet compatibility tests where applicable, database
failure/retry tests where applicable, security review of authoritative paths,
and status evidence updates. Features remain `PARTIAL` or `BLOCKED` when an
external SQL contract, client reverse-engineering prerequisite, or deployment
environment is unavailable.
