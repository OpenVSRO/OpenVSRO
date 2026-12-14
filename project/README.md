# Development workflow

Local source: `C:\Joymax_Bins_VT\SRC_VSRO_188`. All project documentation and script messages
are in English. Develop on `development`; preserve upstream history through reviewed merges.

## Build and prepare

One entry point owns the build: root `build.cmd` calls root `build.ps1`.
There are no separate competing build configurations in project/ or the IDE.

```powershell
./build.ps1
./build.ps1 -Target @('servers','gameserver','smc_all','framework_resources')
./build.ps1 -Target client
./build.ps1 -Target gameserver,client -KeepGoing
./build.ps1 -Target launcher
./build.ps1 -Configuration Release -Rebuild
./build.ps1 -Architecture x86 -Target server_suite
./build.ps1 -Target native_tests
./build.ps1 -Target smc_tests
./build.ps1 -Target gfx_tests
./build.ps1 -Target client_allocator_tests
./build.ps1 -Target client_record_tests
./build.ps1 -Target engine_pool_tests,client_engine_pool_tests
./build.ps1 -Target spot_tests
./build.ps1 -Target certification_tests
```

The default `complete` target includes the full source build: eight original server modules,
SMC with all 16 plugins, smc_independent.exe, SMCReplacer.exe, its GUI DLL, the framework
resource DLL, GFXFileManager.dll,
sro_client.exe, Silkroad.exe and the Rust CertificationServer.exe.
`server_suite` includes servers, GameServer, SMC/plugins, GFXFileManager and framework resources.
`client_suite` includes sro_client.exe, Silkroad.exe and GFXFileManager.dll.
The program is named sro_client.exe in the source; there is no sto_client.exe target.
The dedicated Rigid-derived vSRO188 manager is built with `./build.ps1 -Target server_manager`
and included in `complete`; see [tools/ServerManager/README.md](../tools/ServerManager/README.md).

`build.cmd -Target smc_all` builds both SMC executables, the replacer, and the plugins.
`smc_independent.exe` starts the existing console directly and reads ServiceManager.cfg and
SMPlugins from its own directory. The console still uses the normal SMC login and permissions.
`smc_independent.exe --check-config` checks the local DivisionManager settings without logging in.
Opening `SMCReplacer.exe` shows the update installer. Enter the version and select Apply update.
The `--apply <version>` command provides the same non-interactive installation of flat files from
the adjacent temppath directory and records a four-byte version in SMC_Version.dat.
Close SMC before applying. The legacy
invocation accepts an inherited updater handle followed by the version, waits for that process,
and restarts the adjacent SMCUpdater.exe. The updater is supplied separately.
Staged EXEs and DLLs must match the replacer's architecture. If a move fails partway through,
the remaining files stay in temppath and the version is not advanced.

Build outputs live only under `build/x64` and `build/x86`.
Each contains ServerFiles, SMC, Certificate and Client product folders.
SMC plugins retain their loader-required SMC/SMPlugins subdirectory. All objects, libraries,
symbols, imports, logs, reports, requests, Rust caches and tests live under _Build/.
Legacy flat output is preserved under _Build/legacy during migration; only matching-architecture
EXE/DLL files are transferred to product folders, without replacing existing product files.
Fast and Release share an architecture directory; command/define changes trigger Ninja rebuilds.
`-Rebuild` cleans the selected target's dependency graph, without deleting other module outputs.
`-KeepGoing` collects independent compiler failures with Ninja `-k 0`; it still returns failure
when any requested product fails. `-Jobs` controls concurrency. Selected binaries are verified by their real PE COFF machine field.
A missing or mismatched required output fails the build.

The installed MSVC v143 toolset is used for the AMD64 C++ migration. The source still uses legacy
hash containers, so selecting a newer toolset alone does not make it compatible. Launcher also
uses pinned official ATL/MFC v143 headers and AMD64 libraries under toolchain/atlmfc/14.44.35207.
The legacy x86 comparison uses the pinned VC2005 compiler.

`Setup-Project.ps1` configures repository-local Git settings, downloads Ninja, prepares pinned
Microsoft D3DX9 and ATL/MFC AMD64 dependencies, and installs portable MSVC-target Rust under toolchain/.
It does not modify the global PATH. `-IncludeX86Baseline` also fetches the legacy compiler.
`-SkipToolchain` changes only repository Git settings. The x64 build bootstraps missing
Ninja/D3DX/ATL/MFC/Rust dependencies when needed. ATL/MFC payload URLs and SHA256 values are pinned in project/mfc-packages.json;
setup verifies the original Microsoft packages before extracting them locally.
Visual Studio C++ and a Windows SDK must be installed.

SR_GameServer.exe and sro_client.exe now compile and link as AMD64, alongside the native
server/SMC components. Build reports verify actual PE architecture. Live database/gameplay
integration and binary-only external dependencies remain separate checks; see X64-STATUS.md.
Layout assertions remain enabled for both architectures.

