# Install and build

`Build.ps1` is the only supported build entry point. It prepares the required toolchain and
original inputs, then builds through the repository Makefile. Original game files are not copied
into the repository.

- [1. What you need](#1-what-you-need)
- [2. Clone](#2-clone)
- [3. The DirectX SDK](#3-the-directx-sdk-client-only)
- [4. Build with Build.ps1](#4-build-with-buildps1)
- [5. Build targets](#5-build-targets)
- [6. Build in an IDE](#6-build-in-an-ide)
- [7. Keys from your own binaries](#7-keys-from-your-own-binaries)
- [8. Troubleshooting](#8-troubleshooting)

---

## 1. What you need

| | Why | Where |
|---|---|---|
| **Windows 10/11, x64** | the build is x86, the tools are Windows only | — |
| **Git** | clone the repository | <https://git-scm.com/download/win> |
| **Python 3.8+ on `PATH` as `python`** | optional standalone resource/key tools | <https://www.python.org/downloads/windows/> — tick *Add python.exe to PATH* |
| **Visual C++ 2005 SP1** | the compiler the original binaries were built with (`cl 14.00.50727.762`) | downloaded and verified by `Build.ps1` into `toolchain\msvc8sp1` |
| **DirectX SDK (August 2009)** | only to link `sro_client.exe` | `Build.ps1` downloads and installs it when needed |
| **Your own original binaries** | they carry the resources and the server keys that are not in this repository | your own legitimately obtained copy of the game |

Visual Studio is **not** required to build. It is only one of the ways to drive the build, see
[step 6](#6-build-in-an-ide).

### The original binaries

No original code, binary, game data or database content is in this repository, and none will be
accepted. On first build, `Build.ps1` asks for one folder containing these four files:

| File | Supplies |
|---|---|
| `silkroad.exe` (the launcher) | the launcher's dialogs, bitmaps and icons |
| `sro_client.exe` | the client's icons, cursors, dialogs, string tables and version info |
| `SR_GameServer.exe` | `SilkDataHashKey` |
| `GatewayServer.exe` | `CertifyUserKey` |

The files are read but never copied into the repository. Only extracted resources and generated
key configuration are cached under the ignored `build\inputs` folder.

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

Needed only for `sro_client.exe`: the client links `d3d9.lib`, `d3dx9.lib`, `dsound.lib`,
`ddraw.lib` and `dxguid.lib`. The **headers** are already in `ThirdParty\DirectX`, so only the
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

`Build.ps1` looks for the SDK and downloads the August 2009 installer if it is missing. The
installer requires you to accept its license and choose the DirectX Headers and Libs feature.

> The June 2010 SDK also works for the libraries, but its installer fails with error **S1023** on
> machines that have a newer Visual C++ 2010 redistributable. August 2009 avoids that.

---

## 4. Build with Build.ps1

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Build.ps1
```

The menu guides the first build through selecting a single folder containing the four original
executables. It extracts the two keys and both resource sets, caches only those generated inputs,
and reuses them on later builds. To refresh them without a prompt:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Build.ps1 -Originals "D:\vSRO\originals"
```

The build is also available without the menu:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Build.ps1 -Target everything
```

`Build.ps1` downloads and verifies the compiler, installs Rust when required, and handles the
DirectX SDK for client builds. C++ files compile in parallel (`/MP`); Cargo uses available CPU
cores by default.

## 5. Build targets

Pass one of these values with `-Target`:

| Target | Builds |
|---|---|
| `all` | the static libraries, base build and per-module builds |
| `servers` | server executables and the CertificationServer |
| `clients` | launcher, client and GFXFileManager |
| `everything` | all server and client outputs |
| `gameserver` | `SR_GameServer.exe` |
| `client_lib` | the ported client files into `build\lib\sro_client.lib` |
| `client` | `sro_client.exe` |
| `launcher` | `Silkroad.exe` |
| `gfxfilemanager` | `GFXFileManager.dll` |
| `clean` | removes generated build folders but keeps cached `build\inputs` |
| `setup` | verifies/downloads the C++ toolchain only |

Other individual targets include `agent`, `download`, `farm`, `gateway`, `global`, `machine`,
`shard`, and `certificationserver`. Use `-Clean` to clean generated outputs before building a
target. The faster `-Fast` option skips LTCG and uses isolated `build\fast` outputs; it can change
code generation and is not suitable when matching original binaries is important.

Server and client binaries are built under `build\server\bin` and `build\client\bin`; distributable
copies are written to `dist_out\server` and `dist_out\client`.

---

## 6. Build in an IDE

`OpenVSRO.sln` holds one project per build target:

| Project | Target |
|---|---|
| `Libraries` | `all` |
| `Servers` | `servers` |
| `GameServer` | `gameserver` |
| `GFXFileManager` | `gfxfilemanager` |
| `Launcher` | `launcher` |
| `Client` | `client` |

They are **Makefile projects**: the IDE never compiles anything itself; it invokes `Build.ps1`
with the matching target. The IDE's own compiler is irrelevant to the result — it is used only for
code navigation and IntelliSense.

### Visual Studio 2022 (and newer)

1. Install the **Desktop development with C++** workload (the C++ project system; its toolset is
   not used for the build).
2. `File > Open > Project/Solution` → `OpenVSRO.sln`.
3. The configuration is `Release | Win32`; there is no other one.
4. `Build > Build Solution`, or right-click a single project → `Build`.
5. To debug a server, right-click it → `Set as Startup Project` → `Debug > Start New Instance`.
   The PDBs next to the exes are real: breakpoints and call stacks work.

### JetBrains Rider

1. Rider needs a Microsoft toolchain present for the C++ project model — the Build Tools for
   Visual Studio are enough, no full VS install.
2. `File > Open` → `OpenVSRO.sln`. Rider loads the same Makefile projects.
3. Pick `Release | Win32` in the configuration dropdown and press `Build Solution`.
4. `Run > Edit Configurations` → an *Executable* configuration pointing at
   `build\server\bin\<exe>` or `build\client\bin\<exe>` to
   run or debug one of the outputs.

### JetBrains CLion

CLion does not read `.sln`. Open the repository folder and add a **custom build target**
(`Settings > Build, Execution, Deployment > Custom Build Targets`) with a toolchain whose build
tool is `powershell.exe`, arguments `-NoProfile -ExecutionPolicy Bypass -File Build.ps1 -Target
<target>`, and the repository as its working directory. For CLion to accept a Visual Studio
toolchain at all, `vcvarsall.bat` has to define `VisualStudioVersion`; the
[SRO_DevKit notes](https://florian0.gitlab.io/sro_devkit/getting-started/supported-ides/clion/)
describe that trick for Visual Studio 2005.

### Visual Studio 2005

Not needed, and not supported as a project: `.vcxproj` is a 2010-and-later format. The compiler in
`toolchain\msvc8sp1` *is* the 2005 compiler; use `Build.ps1` regardless of which Visual Studio
version is installed.

### Visual Studio Code

Add a task that runs `Build.ps1`:

```json
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "gameserver",
      "type": "shell",
      "command": "powershell.exe",
      "args": ["-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "Build.ps1", "-Target", "gameserver"],
      "group": "build"
    }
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
| `SR_GameServer` / `SilkDataHashKey` | the billing side (`SilkHashKey` of `tools\CertificationServer`'s `Certification.xml`) | every silk answer is refused: *Failed to getting silk data: received md5 string is invalid* |
| `GatewayServer` / `CertifyUserKey` | the `_CertifyUser` procedure of the account database | `_CertifyUser` gets an empty publisher key and refuses the logins |

```
SR_GameServer
{
	Certification "192.168.1.121",15882
	SilkDataHashKey                 "<key>"
}
```

The standalone generators can read the key out of your own original exe and write it into a
separate `Server.cfg`. They never print the key:

```bat
py tools\gen_silk_constants.py "D:\vSRO\server\SR_GameServer.exe"
py tools\gen_certify_constants.py "D:\vSRO\server\GatewayServer.exe" "D:\OpenVSRO\server\Server.cfg"
```

`Build.ps1` is the only supported build entry point. On the first build it asks for one folder
containing `SR_GameServer.exe`, `GatewayServer.exe`, `silkroad.exe`, and `sro_client.exe`. It
extracts both server keys and the launcher/client resources, caches the generated inputs under
the ignored `build\inputs` folder, and reuses them on later builds. The keys are applied to
generated `Server.cfg` files beside the server binaries and in `dist_out\server`; the repository's
root `Server.cfg` is not changed. Pass `-Originals <folder>` to refresh inputs without prompting.

The scripts accept any build: they find the value by structure (a string, the instruction that
pushes it, a code signature), not at a fixed address. When the code has a different shape, or
the candidates disagree, the script stops with "... was not found" / "... is ambiguous" and
writes nothing, instead of a wrong key. The original servers ignore the two extra lines, so one
`Server.cfg` serves both.

The launcher's pack file key is built in (`169841`, the same key `sro_client` uses for the same
pack files). `tools\gen_security_constants.py` remains an optional developer utility for
regenerating security tables for another client version.

### Resources

The repository keeps no `.rc` for the client or launcher because their dialogs, bitmaps and icons
are original data. `Build.ps1` extracts these resources and validates launcher dialog 102 and
client dialog 164 before building. Missing dialogs stop the build rather than producing an exe
whose main window cannot open. Automated builds without private originals may pass
`-NoOriginals`; that uses the client's minimal built-in resources and skips keyed `Server.cfg`
generation.

---

## 8. Troubleshooting

| Message | Cause |
|---|---|
| C++ toolchain verification fails | rerun `Build.ps1`; it downloads the pinned compiler and stops if its hash/version is wrong |
| `nmake client needs DXSDK_LIB=<DirectX 9 SDK Lib folder>` | the SDK could not be found or installed; install the August 2009 SDK, then rerun `Build.ps1` |
| `the silk data key ... was not found` (or another generator's "not found") | the file is not the module the script reads (e.g. GatewayServer.exe given to the silk script), or a build whose code has a different shape |
| `LNK1104: cannot open file 'd3d9.lib'` | rerun `Build.ps1` after installing the DirectX Headers and Libs feature |
| *Failed to getting silk data: received md5 string is invalid* | `SilkDataHashKey` is missing from the `SR_GameServer` block of `Server.cfg`, or it differs from the billing side's key |
| `python is not recognized` | Python is needed only for optional standalone helper scripts |
| the toolchain download fails a SHA-256 check | the pinned archive changed upstream — do not bypass the check, open an issue |

---

## What you get

```
build\server\bin\      server executables
build\client\bin\      Silkroad.exe, sro_client.exe, GFXFileManager.dll
dist_out\server\       server distribution and generated Server.cfg
dist_out\client\       client distribution
```

Running any of them needs your own legitimately obtained game files, database and configuration.
This repository ships none of that.
