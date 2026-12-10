# Feature dependency matrix

The feature catalog is the source of truth for per-feature descriptions,
runtime/database/protocol requirements, and status. This matrix restates every
non-empty feature prerequisite as a directed edge (`feature → prerequisite`).
Features listed under **No direct feature prerequisite** are not dependent on
another catalog feature; they still require the cross-cutting infrastructure
and external prerequisites below. IDs are stable; add new IDs rather than
reusing retired ones.

## Cross-cutting prerequisites

| Prerequisite | Applies to | Required before |
|---|---|---|
| Native supported build/runtime baseline | All C++ features | Runtime deployment or integration claims |
| vSRO 1.188 protocol trace and collision check | Any changed/new packet path | Assigning or shipping an opcode |
| Operator-owned, versioned SQL Server schema | Any schema-changing feature | Production persistence changes |
| Disposable DB with migration/rollback tests | Economy, rewards, account, history and rankings | Enabling writes in a live shard |
| Native config validation/reload contract | Runtime-configurable features | Exposing settings to operators |
| Server-side permission/state/ownership validation | Commands, events, items, rewards and account operations | Client UI or SMC control surface |
| Audit format, retention and access policy | Security and administration | Graduated enforcement or staff actions |

## Direct feature dependencies

| Feature | Depends on |
|---|---|
| BASE-002 | BASE-001 |
| BASE-003 | BASE-002 |
| BASE-004 | BASE-001 |
| SEC-001 | BASE-003 |
| SEC-002 | SEC-001 |
| SEC-003 | SEC-001 |
| SEC-004 | SEC-001 |
| SEC-005 | BASE-003 |
| SEC-006 | SEC-001 |
| SEC-007 | SEC-001 |
| SEC-008 | BASE-003 |
| SEC-009 | BASE-001 |
| SEC-010 | BASE-001 |
| SEC-011 | BASE-003 |
| SEC-012 | BASE-003 |
| SEC-013 | SEC-009 |
| SEC-014 | BASE-001 |
| SEC-015 | ADM-001 |
| SEC-016 | BASE-003 |
| SEC-017 | SEC-009 |
| SEC-018 | SEC-017 |
| SEC-019 | SEC-008 |
| SEC-020 | SEC-006 |
| ADM-002 | ADM-001 |
| ADM-003 | ADM-001 |
| ADM-004 | ADM-001 |
| ADM-005 | ADM-001 |
| ADM-006 | ADM-005 |
| ADM-007 | ADM-001 |
| ADM-008 | ADM-003 |
| ADM-009 | ADM-001 |
| CMD-001 | ADM-001 |
| CMD-002 | CMD-001 |
| CMD-003 | CMD-001 |
| CMD-004 | ADM-003 |
| CMD-005 | CMD-001 |
| CMD-006 | CMD-001 |
| CMD-007 | CMD-001 |
| CMD-008 | CMD-001 |
| CMD-009 | CMD-001 |
| CMD-010 | CMD-001 |
| CMD-011 | CMD-001 |
| CMD-012 | CMD-001 |
| CMD-013 | CMD-001 |
| CMD-014 | CMD-001 |
| CMD-015 | ADM-003 |
| CMD-016 | CMD-001 |
| CMD-017 | CMD-001 |
| CMD-018 | CMD-017 |
| CMD-019 | CMD-017 |
| CMD-020 | WRL-001 |
| WRL-002 | WRL-001 |
| WRL-003 | WRL-001 |
| WRL-004 | WRL-001 |
| WRL-005 | WRL-001 |
| WRL-006 | WRL-001 |
| WRL-007 | WRL-001 |
| WRL-008 | WRL-001 |
| WRL-009 | WRL-001 |
| WRL-010 | WRL-001 |
| WRL-011 | WRL-001 |
| WRL-012 | WRL-001 |
| WRL-013 | WRL-001 |
| WRL-014 | WRL-001 |
| WRL-015 | WRL-001 |
| JOB-002 | JOB-001 |
| JOB-003 | JOB-002 |
| JOB-004 | JOB-001 |
| JOB-005 | JOB-001 |
| JOB-006 | JOB-004 |
| JOB-007 | JOB-004 |
| JOB-008 | JOB-001 |
| JOB-009 | JOB-008 |
| JOB-010 | JOB-008 |
| JOB-011 | JOB-005 |
| JOB-012 | JOB-011 |
| JOB-013 | JOB-002 |
| JOB-014 | JOB-004 |
| JOB-015 | JOB-005 |
| FW-002 | FW-001 |
| FW-003 | FW-001 |
| FW-004 | FW-001 |
| FW-005 | FW-001 |
| FW-006 | FW-005 |
| FW-007 | FW-001 |
| FW-008 | FW-005 |
| FW-009 | FW-001 |
| FW-010 | FW-001 |
| EVT-002 | EVT-001 |
| EVT-003 | EVT-002 |
| EVT-004 | EVT-003 |
| EVT-005 | EVT-003 |
| EVT-006 | EVT-003 |
| EVT-007 | EVT-004 |
| EVT-008 | EVT-003, EVT-005 |
| EVT-009 | EVT-001 |
| EVT-010 | EVT-003, EVT-005 |
| EVT-011 | EVT-003, EVT-005 |
| EVT-012 | EVT-003, EVT-005 |
| EVT-013 | EVT-003, EVT-005 |
| EVT-014 | EVT-003, EVT-005 |
| EVT-015 | EVT-003, EVT-005 |
| EVT-016 | JOB-001, EVT-003 |
| EVT-017 | EVT-003, EVT-005 |
| EVT-018 | EVT-003 |
| EVT-019 | EVT-003 |
| EVT-020 | EVT-003, EVT-005 |
| EVT-021 | EVT-003 |
| EVT-022 | EVT-003, ALC-001 |
| EVT-023 | EVT-003, EVT-005 |
| EVT-024 | EVT-003, EVT-005 |
| EVT-025 | EVT-003 |
| ALC-002 | ALC-001 |
| ALC-003 | ALC-001 |
| ALC-004 | ALC-001 |
| ALC-005 | ALC-001 |
| ALC-006 | ALC-001 |
| ALC-007 | ALC-001 |
| ALC-008 | ALC-001 |
| ALC-009 | ALC-001 |
| ALC-010 | EVT-022 |
| ALC-011 | ALC-001 |
| ALC-012 | ALC-001 |
| ALC-013 | ALC-012 |
| ALC-014 | ALC-001 |
| ALC-015 | ALC-001 |
| SKL-002 | SKL-001 |
| SKL-003 | SKL-001 |
| SKL-004 | SKL-003 |
| SKL-005 | SKL-001 |
| SKL-006 | SKL-001 |
| SKL-007 | SKL-001 |
| SKL-008 | SKL-007 |
| SKL-009 | SKL-001 |
| SKL-010 | SKL-001 |
| ITM-001 | SEC-019 |
| ITM-002 | ITM-001 |
| ITM-003 | ITM-002 |
| ITM-004 | WRL-001, ITM-001 |
| ITM-005 | ITM-004 |
| ITM-006 | ADM-003 |
| TEL-001 | WRL-007 |
| TEL-002 | TEL-001 |
| TEL-003 | TEL-001 |
| TEL-004 | TEL-001 |
| TEL-005 | TEL-001, ADM-003 |
| QST-002 | QST-001 |
| QST-003 | QST-002 |
| QST-004 | QST-001 |
| QST-005 | QST-002 |
| GUA-002 | GUA-001 |
| GUA-003 | GUA-001 |
| GUA-004 | GUA-001 |
| GUA-005 | GUA-004 |
| GUA-006 | GUA-001 |
| GUA-007 | GUA-005, ADM-003 |
| GUA-008 | GUA-001 |
| GUA-009 | GUA-008 |
| GUA-010 | GUA-008 |
| GUA-012 | GUA-011 |
| GUA-013 | GUA-011 |
| GUA-014 | GUA-011 |
| GUA-015 | GUA-001, ADM-003 |
| PRO-001 | QST-001 |
| PRO-002 | PRO-001 |
| PRO-003 | PRO-002 |
| PRO-004 | PRO-001 |
| PRO-005 | PRO-001 |
| PRO-006 | PRO-005 |
| PRO-007 | PRO-005 |
| PRO-008 | PRO-001 |
| PRO-009 | PRO-001 |
| PRO-010 | PRO-001 |
| ECO-003 | ECO-002 |
| ECO-004 | ECO-002 |
| ECO-007 | ECO-003 |
| ECO-008 | ITM-006 |
| ECO-009 | ADM-003 |
| ECO-010 | ECO-009 |
| ACC-002 | ADM-003 |
| ACC-003 | ACC-001 |
| ACC-004 | ACC-001 |
| ACC-005 | ADM-003 |
| ACC-006 | ACC-005 |
| ACC-007 | ADM-003 |
| ACC-008 | ACC-003 |
| CLN-002 | EVT-002, EVT-004 |
| CLN-003 | PRO-007, SKL-010 |
| CLN-004 | SKL-010 |
| CLN-005 | PRO-008 |
| CLN-006 | GUA-003 |
| CLN-007 | ADM-009 |
| CLN-009 | ITM-001 |
| CLN-011 | SKL-001 |
| CLN-012 | ITM-001 |
| CLN-013 | PRO-008 |
| CLN-014 | BASE-001 |
| CLN-016 | PRO-008 |
| CLN-017 | BASE-004 |
| CLN-018 | ADM-001 |
| SMC-002 | SMC-001 |
| SMC-003 | SMC-001 |
| SMC-004 | SMC-002 |

