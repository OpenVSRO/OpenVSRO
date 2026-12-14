# Server Files VSRO188

Dedicated VSRO_188 .NET 10 WPF manager adapted from the user-owned Qadron manager.
The original black/gold main layout, sidebar, full server rows, compact instance
rows and Dark/Light palettes are retained. There is one SMC row and no Q-Filter.
The application and taskbar icon use the VSRO188 identity.

Source location: `tools/ServerManager/` inside the VSRO_188 repository.

## Build and run

Use the repository root entry points:

```powershell
.\build.ps1 -Target server_manager
.\build.ps1 -Target complete
```

Output: `build/x64/ServerFiles/ServerManager.VSRO188.exe`. This is a self-contained
AMD64 executable; a separate .NET installation is unnecessary. Source builds need
the .NET 10 SDK. Intermediates and reports remain under `build/x64/_Build/`.
`complete` and `server_suite` include the manager target.

Install the executable beside the actual ServerFiles executables, or use
`--root <ServerFiles directory>`. Its source is independent of the original Qadron
checkout. The source tree must remain available for `project/cluster.ps1`.

## Server control

The manager reads `cluster/cluster.json`, including EnabledCount and each GS/Agent
path and MyPort. It monitors exact executable paths and PIDs rather than names.
The dashboard contains certification, Global, Machine, Download, Gateway, Farm,
Shard, eight Agent slots, eight GameServer slots and sibling SMC/smc_independent.exe.

Auto Start follows Qadron order: Certification, Global, Machine, Download, Gateway,
Farm, Shard, Agent 1..N, GameServer 1..N, then SMC. Local initialization is checked
at each step; Agent-to-GameServer routes are verified after both groups start.
Close All immediately cancels the entire startup sequence, waits for the in-flight
launch to finish, then closes SMC and the cluster in reverse dependency order.
A second discovery sweep catches late launches. Start remains disabled throughout
shutdown, and repeated Close All clicks share one shutdown operation. No SMC or
next server may be launched by a canceled startup continuation. Per-row Start becomes Restart while
running. Stop first requests a normal close, then terminates only the matching
process if necessary. No confirmation dialogs interrupt these actions.

New server windows are hidden automatically, including the SMC login window.
Show/Hide and Show All/Hide All act on the managed processes. Manual Show remains
in effect until that process restarts. Closing the manager restores the windows
it hid and leaves server processes running. Unrelated error dialogs stay visible.

Agent / Game Count applies 1..8 pairs directly. Running cluster services stop
first. Applying updates certification, MachineManager, map assignments and the
manifest; services remain stopped until Auto Start. Inactive definitions remain
visible and disabled. Changing count preserves all certification bodies/cords and
restores saved full-count region ownership when returning to eight. The existing
certification compatibility column is retained unchanged.

Native Loading/Ready/Offline/Error states are read from per-process health files;
tooltips expose initialization and database failures. Modules without health
reports show Running at process level. CPU, process RAM, system RAM and uptime
are actual measurements. Logs: `Report/VSRO_188_ServerManager/yyyy-MM-dd.txt`.

## Database tools

Active pages: Servers, Backup Database, Install Database, Clean Full Database.
Register Account, DB2Media, Setup Config and Settings remain visible placeholders.
Open Files and Refresh remain operational.

SQL defaults: `.\SQLSERVER`, Windows authentication, SRO_VT_ACCOUNT,
SRO_VT_SHARD, Log_DB, SRO_VT_SYSTEM and SRO_VT_CERTIFICATION. SQL authentication
is optional; passwords remain in memory and are excluded from saved JSON.

Backup creates COPY_ONLY/CHECKSUM backups and verifies each with RESTORE
VERIFYONLY. Empty backup directory uses SQL Server's default backup directory.
Backup paths are interpreted by the SQL Server service.

Install restores a .bak into a new database with relocated physical files. An
existing target requires the Replace checkbox and a verified safety backup before
replacement. System databases cannot be targets. Server executables must be closed.

Clean embeds the supplied script in `Sql/CleanDatabase.sql`. Preview shows exact
objects, skipped optional objects, and foreign-key dependent player tables before
the Clean button can execute. This script explicitly clears some account routing
and reference tables as well as character/item/guild/silk/log data; the page states
that scope. System and certification databases are excluded. Verified backups are
mandatory before execution. TRUNCATE is implemented through DELETE plus identity
reset where necessary to support foreign keys. Enabled constraints and their trust
state are restored, and errors/cancellation roll back the cross-database transaction.
The operation has no confirmation popup. Clicking Clean after preview executes it.
Database maintenance is unavailable while managed server processes are running.

Settings: `Config/VSRO_188/settings.json`. The preceding manager's settings file is
read only as a migration fallback; original Qadron settings are never overwritten.
Errors are reported in the operation log rather than modal confirmation windows.

## Verification

```text
ServerManager.VSRO188.exe --root C:\Joymax_Bins_VT\ServerFiles --startup-smoke-test <report.json>
ServerManager.VSRO188.exe --window-policy-test <report.json>
ServerManager.VSRO188.exe --lifecycle-self-test <report.json>
ServerManager.VSRO188.exe --database-self-test <report.json>
```

Startup smoke exercises the real window, count dialog, discovery and monitoring
without starting/stopping/hiding servers. Window policy uses its own fixture.
Database self-test reads the production schema but performs all writes on uniquely
named VSRO188_ManagerTest_* temporary databases. It verifies backup, new restore,
replacement restore, foreign-key cleanup, sentinel preservation, ranking seeds,
identity reset, and rollback after an injected SQL error. It drops only that run's
owned temporary databases; verified temporary backup files are retained as evidence.
It never executes cleanup against production databases.

Lifecycle self-test exercises cancellation during an in-flight launch, the gap
before SMC, repeated Close All, shutdown exclusion and explicit restart after
shutdown without starting real services. `project/tests/cluster_startup_order.ps1`
executes the real script startup function with test doubles to verify the ordered
core/Agent/Game sequence, disabled slots and deferred route verification.
