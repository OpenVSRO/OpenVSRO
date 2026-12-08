# Install and build

Everything this repository needs lives inside the repository folder: the compiler is a portable
copy, the DirectX SDK is reached through a junction, and the machine specific paths sit in one
generated file. Nothing is installed system wide, and no original game data is ever copied in.

- [1. What you need](#1-what-you-need)
- [2. Clone](#2-clone)
- [3. The DirectX SDK](#3-the-directx-sdk-client-only)
- [4. Run the setup script](#4-run-the-setup-script)
- [5. Build from the command line](#5-build-from-the-command-line)
- [6. Build in an IDE](#6-build-in-an-ide)
- [7. Keys from your own binaries](#7-keys-from-your-own-binaries)
- [8. Troubleshooting](#8-troubleshooting)

---

## 1. What you need

| | Why | Where |
|---|---|---|
| **Windows 10/11, x64** | the build is x86, the tools are Windows only | — |
| **Git** | clone the repository | <https://git-scm.com/download/win> |
| **Python 3.8+ on `PATH` as `python`** | the Makefile calls `python` for the resource copier, and the key generators are Python | <https://www.python.org/downloads/windows/> — tick *Add python.exe to PATH* |
| **Visual C++ 2005 SP1** | the compiler the original binaries were built with (`cl 14.00.50727.762`) | fetched into `toolchain\msvc8sp1` by the setup script — **nothing is installed** |
| **DirectX SDK (August 2009)** | only to link `sro_client.exe` | see [step 3](#3-the-directx-sdk-client-only) |
| **Your own original binaries** | they carry the resources and the server keys that are not in this repository | your own legitimately obtained copy of the game |

Visual Studio is **not** required to build. It is only one of the ways to drive the build, see
[step 6](#6-build-in-an-ide).

### The original binaries

No original code, binary, game data or database content is in this repository, and none will be
accepted. Two files from your own copy are read at build time (never copied in, never
committed):

| File | Supplies |
|---|---|
| `silkroad.exe` (the launcher) | the launcher's dialogs, bitmaps and icons |
| `sro_client.exe` | the client's icons, cursors, dialogs, string tables and version info |

Everything still builds without them; the affected exe just gets no resources. No key is compiled
in: the servers read theirs from `Server.cfg` at run time
([step 7](#7-keys-from-your-own-binaries)), so the same exes work with any setup.

---

## 2. Clone

```bat
git clone https://github.com/OpenVSRO/OpenVSRO
cd OpenVSRO
```

Keep the path short and free of spaces if you can — the 2005 toolchain is old enough to dislike
very long paths.

---

## 3. The DirectX SDK (client only)

Needed only for `nmake client`: the client links `d3d9.lib`, `d3dx9.lib`, `dsound.lib`,
`ddraw.lib` and `dxguid.lib`. The **headers** are already in `10-Library\ThirdParty\DirectX`, so only the
libraries come from the SDK. Server builds do not need it at all.

Use the **August 2009** SDK — the same vintage as the original client:

1. Download `DXSDK_Aug09.exe`: <https://archive.org/details/dxsdk_aug09>
2. Run it and accept the licence.
3. On the **Installation Options** page, open the dropdown next to **DirectX Symbol Files** and
   pick *This feature will be installed on local hard drive*. The other features can stay as they
   are.

   ```
   Install DirectX Runtime
   DirectX Documentation
   DirectX Samples and Source Code
   DirectX Utilities
   DirectX Headers and Libs          <- needed
   DirectX Redistributable Files
   DirectX Symbol Files              <- switch this on
   ```
4. Finish the install. The default location is
   `C:\Program Files (x86)\Microsoft DirectX SDK (August 2009)`.

The setup script finds it there by itself. If you installed it somewhere else, pass the folder:
`-DxSdk "E:\SDKs\Microsoft DirectX SDK (August 2009)"`.

> The June 2010 SDK also works for the libraries, but its installer fails with error **S1023** on
> machines that have a newer Visual C++ 2010 redistributable. August 2009 avoids that.

---

## 4. Run the setup script

```powershell
powershell -ExecutionPolicy Bypass -File 50-Tools\setup.ps1
```

With your own binaries — one or more folders, searched for all four files:

```powershell
powershell -ExecutionPolicy Bypass -File 50-Tools\setup.ps1 -Originals "D:\vSRO\server,D:\vSRO\client\bin"
```

What it does:

| Step | Result |
|---|---|
| fetches the compiler | `toolchain\msvc8sp1` (~300 MB, pinned by SHA-256 and cross-checked against a second copy) |
| finds the DirectX SDK | `toolchain\dxsdk` — a directory junction, so no absolute SDK path ends up in the build |
| finds your originals (`-Originals`) | the `sro_client.exe` / `silkroad.exe` whose resources the client and launcher builds copy |
| writes `toolchain\local.cmd` | `DXSDK_LIB`, and `CLIENT_RES` / `LAUNCHER_RES` when the matching exe was found |
| checks | prints the `cl` banner; it must say `14.00.50727.762` |

`toolchain\env.cmd` calls `toolchain\local.cmd`, so the command line build and the IDE projects
both see those variables. Both generated files are in `.gitignore`.

Options:

| Option | Meaning |
|---|---|
| `-DxSdk <folder>` | use this DirectX SDK instead of searching |
| `-Originals <folder>[,<folder>...]` | folders holding your own original binaries |
| `-SkipToolchain` | do not download the compiler |

---

## 5. Build from the command line

```bat
build.cmd                     the libraries
build.cmd servers             every server exe
build.cmd gameserver          SR_GameServer.exe
build.cmd gfxfilemanager      GFXFileManager.dll
build.cmd launcher            Silkroad.exe
build.cmd client              sro_client.exe
build.cmd clean               delete build\
build.cmd clean gameserver    a clean SR_GameServer.exe
```

`build.cmd` puts the portable toolchain on `PATH` for that one call and runs `nmake`. Everything
lands in `build\bin`. To run `nmake` yourself instead:

```bat
toolchain\env.cmd
nmake gameserver
```

`toolchain\env.cmd` changes only the current shell.

| Target | Builds |
|---|---|
| `all` (default) | the static libraries, base build and per-module builds |
| `servers` | `gateway download machine farm agent global shard` |
| `gameserver` | `SR_GameServer.exe` |
| `client_lib` | the ported client files into `build\lib\sro_client.lib` |
| `client` | `sro_client.exe` |
| `launcher` | `Silkroad.exe` |
| `gfxfilemanager` | `GFXFileManager.dll` |
| `clean` | removes `build\` |

> `nmake` decides what to rebuild from file timestamps, not from compiler options. After
> changing a define, delete the matching folder under `build\obj`
> (or the single `.obj`) so the file is compiled again.

---

## 6. Build in an IDE

`OpenVSRO.sln` is laid out like the original `SRO_Server` solution: one project per library, per
server and per part of a server, in the original's numbered solution folders. The repository is
laid out the same way: every solution folder is a folder at its top, and every project the folder
of its name below it (`10-Library\BSLib`, `40-ContentsServers\SR_Quest`, `60-Client\Client`). The
original's folder names have a space (`30-Common Servers`, `40-Contents Servers`); ours do not, so
no path needs quotes.

| Solution folder | Projects (nmake target) |
|---|---|
| `10-Library` | `BSLib` (`all`), `StringChecker`, `BSNet`, `EngineCommon`, `NavMesh_New`, `GFXFileManager` (`gfxfilemanager`), `gfxmainframe`, `ThirdParty` |
| `20-Framework` | `ClientNet`, `ServerFramework` |
| `30-CommonServers` | `AgentServer` (`agent`), `Certification`, `DownloadServer` (`download`), `FarmManager` (`farm`), `GatewayServer` (`gateway`), `GlobalManager` (`global`), `MachineManager` (`machine`) |
| `40-ContentsServers` | `SR_GameServer` (`gameserver`), `SR_Quest`, `SR_ShardManager` (`shard`), `ServerCommon` |
| `50-Tools` | `CertificationServer` (Rust, `cargo build`), and the scripts of `50-Tools\` |
| `60-Client` | `Client` (`client`), `Landscape`, `Launcher` (`launcher`) |
| `99-Test` | the toolchain smoke test |

The projects with a target in the table build with the solution. The others are parts of
another project's target (`SR_Quest` of `gameserver`, `Certification` of `gateway`, `BSNet` of
`all` ...): they are there for their source folders, and run that target when you build them on
their own. `ThirdParty` (zlib, Lua, libjpeg, Ogg Vorbis, the DirectX 9.0 headers) is compiled
into several targets and builds nothing on its own. Every exe and dll project depends on `BSLib`, so `Build Solution` runs `nmake all` —
every server library, and `build\bin` — once, before the targets that use them run side by side.
The original's `ServerFrameworkRes`, its DataLoader, MD5Maker and ServiceMgr tools and its
"Job Defines" headers have no project, because none of them is in the repository.

They are **Makefile projects**: the IDE never compiles anything itself, it runs `build.cmd`, which
uses the 2005 toolchain. The IDE's own compiler is irrelevant to the result — it is used only for
code navigation and IntelliSense, from the include paths and defines in `ide\OpenVSRO.props`.

### The two configurations

Both of them are the same nmake build, with the Makefile's own `FAST` switch as the difference:

| Configuration | Runs | Code generation | Output |
|---|---|---|---|
| `Release` | `build.cmd <target>` | `/O2 /GL` + `/LTCG` | `build\bin` |
| `Debug` | `build.cmd FAST=1 <target>` | `/O2`, no `/GL`, no `/LTCG` | `build\fast\bin` |

`Release` is the build that reproduces the originals' code layout, and the one to ship. Its
single-threaded LTCG link is slow — about 13 minutes for `SR_GameServer.exe`. `Debug` moves the
code generation into the parallel compile instead, which makes the link short; use it while
working. Neither is a `/MD` + `_DEBUG` build (there is no debug CRT here, the originals are `/MT`
release builds), and **both** are `/Z7 /DEBUG` builds with a PDB next to the exe, so you can set
breakpoints and get a real call stack in either one.

The two trees are separate, so switching configuration does not invalidate the other build.

### Regenerating the project files

`ide\*.vcxproj` lists every source file, and `ide\*.vcxproj.filters` puts it in the folder it
has on disk: every project is the folder `<solution folder>\<project>`, and its Solution Explorer
folders are that folder's subdirectories — the filters only mirror the disk, they group nothing on
their own. The features are real directories: `SR_GameServer\AI`, `SR_ShardManager\AdminQuery`,
`ServerCommon\RefData`, `BSNet\Socket`, `ServerFramework\UI`, `Client\Guild`,
`Client\Interface\Controls`, `Launcher\Dialogs` ...; only a project's core (its main process, its
`WinMain`, the game loop) stays at its top, and the small single-purpose libraries and servers
(`BSLib`, `EngineCommon`, `NavMesh_New`, `AgentServer`, `GatewayServer` ...) are their core.

A new file goes into the directory of its feature. A file of the same directory is included by its
name; any other by its path below an include root — `10-Library`, `20-Framework`,
`30-CommonServers`, plus `40-ContentsServers` for the contents servers and `60-Client` for the
client and the launcher (`"Client/Guild/SGuildInfo.h"`, `"BSNet/Msg/Msg.h"`,
`"SR_ShardManager/Guild/Guild.h"`, `"ClientNet/MassiveMsg.h"`). A new project is a new folder
below its solution folder and a new line in `PROJECTS` of `50-Tools\gen_ide_projects.py`. A new
directory needs its inference rules
in the `Makefile`: copy the rules of its parent directory. Where the object folder mirrors the
source folder (`build\obj\gs`, `build\obj\cl`, `build\obj\ln`), the copy gets the new subfolder and
the folder lists get the new object folder; the servers' flat object folders (`build\obj\BSNet`,
`build\obj\SR_ShardManager` ...) stay as they are. Both IDE files are generated:

```
py 50-Tools\gen_ide_projects.py
```

Run it after adding, removing or moving source files, or just let Visual Studio add the file — with real
file lists (instead of the `**\*.cpp` wildcards this used to have) it can do that itself, and it
no longer warns about "Wildcards and/or some other MSBuild constructs" on every load. Adding a
file to a project is only for navigation; what actually gets compiled is the object list in the
`Makefile`.

### Visual Studio 2022 (and newer)

1. Install the **Desktop development with C++** workload (the C++ project system; its toolset is
   not used for the build).
2. `File > Open > Project/Solution` → `OpenVSRO.sln`.
3. Pick `Debug | Win32` or `Release | Win32` in the toolbar (see the table above), then
   `Build > Build Solution`, or right-click a single project → `Build`.
4. Solution Explorer shows the numbered solution folders, and in each project its folders on
   disk — the same tree Rider shows. `Ctrl+,` searches all of them.
5. `SR_GameServer` is the startup project of a fresh checkout. To debug another server,
   right-click it → `Set as Startup Project` and press `F5`. The debugger
   command of every exe project is already set to that configuration's output, so there is
   nothing to configure. The PDBs next to the exes are real: breakpoints and call stacks work.

### JetBrains Rider

1. Rider needs a Microsoft toolchain present for the C++ project model — the Build Tools for
   Visual Studio are enough, no full VS install.
2. `File > Open` → `OpenVSRO.sln`. Rider loads the same Makefile projects, with the same folders
   and the same two configurations.
3. Pick `Debug | Win32` or `Release | Win32` in the configuration dropdown and press
   `Build Solution`.
4. The projects that produce an exe come with their debugger command set, so Rider's generated
   run configuration starts the right binary. `Run > Edit Configurations` → an *Executable*
   configuration if you want different arguments or a different working directory.

### JetBrains CLion

CLion does not read `.sln`. Open the repository folder and add a **custom build target**
(`Settings > Build, Execution, Deployment > Custom Build Targets`) with a toolchain whose build
tool is `build.cmd` and the target name as its argument. For CLion to accept a Visual Studio
toolchain at all, `vcvarsall.bat` has to define `VisualStudioVersion`; the
[SRO_DevKit notes](https://florian0.gitlab.io/sro_devkit/getting-started/supported-ides/clion/)
describe that trick for Visual Studio 2005.

### Visual Studio 2005

Not needed, and not supported as a project: `.vcxproj` is a 2010-and-later format. The compiler in
`toolchain\msvc8sp1` *is* the 2005 compiler, so if you have the 2005 IDE installed, use its
command prompt — or just this repository's `build.cmd`, which is independent of any installed
Visual Studio.

### Visual Studio Code

Add a task that runs `build.cmd`:

```json
{
  "version": "2.0.0",
  "tasks": [
    { "label": "gameserver", "type": "shell", "command": "build.cmd gameserver", "group": "build" }
  ]
}
```

---

## 7. Keys from your own binaries

The originals have two keys compiled in that must match the other side of the setup. The
rewrite does not compile them in: it reads them at run time from the module's block of
`Server.cfg` (the file every server module reads, next to the exe). Without the line the key is
empty.

| `Server.cfg` block / line | Must match | Without it |
|---|---|---|
| `SR_GameServer` / `SilkDataHashKey` | the billing side (`SilkHashKey` of `50-Tools\CertificationServer`'s `Certification.xml`) | every silk answer is refused: *Failed to getting silk data: received md5 string is invalid* |
| `GatewayServer` / `CertifyUserKey` | the `_CertifyUser` procedure of the account database | `_CertifyUser` gets an empty publisher key and refuses the logins |

```
SR_GameServer
{
	Certification "192.168.1.121",15882
	SilkDataHashKey                 "<key>"
}
```

Two generators read the key out of your own copy of the original exe and write the line into
`Server.cfg` (the one next to the exe, or the path given as second argument). They never print
the key:

```bat
py 50-Tools\gen_silk_constants.py "D:\vSRO\server\SR_GameServer.exe"
py 50-Tools\gen_certify_constants.py "D:\vSRO\server\GatewayServer.exe" "D:\OpenVSRO\server\Server.cfg"
```

The scripts accept any build: they find the value by structure (a string, the instruction that
pushes it, a code signature), not at a fixed address. When the code has a different shape, or
the candidates disagree, the script stops with "... was not found" / "... is ambiguous" and
writes nothing, instead of a wrong key. The original servers ignore the two extra lines, so one
`Server.cfg` serves both.

The launcher's pack file key is built in (`169841`, the same key `sro_client` uses for the same
pack files). `50-Tools\gen_security_constants.py` only regenerates the security tables that are
already built in (`nmake SECURITY_CONSTANTS=1`, for another client version).

### Resources

The repository keeps no `.rc` for the client or the launcher, because their dialogs, bitmaps and
icons are original data. `50-Tools\copy_pe_resources.py` lifts them out of your own exe at build
time:

```bat
nmake client   CLIENT_RES="D:\vSRO\client\bin\sro_client.exe"
nmake launcher LAUNCHER_RES="D:\vSRO\client\bin\silkroad.exe"
```

`50-Tools\setup.ps1 -Originals ...` puts both into `toolchain\local.cmd`, so plain `build.cmd client`
picks them up. Without them the exes link against a minimal resource script and their dialogs
cannot open.

---

## 8. Troubleshooting

| Message | Cause |
|---|---|
| `'cl' is not recognized` | the toolchain is missing or `env.cmd` was not called — run `50-Tools\setup.ps1`, or use `build.cmd` |
| `nmake client needs DXSDK_LIB=<DirectX 9 SDK Lib folder>` | the setup script found no SDK: install the August 2009 SDK or pass `-DxSdk` |
| `the silk data key ... was not found` (or another generator's "not found") | the file is not the module the script reads (e.g. GatewayServer.exe given to the silk script), or a build whose code has a different shape |
| `LNK1104: cannot open file 'd3d9.lib'` | `DXSDK_LIB` points at a folder without the x86 libraries — it must be the SDK's `Lib\x86` |
| *Failed to getting silk data: received md5 string is invalid* | `SilkDataHashKey` is missing from the `SR_GameServer` block of `Server.cfg`, or it differs from the billing side's key |
| `python is not recognized` | Python is not on `PATH` under the name `python` (the Makefile calls it for the resource copier) |
| the toolchain download fails a SHA-256 check | the pinned archive changed upstream — do not bypass the check, open an issue |

---

## What you get

```
build\bin\
    GatewayServer.exe  DownloadServer.exe  MachineManager.exe  FarmManager.exe
    AgentServer.exe    GlobalManager.exe   SR_ShardManager.exe SR_GameServer.exe
    GFXFileManager.dll Silkroad.exe        sro_client.exe
```

Running any of them needs your own legitimately obtained game files, database and configuration.
This repository ships none of that.
