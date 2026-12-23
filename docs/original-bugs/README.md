# Bugs found in the original binaries

The rewrite reproduces the original behaviour, bugs included, so it can replace the original
executables one to one. Every bug found while porting is written down here so it can be fixed
later in a separate pass. In the code each one is marked with `// BUG(<ID>)`.

One file per bug: where it is (module, address, rewrite file), what the original does, what
that causes, and a suggested fix. Severity is a rough guess: **crash** (can take the process
down), **wrong** (wrong result or lost data), **minor** (cosmetic, leak, dead code).

| ID | Area | Severity | Summary |
|---|---|---|---|
| [CL-014](CL-014.md) | sro_client CItemReuseDelayManager | minor | The delay rate divides by a zero total time |
| [SM-020](SM-020.md) | SR_ShardManager reference data | minor | The silk price check of the package items never fails |
| [CL-0982](CL-0982.md) | sro_client CGWnd | hang / uninit-read | DispatchEnabledPhases recurses forever on a bare CGWnd and returns uninitialized on the disabled path |
| [CL-0987](CL-0987.md) | sro_client CPartyRegDataMgr | minor | Destructor leaks the pooled CPartyRegData registration values (only ClearRegistrations deletes them) |
