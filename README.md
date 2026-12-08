# VSRO_Rewrite

C++ rewrite of the Joymax Silkroad Online (vSRO) server modules, based on the IDA analysis in
`..\VSRO_Analysis` (function names, behaviour comments, per-module progress markdown).

Built with the same compiler as the original binaries: **Visual C++ 2005 SP1**
(`cl 14.00.50727.762`, x86, static CRT), kept portable inside `toolchain/` so nothing is
installed on Windows.

## Layout

The top folders are the numbered solution folders of the original `SRO_Server` solution, and
every project is the folder of its name below them: `OpenVSRO.sln` shows the same tree as the
disk.

| Path | Content |
|---|---|
| `10-Library/` | Shared libraries: BSLib, BSNet, StringChecker, the game server's EngineCommon and NavMesh_New, the pack file manager GFXFileManager, the client's gfxmainframe, and `ThirdParty/` (zlib, Lua, libjpeg, Ogg Vorbis, the DirectX 9.0 headers) |
| `20-Framework/` | Server framework `ServerFramework` (server application base, processes, overlap jobs, server data, config, monitor GUI, NT service) and the client network base `ClientNet` |
| `30-CommonServers/` | Server applications: AgentServer, Certification (part of GatewayServer), DownloadServer, FarmManager, GatewayServer, GlobalManager, MachineManager. FarmManager is built on the older 2007 framework, see [its README](30-CommonServers/FarmManager/README.md) |
| `40-ContentsServers/` | SR_GameServer, SR_Quest (part of SR_GameServer), SR_ShardManager and their shared ServerCommon |
| `50-Tools/` | The Rust CertificationServer, the setup script, the project file and constant generators and the analysis scripts |
| `60-Client/` | The game client (Client, Landscape) and the launcher |
| `99-Test/` | Smoke test: `hello.cpp` must report `_MSC_FULL_VER=140050727` |
| `toolchain/` | Fetch script and environment script for the portable compiler |
| `docs/address-map.tsv` | Original function address and IDA name for every ported function |
| `docs/original-bugs/` | Bugs found in the originals; reproduced on purpose and marked `BUG(<ID>)` in the code |

## Build

A step by step setup -- the portable compiler, the DirectX SDK, the server keys in `Server.cfg`,
and the command line, Visual Studio, Rider and CLion builds -- is in
[docs/INSTALL.md](docs/INSTALL.md).

```bat
toolchain\env.cmd
nmake
nmake servers
```

`nmake` builds the libraries (the base build and the per-module builds), `nmake servers` the
server exes (`gateway download machine farm agent global shard`), `nmake gameserver`
SR_GameServer.exe.

Compiler and linker options follow the original binaries (PE headers, Rich headers, code
patterns): `/O2 /GL /EHa /GS /MT`, link `/LTCG /DEBUG /INCREMENTAL:NO /RELEASE`, `/OPT:NOREF
/OPT:NOICF` for the 2007-project servers and `/OPT:REF /OPT:ICF` for SR_ShardManager and
SR_GameServer (plus `/LARGEADDRESSAWARE`), system libraries in the original import order and the
empty `/MT` manifest embedded with `mt.exe` as the only resource. See the Makefile comments.

The original source paths survive in assert strings (`D:\WORK2005\JMX_Library\BSLib\...`,
`D:\WORK2005\JMX_ServerFramework\ServerFramework\...`, `D:\WORK2005\JMX_CommonServers\<Server>\...`).
The repo is laid out like the original solution instead, so `D:\WORK2005\JMX_Library\BSLib\...`
is `10-Library\BSLib\...` here. Where a file name is not recorded (the network library is only
known from the `IBSNet` interface), the name is a guess.

## Toolchain

```bat
powershell -ExecutionPolicy Bypass -File toolchain\fetch_msvc8.ps1   :: ~20 s, ~300 MB in toolchain\msvc8sp1
toolchain\env.cmd                                                   :: per shell: PATH/INCLUDE/LIB
cl /nologo /O2 /MT /EHsc 99-Test\hello.cpp
```

Origin and checks (the toolchain is a community redistribution, not an official download):

- Archive `archaic-msvc/msvc800_sp1` pinned by SHA-256 (same pin as `jaenster/setup-msvc`).
- `cl.exe` reports `14.00.50727.762`; the original EXEs' Rich headers say build 50727.
- 24 binaries carry a valid Microsoft Authenticode signature. `c1/c1xx/c2.dll` and `mspdb80.dll`
  are unsigned (VS2005 signed them only through the MSI), so the script downloads a second,
  independent copy (`Drahsid/ffxiv_msvc8.0sp1`) and requires all common binaries to be identical.
- Static CRT check: 209 of 245 `libcmt` functions linked into the smoke test occur byte-identically
  (relocations masked) in `GatewayServer.exe`; most of the rest are not used by the server
  (`printf`, `mainCRTStartup`) or straddle the 64-byte comparison window.

## Disclaimer

This project is for educational and research purposes: studying how a mid-2000s MMO server was
built and keeping it interoperable for private study. It is not affiliated with or endorsed by
Joymax or any publisher of Silkroad Online. "Silkroad Online" and related names are trademarks of
their respective owners.

The repository contains only original code written for this project. No original binaries, game
data, client files or database content are included, and none will be accepted. To run anything
built from here you need your own legitimately obtained copy of the game files.
