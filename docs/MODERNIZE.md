# Visual Studio 2026, 64-bit, console mode

What differs from the original programs, how it was checked and what is open.

1. The only compiler is Visual Studio 2026 (MSVC v145), and every program and DLL is a 64-bit one. The
   originals are 32-bit programs of VC++ 2005 SP1; the last commit that still builds with
   that compiler and for x86 is `70a180e27`.
2. The code is compiled as C++20, with precompiled headers and in parallel.
3. The servers run with their window or as console programs; `NO_UI=1` leaves the window code out.

The bytes of the packets, to the client and between the servers, are those of the originals.

## Options

```bat
build.cmd servers gameserver gfxfilemanager client launcher replacer smc_all
build.cmd NO_UI=1 servers gameserver gfxfilemanager
```

| Option | Meaning | Output |
|---|---|---|
| | the release build | `build` |
| `OPTIMIZE=0` | the build for working on the code: not optimised, linked incrementally; it builds in about half the time, the programs run slower | `build\dev` |
| `NO_UI=1` | servers and `GFXFileManager.dll` without window code | `build\noui` |
| `WIRE_CHECK=1` | writes the packet types into the objects, see [Packets](#packets) | `build\wire` |
| `PCH=0` | without the precompiled headers | the same folder, see `OUT` |
| `UNITY=0` | every source compiled on its own | the same folder, see `OUT` |
| `OUT=<folder>` | another output folder, for example `OUT=build\nopch` | |
| `XTRAP_ENABLED=1`, `IBUV_ENABLED=1` | build the optional XTrap and IBUV (image code) integrations; both are `0` by default and their sources (`XTrap.cpp`, `IBUVProcess.cpp`, `ImageTrans.dll`) are left out of the build (see [INSTALL.md](INSTALL.md)) | the same folder |

At run time:

| Setting | Meaning |
|---|---|
| `Server.cfg`: `ServerUI "window"` or `"console"` | how the servers run; `window` when it is missing |
| `-window`, `-console` | the same on the command line, it wins over `Server.cfg` |
| `Server.cfg`, `GatewayServer`: `IBUVEnabled "0"` | login without the image code and without `ImageTrans.dll` in an `IBUV_ENABLED=1` build; the default `IBUV_ENABLED=0` build already has no image code |

A console server writes its log to standard output and takes the commands `help`, `status`,
`servers`, `dump`, `log`, `suspected`, `reload` and `quit`. It needs no `ServerFrameworkRes.dll`.
Ctrl+C, `quit`, the stop event of MachineManager and a closed console window all end it the way
the window does. No message box and no assertion dialog waits there, they go to the log.

## C++20, precompiled headers and grouped sources

`/std:c++20` includes `/permissive-`. Under these rules a string literal does not convert to `char*`,
a name of a dependent base class needs `this->` or a qualifier, and an array passed to an overloaded
template may pick another overload. The last one changes data without a warning: a `char[N]` went
out raw instead of as a string. The [packet check](#packets) finds that.

`JMX_Library\BSLib\Pch.h` holds the Windows and C++ library headers. The framework with the common
servers, SR_ShardManager, SR_GameServer, the launcher and the client each have a `Pch.h` of their own
that adds their most expensive headers.

SR_GameServer, SR_ShardManager, the client, the launcher and the plugins of the service manager are
compiled in groups of up to 12 neighbouring sources (`build\unity`). `tools\unity.py` makes the groups:
it starts a new one when a file-local name (`static`, unnamed namespace, macro) repeats, and it keeps
the order of the sources, which is the order of the static constructors. A source that cannot share a
translation unit is listed in `CLIENT_ALONE` in `targets.py`.

Both hide an `#include` that a source forgot. `build.cmd PCH=0 UNITY=0 OUT=build\nopch <targets>` shows
it, and CI runs that build.

The compiler generates a function of a container again in every source that uses it, which was more than
half of the client's code. Two headers avoid that:

- `JMX_Library\BSLib\PointerMap.h` / `PointerList.h`: maps, multimaps, hash maps and lists of pointers are
  thin wrappers around one container of `void*`. `LMap`, `LList` and `stdext::hash_map` choose them for pointers.
- `JMX_Library\BSLib\SharedStl.h`: the larger functions of the strings and of the most used maps, sets, lists
  and vectors, and their memory functions, are compiled once, in `SharedStl.cpp`. The servers, the tools and
  the client are compiled with `/DBS_SHARED_STL` and link its object (`SHARED_STL`, `SV_CFLAGS` in
  `targets.py`). The launcher and `GFXFileManager.dll` have containers of their own kind and do not.

## What differs from VC++ 2005

| Subject | The originals | Now |
|---|---|---|
| A failed check of a container (`vector[]`, `end()` of a map or list) | throws `std::out_of_range`, which the packet handlers catch | the same. The current library would end the process. `tools\gen_stl.py` makes checked copies of its headers, `JMX_Library\BSLib\Toolset.h` turns the failure into the exception |
| Floating point | x87 | SSE2, x64 has no other. About 360 of 1.8 million integer results of the game math are 1 off, none more |
| Class layouts | 32-bit | 64-bit. The offsets in the comments are the original ones |
| `printf` of a float | rounds half away from zero | the same, through `legacy_stdio_float_rounding.obj` |
| DEP | off | on (`/NXCOMPAT`) |
| Address layout | fixed | fixed (`/DYNAMICBASE:NO`) |
| Heap | a damaged block is often survived | the process ends |
| An exception out of a destructor | allowed | the same, `/Zc:implicitNoexcept-` |
| `<hash_map>` | `stdext::hash_map` | `JMX_Library\BSLib\StdextHash.h`, see below |

Checked without finding a difference: invalid parameters of the C library, `scanf`, the order of
static initialisers, every comparator given to `sort` (all are strict weak orderings, equal
elements keep the same order in both), and the places where the order of evaluation of arguments
could matter.

### Hash containers

The current library has no `stdext::hash_map`. `StdextHash.h` provides the same interface over
`std::unordered_map`.
Servers, client and service manager all use this header.

A loop over such a container visits the elements in another order than before. The compiler marked
82 places, all were read one by one.

- **Servers, libraries, service manager (43):** they clean up, send the same message to everybody,
  pick at random or take any of equal elements. None depends on the order.
- **Client (39):**
  - Cleanup, counting, searching for one unique value, recolouring every guild name, or filling a
    sorted map whose keys are unique code names: the order has no effect.
  - The guide of the world map (`CNIFWorldMapGuide::BuildGuideIndexes`) keeps the first entry of
    equal keys, and `FindMapIdByGuideName` returns the first area with a name. The order would
    count if `worldmapguidedata.txt` had such duplicates with different values. The file of the
    1.188 client has none (45 areas, 365 monsters).
  - The large map objects of a region are queued for drawing in hash order
    (`SWorld::RenderVisibleObjects`). The depth buffer decides what is in front. The fog models,
    which do change the models after them, are queued by name and never come from this container.
    Where two transparent large objects of one region overlap, the blending order can differ from
    the original's, which was arbitrary too.
  - Only lists for the eye change their order: the command and waypoint completion of the GM
    console (F1, waypoints), its waypoint list and file, and the window statistics in the debug
    output.

## 64 bits

- A network, file or database structure keeps its size (`BS_WIRE_ASSERT`).
- `SERVER_BODY`, `CERT_SHARD` and `CERT_FARM_CONTENT` hold pointers that the originals send along.
  They keep 4 bytes there (`JMX_Library\BSLib\WirePtr.h`). The same goes for the job pointers that
  travel to another server and back.
- Parameters that carry a pointer are `DWORD_PTR`. Offsets in the game server became named members.
- ODBC lengths are `SQLLEN`. Values bound by the column type keep the size of that type.
- The compiled event scripts come from a 32-bit `luac`; Lua reads them in a 64-bit server too.
- `ServerFrameworkRes.dll` is opened for its resources only, so the 32-bit one works.
- A 32-bit DLL is refused with a line in the log. GlobalManager then runs without billing.
  The default build has `XTRAP_ENABLED=0` and `IBUV_ENABLED=0`, so AgentServer needs no XTrap and
  GatewayServer needs no `ImageTrans.dll`. In a build with `XTRAP_ENABLED=1`, AgentServer runs
  without XTrap when the DLL is missing; in one with `IBUV_ENABLED=1`, GatewayServer does not
  start without `ImageTrans.dll` unless `IBUVEnabled` is `"0"`.
- The client: the originals keep pointers in 32-bit members in about 900 source lines (list box
  data, window parameters, animation events, the keys of the texture and geometry maps). They are
  `DWORD_PTR`/`INT_PTR` now. Members that are read from a file keep 4 bytes, for example the element
  indices of a mesh.
- With `set CL=/w34263 /w34264` before the build the compiler names a virtual function that no longer
  overrides its base because only one of the two was widened.
- The client uses the last D3DX 9 (`toolchain\fetch_d3dx.py`). `D3DX9_43.dll`,
  `D3DCompiler_43.dll` and the `GFXFileManager.dll` of the build go next to it. The pk2 files are those of the original.

### Packets

```bat
build.cmd WIRE_CHECK=1 servers gameserver smc_all launcher replacer gfxfilemanager client
python -I tools\check_packets.py
python -I tools\check_layouts.py
```

`check_packets.py` lists every type that goes into or comes out of a message, a byte stream, a
reference data row or a game file, with its size, and compares the list with
`tests\expected\PacketTypes.txt`. It fails when one differs or when it is a pointer.
`check_layouts.py` reads the PDB files and compares every field of these structures (offset, size and
kind) with `tests\expected\PacketLayouts.txt`. That finds a member that moved while the size stayed the
same. Both lists were written when the 32-bit build still existed and had the same types
and fields. After a change that is meant, `--update` writes them again; the diff shows what changed on
the network. A wrong length in a raw `WriteBytes` is not seen; the farm tests cover that.

## Tests

Without a database (`build.cmd tests gamemath`, also in CI):

| Test | What it shows |
|---|---|
| `tests\StlChecks.cpp` | every failed container check is an exception that can be caught |
| `tests\ThreadDep.cpp` | threads of all kinds start with DEP on |
| `tests\LockFree.cpp` | the message queue and the message pool, used by many threads at once: nothing lost, doubled or out of order |
| `tests\ChunkPool.cpp` | the object pools and the record pools of the tables: every object is made and destroyed once, held by one thread at a time, and comes back |
| `tests\NetBench.cpp` | the network engine under load (`build.cmd netbench`, not part of `tests`): content and order of every message, and rates for comparing two builds |
| `tests\CrtRuntime.cpp` | `printf`, `scanf`, sorting and the C library behave as recorded from VC++ 2005 |
| `tests\GameMath.cpp` | prints parameters, damage and positions (with map data also cells, moves and sight); `tools\compare_math.py` compares two builds |
| `tools\check_packets.py`, `check_layouts.py` | packet and file types and their fields |
| `tools\check_imports.py <folder>` | a NO_UI build imports no window DLL |

With a farm ([INSTALL.md](INSTALL.md) describes the setup):

```bat
python tests\run_servers.py --bin build\bin --run <server folder> --gateway <ip>:15779 --manager <ip>:15880
```

It starts the certification server and the eight servers, puts the farm into service, plays with a
scripted client and stops everything again. `--ui`, `--stop`, `--restart` and `--replace
NAME=<folder>` select window or console mode, the way of stopping, a restart through
MachineManager, and servers from another build. `--play <account>` adds `world_play.py`: items,
monsters, shops, skills and a party. `world_survey.py` tries every item, monster, skill and NPC of
the database.

Use a database of your own for this. The clients need the account `test` and the service manager
account `smc`. The account for `world_play.py` and `world_survey.py` needs `sec_content` 1, the
rights 1 and 28 to 32 of group 1 in `_SecurityDescriptionGroupAssign`, and its address in
`_PrivilegedIP`.

## Results against the 32-bit builds

Before x86 and VC++ 2005 were dropped (December 2026), the 64-bit build was compared with them:

| Subject | Result |
|---|---|
| Packet and file types of servers, service manager, client and launcher | 160 types, no difference; 93 structures, no difference in a field |
| Packets to the client during `world_play.py` | 96 opcodes, none with another size, more than 50 equal byte for byte. The rest differs in object IDs, session keys, random numbers and positions, as between two runs of one build |
| `GameMath`, 1,819,834 lines | 361 integers 1 off, none more; sight and navigation identical |
| Farms of mixed builds (VC++ 2005, x86, x64) | login, world, chat, logout and stop passed in every mix |
| `world_play.py`, `world_survey.py` | the same results |

The 64-bit servers were started and stopped in window and console mode, with `quit`, Ctrl+C, the
closed window, the stop event and a restart through MachineManager. The 64-bit client was used for
login, character selection, world, walking, a dungeon with monsters and the windows for inventory,
character, skills, community, alchemy and quests.

A character that was given skills without skill point costs (38 of the 247 that `world_survey.py`
learns) ends every client when it enters the world: the skill window of the original checks
`pSkill->pSkillData->GetData()->m_nReq_Sp`.

### Launcher and Replacer.exe

The whole way with a patch of eight packed files, against the x64 gateway and download server:
`Replacer.exe` writes version 187 into `Media.pk2` and starts the launcher, the launcher downloads
the files into `Media.pk2` and `Data.pk2`, starts `Replacer.exe`, which writes version 188 and
starts the launcher again. All eight files were in the pk2 files byte for byte.

| Build | Seen |
|---|---|
| x64 | the patch; the options written to `silkcfg.dat`; Start runs the client, which closes the launcher; Exit |

A patch with files outside the pk2 files was not tried.

## Open

- **XTrap and billing.** There is no 64-bit `XTrap4Server.dll` or billing DLL. `ImageTrans.dll` builds
  from the source here only with `IBUV_ENABLED=1` (the default `IBUV_ENABLED=0` and
  `XTRAP_ENABLED=0` build omits XTrap, IBUV and `ImageTrans.dll`), its images were not looked at.
- **Linux.** Nothing was compiled or run there. [LINUX.md](LINUX.md) lists what is missing.
- **Service manager.** It builds. `tests\service_manager.py` talks to the servers in its place; the
  program itself was not clicked through.
- **Load and time.** The longest run was some hours with a handful of clients. Nothing was tested
  with many players or over days.
- **Fortress war, job caravans, guild functions and quests** have no scripted test. Their code was
  compiled and read, not played.
- **Client.** Chat by keyboard, NPCs, fights, skills, teleporting, sound and long sessions were not
  tested in the 64-bit client.
- **Dungeon paths of monsters.** In the Tomb of Qin-Shi the servers assert in
  `CRefBlock::GetPortalPoints`: the cell of a monster that walks home is not in the table of its
  block (cell 541 of 485). It was not compared with the original yet.

## Bugs fixed on the way

Not caused by a compiler, found by these tests:

| ID | Bug |
|---|---|
| NET-012 | keep-alive connects could lock up the network engine for good |
| MM-003 | MachineManager ended a server without giving it the chance to stop |
| GS-1331 | the party of an object that is no player was read |
| GS-3312 | the same for the party of a skill parasite |
| GS-694 | the package item job used the update of another job |
| | the Lua state of the event scripts was closed once per event at the exit |
| | a server that ended before its start was complete crashed |
| | the XTrap functions were called when the DLL was missing |
| | a bound database fetch reserved 4 bytes for each column's indicator, but the row layout spaces them by a `SQLLEN`; on x64 (8-byte `SQLLEN`) loading the reference tables overran the fetch buffer |

## Taking over code written for the 32-bit build

1. Warnings C4302, C4311 and C4312 (a pointer cut to 32 bits) have to stay at zero in the servers.
2. A fixed offset, `*(DWORD*)((BYTE*)p + 0x1C)`, compiles and is wrong. Use the member.
3. `<hash_map>` and `<hash_set>` do not exist any more: `BSLib/StdextHash.h`. Read every new loop over
   such a container, see [Hash containers](#hash-containers).
4. A structure that goes into a message, a file or a database row takes `BS_WIRE_ASSERT`.
5. `build.cmd NO_UI=1 servers gameserver gfxfilemanager`, then
   `python -I tools\check_imports.py build\noui\bin`. New window code in a server shows up here.
6. `check_packets.py` and `check_layouts.py`, then the farm tests.
7. Files that were added or removed: `python tools\gen_ide_projects.py`.