## No direct feature prerequisite

These features establish the first native subsystem or are independently
deliverable. They still require the cross-cutting gates above:

- BASE-001
- ADM-001, ADM-010
- WRL-001
- JOB-001
- FW-001
- EVT-001
- ALC-001
- SKL-001
- QST-001
- GUA-001, GUA-011
- ECO-001, ECO-002, ECO-005, ECO-006
- ACC-001
- CLN-001, CLN-008, CLN-010, CLN-015
- SMC-001

## Critical paths

1. **Secure protocol foundation:** BASE-001 → BASE-002 → BASE-003 → SEC-001 →
   opcode/length/session checks; do not make new client controls authoritative.
2. **Native command safety:** ADM-001 → CMD-001 and ADM-003 → mutation,
   permissions, truthful result, audit.
3. **Rules:** WRL-001 → selector/action-specific checks → runtime reload and
   schedule semantics.
4. **Events:** EVT-001 → registry/scheduler → state/recovery → participant and
   team managers → event-specific modes and reward delivery.
5. **Persistence/economy:** confirm SQL contract and atomic mutation semantics
   before adding rewards, markets, passes, currencies or account controls.
6. **Client:** server behavior and protocol contract → client UI; the client
   handover prerequisites in `HANDOVER_client_port.md` are additional build
   blockers and are not represented as feature IDs here.

No phase should bypass a prerequisite by duplicating an existing manager or
trusting client-supplied state.