## Private runtime configuration and DLLs

```bat
Prepare-Runtime.cmd
Prepare-Runtime.cmd --architecture x86
Prepare-Runtime.cmd --server-address 127.0.0.1
```

The command preserves existing private configuration, otherwise copies the user's Server.cfg and
SMC .cfg files into ignored runtime/<architecture>. If originals are unavailable, it uses the
placeholder examples in config/. Missing publisher keys are extracted from the user's own
original executables into the private file; keys are not logged or committed.
The Server.cfg writer supports both brace styles and quoted URLs/braces.
The Rust certification XML is copied from an existing local configuration or the supplied
example. Database connection strings and service topology are not guessed.

Configuration is staged by component: ServerFiles/Server.cfg, SMC/*.cfg and
Certificate/Config/Certification.xml. Shared GFXFileManager.dll is verified before being copied
to its SMC/Client consumers. A failed native build does not prevent the independent Rust
certification component from building, but the complete build still returns failure and lists
missing outputs. Normal tool stderr is logged without synthetic PowerShell exceptions.
Original runtime DLLs are inventoried, never copied wholesale into an AMD64 package.
The report is build/<architecture>/_Build/reports/runtime-dependencies.json. It distinguishes available
source builds from legacy binary-only inputs. XTrap4Server.dll is a concrete in-process x86
external dependency with no implementation source in this repository. Server.cfg cannot change
an executable's architecture. No original server configuration or sibling game files are overwritten.

## Runtime reports and internal billing

Every server writes `ServerFiles/Report/<module>.exe-<pid>.txt`, starting before resource DLL
loading. Entries include time, thread, startup errors, normal framework messages and dispatch
exceptions. Each file rotates at 16 MiB into one `.previous` file. `ReportPackets 1` in Common
enables incoming packet opcode/session/size metadata; packet bodies are not recorded. The
default is off. Crashes and caught dispatch exceptions write a paired text report and Windows
minidump in the same Report folder. Failed local-data initialization writes a process snapshot
and exits with failure. Reports identify intentional self-tests separately from real exceptions.
The system dbghelp is loaded by its full path, so an adjacent legacy x86 DLL cannot break AMD64
capture. The exception-information structure retains Windows' required four-byte packing.

Servers resolve relative data paths from their executable directory. Builds seed missing Data,
Script, Crest, download_files, icon, maps, schedule and filter assets from the original ServerFiles.
Existing staged assets are preserved; executable/DLL files are excluded from that data copy.
`--server-address` updates Certification addresses and PublicIP in the private configuration,
preserving certifier ports. It must match ServerMachine in the certification database. The original
config is not changed. Normal builds never start servers or perform SQL migrations.

GameServer now calls `[BillingAccountDatabase].dbo._GetSilkDataForGameServer` using the certified
shard SQL connection. `BillingAccountDatabase` defaults to `SRO_VT_ACCOUNT` and accepts only a
database identifier. Own, gift and point silk remain signed 32-bit SQL values. Query failures
fail character loading; they do not invent a zero balance. Runtime preparation backs up and
removes BILLING_SERVER_URL from the private Server.cfg. There is no HTTP request or HTTP
health watchdog on this path. SQL permissions must allow the cross-database procedure call.
Purchase/debit procedures retain their existing transaction behavior.

GatewayServer renders captcha images in source using GDI and the existing client-compatible
zlib/monochrome packet format. ImageTrans.dll is no longer required by GatewayServer.
`native_tests` checks the actual renderer, header, decompression, differing challenges and bounds,
alongside local job pointer messages and report rotation.

Operational evidence and remaining blockers are recorded in X64-STATUS.md. An initialized
AgentServer with XTrap deactivated is not evidence that anti-cheat protection is available.

## Deploy and capture the active runtime

The user's active directory is `C:\Joymax_Bins_VT\ServerFiles`. Builds alone do not update it.
The explicit deployment command validates all eight EXEs and both shared DLLs, preserves the
original files/configuration under `ServerFiles/_Backup/BeforeDiagnostics-*`, installs the
selected package and verifies SHA256 hashes. Replacement failures roll back completed changes.
Matching installed PDBs are preserved in the backup's InstalledSymbols directory for dump analysis.
The certificate's cert_work directory, runtime assets and existing Report files are preserved.

```bat
Deploy-ServerFiles.cmd
Deploy-ServerFiles.cmd --apply
```

The first command previews the files; the second applies them. Servers in that directory must
be closed before deployment. The default architecture is AMD64; use --architecture x86 only
for the comparison package. Build commands remain the only build entry points.

The deployed directory includes `Capture-Report.cmd`. Run it while a server is frozen to capture
thread stacks from an external process; the application does not need to respond. It creates
`Report/<module>-hang-<pid>-<time>.txt` and `.dmp` pairs for running servers in that directory.
`Capture-Report.cmd -Name SR_GameServer` captures one module. It does not send files anywhere.
From the source directory, the root Capture-Report.cmd uses the same active ServerFiles default.

Each server also accepts `--diagnostics-self-test`. It creates an intentional exception report
and dump, verifies capture and exits before loading configuration, SQL or network services.
The self-test exception code is `0xE0421880`; it is not a startup failure.

## Cleanup

```bat
Clean.cmd
Clean.cmd -IncludeIDE
```

Cleanup checks resolved absolute paths and tracked files before deleting the generated build
root, stale legacy Cargo outputs, generated compile_commands.json and Python caches.
It handles read-only Git objects created by disposable integration tests.
Only empty build/x64 and build/x86 remain. Source, toolchains, private runtime configuration,
and the sibling Client/DB/ServerFiles/SMC directories are preserved. IncludeIDE also removes .vs.

## Publish a named fix

```bat
Publish-Fix.cmd
Publish-Fix.cmd -Message "Fix gateway disconnect" -Paths "JMX_CommonServers/GatewayServer"
Publish-Fix.cmd -PushOnly
```

Interactive publishing requests a commit name and explicit paths separated by `|`.
PowerShell also accepts arrays: `./Publish-Fix.ps1 -Message "Fix" -Paths @('project','README.md')`.
The index must initially be empty. Common runtime/private data paths are rejected, but this is
not a complete secret scanner; inspect the source diff. A normal push rejects divergent history.
A failed push leaves the commit intact; after authentication use PushOnly.
Authenticate with `git credential-manager github login --username TheRock2007 --browser` and
complete authorization in Edge. Do not put a token into source or scripts.

## Review upstream

```bat
Sync-Upstream.cmd
Sync-Upstream.cmd -Action Integrate
Sync-Upstream.cmd -Action Abort
```

Check fetches the original repository and writes private/reviews/upstream-review.txt.
It reports incoming committed patches and files changed on both branches; uncommitted edits
are not included. `git cherry` identifies identical patches, but partial/adapted fixes may need
manual comparison. PR-REVIEW.md records those cases.
Integrate requires a clean working tree, creates a backup branch and merges without a commit
or push. Resolve conflicts, inspect git diff --cached, build/test, then commit the integration
and publish with PushOnly. Abort cancels a pending merge. No automatic merge or scheduled task
is installed. Do not rebase published history or force-push.

## Validation

```powershell
python project/tests/test_workflow.py
python project/tests/test_server_cfg.py
python project/tests/test_layout.py
python project/tests/test_launcher_resources.py --architecture x64
./build.ps1 -Target native_tests
./build.ps1 -Target smc_tests
./build.ps1 -Target gfx_tests
./build.ps1 -Target client_allocator_tests
./build.ps1 -Target client_record_tests
./build.ps1 -Target engine_pool_tests,client_engine_pool_tests
./build.ps1 -Architecture x86 -Target native_tests
./build.ps1 -Target certification_tests
python project/audit_architecture.py --runtime C:\Joymax_Bins_VT\ServerFiles
```

Architecture inventory matches are review candidates, not confirmed defects. Fixed-width
network/file/database fields must not be blindly widened with in-memory pointers.
Keep formatting, behavior fixes and ABI changes in separate commits. Preserve upstream folder
layout to keep future merges reviewable. Build success does not establish live DB or gameplay
compatibility; no game server is launched as part of the build.

## Spawn and academy diagnostics

ASGS configuration and instance deployment are documented in [CLUSTER.md](CLUSTER.md).

`SR_GameServer.exe --gameplay-self-test` exercises native population arithmetic,
safe-region retention, region-online assignment, camp ID comparisons and honor
point storage without starting server services. Run the runtime server normally
for real spawn/AI checks; its text report includes per-world configured nest
capacity and periodic AI/object population totals. Object pools grow on demand.
Configured nest counts are population targets, not a promise of unlimited
hardware capacity. Valid safe-region monsters now remain alive; event lifetimes
and death cleanup still apply.

Run `sro_client.exe --map-data-check` with the Client directory as the working
directory. It opens Media through the production file manager, loads the normal
text tables and world map overlays, and writes Report/MapDataCheck.txt. Exit 0
requires at least one label and no missing label. Source fallback labels in
project/client_map_labels.h cover the supplied media's missing English labels;
nonempty resource translations take precedence. This command checks lookup,
not the final rendered screen.

Academy creation keeps the normal level/gold and membership checks. Honor skills
require a ranked camp; an empty camp database gives an empty ranking. Source
reports record academy eligibility, request type and errors. SQL integration
validation used a transaction rolled back after creation, join and graduation;
it did not leave test camps or members in the database.
