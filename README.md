# VSRO_Rewrite

C++ rewrite of the Joymax Silkroad Online (vSRO) server modules, based on the IDA analysis in
`..\VSRO_Analysis` (function names, behaviour comments, per-module progress markdown).

Built with **Visual Studio 2026** (MSVC v145, `cl 19.5x`, static CRT) as C++20 and as 64-bit programs. The
original binaries are 32-bit programs of Visual C++ 2005 SP1. What differs from them, and how it was
checked, is in [docs/MODERNIZE.md](docs/MODERNIZE.md).

## Layout

| Path | Content |
|---|---|
| `toolchain/` | Environment script for the compiler, the fetch scripts (Ninja, D3DX, a portable compiler) and a smoke test |
| `JMX_Library/` | Shared libraries, laid out like the original `D:\WORK2005\JMX_Library` tree (BSLib, BSNet) |
| `JMX_ServerFramework/` | Server framework, laid out like `D:\WORK2005\JMX_ServerFramework` (server application base, processes, overlap jobs, server data, config, monitor GUI, NT service) |
| `JMX_CommonServers/` | Server applications: GatewayServer, DownloadServer, MachineManager, FarmManager (`build.cmd gateway download machine farm`). All servers use one [framework](JMX_ServerFramework/FRAMEWORK.md) |
| `docs/address-map.tsv` | Original function address and IDA name for every ported function |
| `docs/original-bugs/` | Bugs found in the originals; reproduced on purpose and marked `BUG(<ID>)` in the code |
| `docs/hotfixes/` | Deliberate deviations from the originals, with the binary evidence behind each one |
| `toolchain/test/` | Smoke test: `hello.cpp` reports the compiler (`_MSC_VER` 1950 or later) |

## Build

A step by step setup -- Visual Studio 2026, D3DX, the server keys in `Server.cfg`,
and the command line, Visual Studio, Rider and CLion builds -- is in
[docs/INSTALL.md](docs/INSTALL.md).

```bat
build.cmd
build.cmd servers
build.cmd gameserver
build.cmd NO_UI=1 servers gameserver gfxfilemanager
build.cmd tests gamemath
```

`build.cmd` builds the libraries (the base build and the per-module builds), `build.cmd servers`
the server exes (`gateway download machine farm agent global shard`), `build.cmd gameserver`
SR_GameServer.exe. [`targets.py`](targets.py) is the build description: every target, flag set,
define set and source list (in link order), with the reasons behind them. `tools\gen_ninja.py`
turns it into `build\build.ninja` and `build.cmd` runs it
with [Ninja](https://ninja-build.org/) (`toolchain\ninja`, fetched by `tools\setup.ps1`): one
compile per object with `/showIncludes`, so a changed header or a changed define / flag rebuilds
exactly what it affects, the targets compile in parallel and a build with nothing to do takes a
fraction of a second. `tools\gen_ninja.py` also writes `compile_commands.json` next to the build
file for clangd / editors.

`NO_UI=1` builds servers without any window code and `tests gamemath` the
tests that need no database. Each combination has its own folder below `build`. The options and
what was tested with each are in [docs/MODERNIZE.md](docs/MODERNIZE.md), the way to Linux in
[docs/LINUX.md](docs/LINUX.md).

Compiler and linker options follow the original binaries (PE headers, Rich headers, code
patterns), without their link time code generation: `/O2 /EHa /GS /MT`, link
`/DEBUG /INCREMENTAL:NO /RELEASE`, `/OPT:NOREF
/OPT:NOICF` for the 2007-project servers and `/OPT:REF /OPT:ICF` for SR_ShardManager and
SR_GameServer (plus `/LARGEADDRESSAWARE`), system libraries in the original import order and the
manifest embedded with `mt.exe` (without UAC settings, like the originals'). See the comments in
`targets.py`.

The offsets in the comments of the classes are those of the 32-bit originals. `BS_WIRE_ASSERT` checks the structures of
packets, files and database rows. The build uses the checked-iterator mode of the
originals (`_ITERATOR_DEBUG_LEVEL=1`, once `_SECURE_SCL=1`); a failed check throws `std::out_of_range` as in the originals
(`JMX_Library/BSLib/Toolset.h`, `tools/gen_stl.py`).

The original source paths survive in assert strings (`D:\WORK2005\JMX_Library\BSLib\...`,
`D:\WORK2005\JMX_ServerFramework\ServerFramework\...`, `D:\WORK2005\JMX_CommonServers\<Server>\...`);
the repo follows that layout. Where a file name is not recorded (the network library is only known
from the `IBSNet` interface), the name is a guess.

### Optional protection features

`XTRAP_ENABLED` and `IBUV_ENABLED` are build-time options with default `0` (`Common\FeatureFlags.h`
and `targets.py`). The default build excludes `XTrap.cpp`, `IBUVProcess.cpp` and `ImageTrans.dll`,
so AgentServer runs without XTrap and GatewayServer logs in without the image code. Build with
`XTRAP_ENABLED=1` and/or `IBUV_ENABLED=1` to restore them. The old `AGENT_XTRAP_DETECTION_OFF=1`
applies only to an `XTRAP_ENABLED=1` build (though it still silences suspect-report logging), and
`IBUVEnabled "0"` applies only to an `IBUV_ENABLED=1` build. Details and the full behavior table
are in [docs/INSTALL.md](docs/INSTALL.md).

### Client language

The client's language comes from `type.txt` in `Media.pk2` (`Language = "..."`). The stock vSRO
file says `"Vietnam"`, a name the shipped 1.188 client no longer recognises (its Vietnam branch
is patched dead). The original therefore keeps the Korean defaults, and text breaks lines
inside words. Two build options of `targets.py`, neither in the original, handle this:

| Option | Default | Effect |
|---|---|---|
| `CLIENT_UI_LANGUAGE` | `4` (English) | The text column of the text tables. Only the texts change. |
| `CLIENT_DEFAULT_LANGUAGE` | `4` (English) | The language whose word wrap and login flags apply when `type.txt` names no known language. A known name still wins. |

An empty value (`CLIENT_DEFAULT_LANGUAGE=`) builds the original behaviour. Neither option
changes what the client sends to the server. The client always runs as language 5 after
startup (`WinMain`), and the language never appears in a packet. Details, addresses and the
checks behind this are in [docs/hotfixes/client-language.md](docs/hotfixes/client-language.md).

## Toolchain

```bat
toolchain\env.cmd                                    :: per shell: PATH/INCLUDE/LIB of VS 2026 (x64)
cl /nologo /O2 /MT /EHsc toolchain\test\hello.cpp
```

`toolchain\env.cmd` finds the newest Visual Studio 2026 install with the C++ build tools through
`vswhere` and runs its `vcvarsall.bat` for x64;
`OPENVSRO_VS=<install folder>` picks a specific install. The launcher additionally needs the MFC
component. Setup details: [docs/INSTALL.md](docs/INSTALL.md).

## Disclaimer

This project is for educational and research purposes: studying how a mid-2000s MMO server was
built and keeping it interoperable for private study. It is not affiliated with or endorsed by
Joymax or any publisher of Silkroad Online. "Silkroad Online" and related names are trademarks of
their respective owners.

The repository contains only original code written for this project. No original binaries, game
data, client files or database content are included, and none will be accepted. To run anything
built from here you need your own legitimately obtained copy of the game files.
