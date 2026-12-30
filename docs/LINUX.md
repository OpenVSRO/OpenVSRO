# The servers on Linux

The server programs build for x86-64 Linux from the same sources as on Windows. They run as console
programs; there is no window code (`OPENVSRO_NO_UI`, as in a Windows `NO_UI=1` build). The client,
the launcher and the tools are Windows programs.

This is work in progress: see [State](#state).

## Build

GCC 14 or later, Python 3, Ninja and the headers of unixODBC (Debian and Ubuntu: `g++-14 ninja-build
python3 unixodbc-dev`). clang does not work: the servers need `-fnon-call-exceptions`.

```
python3 Platform/Linux/build.py
ninja -f build/linux/build.ninja servers        # build/linux/bin
ninja -f build/linux/build.ninja tests          # builds and runs tests/
python3 Platform/Linux/check_layouts.py         # needs gdb
```

`CXX` chooses the compiler (default `g++-14`). `build.py` takes the source lists from `targets.py`,
so a new source file needs no second entry.

Every release has the programs as `OpenVSRO-Linux-vX.Y.Z.tar.gz`, built on Ubuntu 24.04. They need
Ubuntu 24.04, Debian 13 or later and the packages `unixodbc` and `tdsodbc`. The debug information is
not in them; the call stack of a crash has the names of the functions.

## Run

The configuration and the data are those of Windows: `Server.cfg`, `Data`, `Script` and the rest next
to the program. Differences:

- The programs have no `.exe`, the libraries are `lib<name>.so` next to the program
  (`libGFXFileManager.so`). MachineManager finds the servers under their module names.
- Paths may keep `\` and any case; `BSPath` (`Win32File.cpp`) finds the file.
- Ctrl+C and `SIGTERM` stop a server in order, as `quit` does in its console. A server started without
  a terminal does not read commands.
- `OPENVSRO_CODEPAGE` is the ANSI code page of the texts (default 1252). On Windows it is a setting of
  the system.
- The connection strings (`Server.cfg` and the certification database) name the ODBC driver as
  `/etc/odbcinst.ini` has it. With an entry `[SQL Server]` for FreeTDS (`tdsodbc`) those of Windows
  work as they are:

  ```
  [SQL Server]
  Driver=/usr/lib/x86_64-linux-gnu/odbc/libtdsodbc.so
  ```

  A failed connection prints the text of the driver to the standard error output.

  `Platform/Linux/Odbc.cpp` gives the results of the Windows driver where FreeTDS answers in another
  way. One difference stays: a procedure whose first statement changes no row (without `SET NOCOUNT
  ON`) gives `SQL_NO_DATA` and no return value on Windows, and its return value here.
- `XTRAP_ENABLED` and `IBUV_ENABLED` default to `0` as on Windows: the default build has no
  XTrap integration and no `ImageTrans` / image code, and the login needs no image code.
- An uncaught fault writes `<module>_[time].txt` with the call stack next to the program, instead of a
  minidump. There is no crash report to a server.

## How it works

`Platform/Linux` has the part of the Windows API and of the Microsoft C library the servers use, in
`include/windows.h` and the headers next to it. The sources of the servers do not know about Linux
apart from a few `#ifdef _WIN32`.

| Part | On Linux |
|---|---|
| Sockets of the network engine | Asio, `epoll` |
| Handles, events, semaphores, threads, queues, timers | `Win32.cpp`, `Win32Process.cpp`: mutexes and condition variables. A semaphore with a name takes an abstract Unix socket, for the check that a module runs once |
| Files, folders, `.ini` files, file mappings | `Win32File.cpp` |
| Formatted text, `*_s` functions, code pages | `Crt.cpp`; `iconv` |
| Processes, console, libraries | `Win32Process.cpp` |
| Performance counters | `Win32Pdh.cpp`: `/proc/stat`, `/proc/meminfo` |
| WinINet (web login, billing pages, crest upload) | `Win32Inet.cpp`: HTTP and FTP. No HTTPS |
| Assertions, crash dumps | `BSDebugLinux.cpp`, `CrashDumpLinux.cpp` |

**Types.** `DWORD` and `LONG` have 4 bytes, `wchar_t` has 2 (`-fshort-wchar`). `long` has 8 bytes on
Linux: use `LONG` or `int`. `check_layouts.py` compares every field of the structures that go over the
network or into a file with `tests/expected/PacketLayouts.txt`, which comes from the Windows build.

`rand()` gives 0 to 32767 with the sequence of the Microsoft library, `atoi` and `strtol` stop at the
largest 32-bit number, and each thread has its own `strtok` and `rand` state (`crt_win.h`).

**Faults.** On Windows `catch (...)` also takes an access violation (`/EHa`), and the servers depend on
it: a bad packet ends in the handler of its message and not with the process. On Linux the signal
handler throws the C++ exception (`Fault.cpp`). For that

- the code is compiled with `-fnon-call-exceptions -fasynchronous-unwind-tables`,
- `gen_stl.py` copies the headers of the C++ library without `noexcept`, and with checks of indexes and
  iterators that throw, as `BSLib/Toolset.h` has them on Windows,
- frames of functions that do not expect an exception are passed over (`__wrap___gxx_personality_v0`).

`tests/StlChecks.cpp` has the cases. The one gap: `*end()` of a `std::deque` is not caught.

**What the sources may take for granted.** The Microsoft compiler and library allow more than the
standard does, and the sources use it. `Platform/Linux` and the compiler flags give the same for

- a target that is also a source: `sprintf(sz, "%s,%s", sz, ...)`, `strcpy(sz, sz + 1)`, `memcpy` of
  overlapping memory,
- values written into memory before an object is made in it or after its end (`-fno-lifetime-dse`),
- signed overflow, casts between pointers of any type.

Two things they cannot give, so the sources have to avoid them:

- The members of a derived class start at `sizeof(base)` only when the base does not end with padding.
  The table records depend on it; `SR_IMPLEMENT_RECORD` checks their bases.
- A virtual call through a member goes to the declared class of the member, also when another object
  was made in its place: use `std::launder` (`CRTNavEdge::EdgePart`).

`tests/GameMath.cpp` runs the formulas, positions and navigation meshes of the game server
(`ninja -f build/linux/build.ninja gamemath`); `tools/compare_math.py` compares its output with that of
the Windows build.

**Not the same as on Windows.** `printf` rounds a number halfway between two others to the even one.
A thread cannot be ended from outside (`TerminateThread` fails). Without `CAP_SYS_TIME` the message
that sets the clock of the machine is refused.

## State

| | |
|---|---|
| Build | all nine servers and GFXFileManager; the packet structures are those of Windows |
| BSLib, BSNet | tests pass |
| Run | the nine servers run as a farm; a client logs in, makes a character, walks, talks and uses items (`tests/world_client.py`, part of `tests/world_play.py`) |
| ODBC | unixODBC 2.3.12 and FreeTDS 1.3.17 with the vSRO databases |
| Game rules | `GameMath`: equal to Windows line by line |
| `ImageTrans`, `XTrap4Server` | not built or needed with the default flags (`IBUV_ENABLED=0`, `XTRAP_ENABLED=0`) |

Linux and Windows servers can work in one farm: the packets between them are the same.
