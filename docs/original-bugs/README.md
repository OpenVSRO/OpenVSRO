# Bugs found in the original binaries

The rewrite reproduces the original behaviour, bugs included, so it can replace the original
executables one to one. Every bug found while porting is written down here so it can be fixed
later in a separate pass. In the code each one is marked with `// BUG(<ID>)`.

One file per bug: where it is (module, address, rewrite file), what the original does, what
that causes, and a suggested fix. Severity is a rough guess: **crash** (can take the process
down), **wrong** (wrong result or lost data), **minor** (cosmetic, leak, dead code).

| ID | Area | Severity | Summary |
|---|---|---|---|
| [SM-020](SM-020.md) | SR_ShardManager reference data | minor | The silk price check of the package items never fails |
| [GS-3854](GS-3854.md) | SR_GameServer quest | minor | CQEV_PANDORA_BOX_100LV lists level 28 twice; the second monster is never used |
