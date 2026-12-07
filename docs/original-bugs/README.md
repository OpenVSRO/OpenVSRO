# Bugs found in the original binaries

The rewrite reproduces the original behaviour, bugs included, so it can replace the original
executables one to one. Every bug found while porting is written down here so it can be fixed
later in a separate pass. In the code each one is marked with `// BUG(<ID>)`.

One file per bug: where it is (module, address, rewrite file), what the original does, what
that causes, and a suggested fix. Severity is a rough guess: **crash** (can take the process
down), **wrong** (wrong result or lost data), **minor** (cosmetic, leak, dead code).

| ID | Area | Severity | Summary |
|---|---|---|---|
| [BSLIB-001](BSLIB-001.md) | BSLib debug | minor | Symbol search path: environment variables used only when `_dupenv_s` fails; path never used |
| [BSLIB-002](BSLIB-002.md) | BSLib debug | minor | Stack frame text prints the decorated name; the undecorated one is thrown away |
| [BSLIB-003](BSLIB-003.md) | BSLib debug | minor | Call stack in the assert dialog is cut at 520 characters although the buffer holds 4096 |
| [BSLIB-004](BSLIB-004.md) | BSLib debug | minor | Minidump: `CreateFileA` failure is not checked; dump names can collide |
| [BSLIB-005](BSLIB-005.md) | BSLib debug | minor | dbghelp.dll is reloaded on every assert after a failed load; freed handle kept |
| [BSLIB-006](BSLIB-006.md) | BSLib debug | wrong | Assert dialog silently breaks into the debugger when the message is longer than 1023 characters |
| [BSNET-001](BSNET-001.md) | CMsg | wrong | String writes clamp without the 2-byte length prefix and throw instead of truncating |
| [BSNET-002](BSNET-002.md) | CMsg | crash | Reading past the end of a received packet crashes the process on purpose |
| [BSNET-003](BSNET-003.md) | CMsg | wrong | String reads in pop-back mode return without reading and leave the output unchanged |
| [BSNET-004](BSNET-004.md) | CMsg | minor | Constructor copies an uninitialised pointer into the WSABUF (overwritten right after) |
| [CL-001](CL-001.md) | sro_client LogViewer | minor | Saved log lines are cut at 49 characters (EM_GETLINE size word written as the text "1") |
| [CL-002](CL-002.md) | sro_client LogViewer | crash | Closing a log window reads the viewer after its own WM_DESTROY handler deleted it |
| [CL-003](CL-003.md) | sro_client LogViewer | crash | CloseAll advances the map iterator of the entry the close just erased |
| [CL-004](CL-004.md) | sro_client text parser | minor | Wide sign test looks at the low byte only |
| [CL-005](CL-005.md) | sro_client text parser | wrong | ReadDouble exponent and validity flag handling |
| [CL-006](CL-006.md) | sro_client string conversion | crash | Wide to ANSI conversion of an unconvertible string |
| [CL-007](CL-007.md) | sro_client CTga | minor | Loading into a filled image leaks the old pixels |
| [CL-008](CL-008.md) | sro_client CTga | wrong | TGA row order bit and run-length packets crossing a row |
| [CL-009](CL-009.md) | sro_client CTga | wrong | Save writes 4 * width bytes per row whatever the bit depth |
| [CL-010](CL-010.md) | sro_client CLDibMem | minor | Create leaks the window DC on its failure paths |
| [CL-011](CL-011.md) | sro_client CLDibMem | crash | FadeOut with 0 steps divides by zero |
| [CL-012](CL-012.md) | sro_client CLDibMem | minor | The destructor clears the handles before releasing them |
| [CL-013](CL-013.md) | sro_client CArrayList | crash | Remove has no range check |
| [CL-014](CL-014.md) | sro_client CItemReuseDelayManager | minor | The delay rate divides by a zero total time |
| [CL-015](CL-015.md) | sro_client CActionWndData / CGameGuideData | reclassified | Original record assignments were misread as erased temporaries; reconstruction corrections restore them |
| [CL-0930](CL-0930.md) | sro_client CLDDRAW | minor | ReleaseDirectDraw clears the DirectDraw pointer before releasing it (leak; unreachable) |
| [CL-0931](CL-0931.md) | sro_client CLDDRAW | minor | Lock passes sizeof(DDSURFACEDESC) as the DDSURFACEDESC2 size (lock fails; unreachable) |
| [CL-0960](CL-0960.md) | sro_client CMsgStreamBuffer | crash | Data constructor accepts a negative size; copy mode turns it into a huge `memcpy` |
| [CL-0961](CL-0961.md) | sro_client CMsgStreamBuffer | minor | Data constructor leaves no trailing node on an exact 4096 multiple, unlike WriteBytes |
| [CL-0962](CL-0962.md) | sro_client CMsgStreamBuffer | minor | Destructor frees the chain but leaves `m_pHead` dangling |
| [CL-0963](CL-0963.md) | sro_client CMsgStreamBuffer | wrong | ReadBytes signed bound check is bypassed by a negative size or overflow |
| [CL-0964](CL-0964.md) | sro_client CMsgStreamBuffer | minor | WriteBytes ignores a negative size silently and never bounds W |
| [CL-0965](CL-0965.md) | sro_client CMsgStreamBuffer | minor | WriteBytes allocates a spare empty node when a write fills exactly 4096 bytes |
| [CL-0966](CL-0966.md) | sro_client CMsgStreamBuffer | wrong | DumpContents restores the read offset but leaves the current node stale |
| [CL-0967](CL-0967.md) | sro_client CClientMsg | minor | ReleaseMessageStream returns an uninitialized value for a null stream |
| [CL-0968](CL-0968.md) | sro_client CClientMsg | minor | Destructor drains the receive list only; streams left in the send list leak |
| [DB-001](DB-001.md) | Database | wrong | Pool connections are freed without `SQLDisconnect`; connections leak |
| [DB-002](DB-002.md) | Database | crash | `Execute` frees an uninitialised statement handle when no connection is free |
| [DB-003](DB-003.md) | Database | crash | SQL diagnostics and query text are used as printf formats |
| [DB-004](DB-004.md) | Database | minor | SQLSTATE and message compared uninitialised when there is no diagnostic record |
| [DB-005](DB-005.md) | Database | wrong | Delete by key executes only the WHERE clause |
| [DB-006](DB-006.md) | Database | wrong | An unknown parameter type returns success without executing |
| [DB-007](DB-007.md) | Database | crash | The `SQLMoreResults` loop never ends on an error |
| [DB-008](DB-008.md) | Database | minor | `DescribeColumns` leaks the statement for a table without columns |
| [DB-009](DB-009.md) | Database | minor | GetData fetch leaks the record on a failed `SQLGetData` |
| [DB-010](DB-010.md) | Database | crash | Columns without a format text crash the describe step (`strlen(NULL)`) |
| [DB-011](DB-011.md) | Database | minor | Trailing blanks trimmed past the end of a truncated value |
| [DB-012](DB-012.md) | Database | crash | Bound fetch loops never end on a fetch error |
| [DL-001](DL-001.md) | DownloadServer | minor | An empty patch relay names its directory from uninitialised bytes |
| [DL-002](DL-002.md) | DownloadServer | wrong | `USER_LIMIT` counts every engine session, server connections included |
| [FM-001](FM-001.md) | FarmManager (2007 framework) | wrong | A refused second cord session is still treated as established; patch data dropped and handshake replies sent to the closed session |
| [FM-002](FM-002.md) | FarmManager (2007 framework) | wrong | Without a cord, the 0x6005 query lists every body the server cannot reach |
| [FILE-001](FILE-001.md) | Files | wrong | `CFileMem::Open` allocates a new buffer on every open; the old one leaks |
| [FILE-002](FILE-002.md) | Files | wrong | `CFileMM` opens for reading with `OPEN_ALWAYS`: missing files are created empty; error paths leak handles |
| [FILE-003](FILE-003.md) | Files | minor | `IFile::Read` logs the 4090-byte block limit instead of the requested size |
| [FILE-004](FILE-004.md) | Files | minor | Lower-casing reads past a string that ends with a DBCS lead byte |
| [FILE-005](FILE-005.md) | Files | wrong | Cache purge subtracts files that were never counted, so cache usage is under-reported |
| [FWAPP-001](FWAPP-001.md) | Server app | wrong | Message handler table is one entry short; the last handler overwrites the timer handle |
| [FWAPP-002](FWAPP-002.md) | Server app | minor | Crash-dump error file name misses the `\` after the module directory |
| [FWAPP-003](FWAPP-003.md) | Server app | wrong | Private-address test compares bit subsets instead of prefixes |
| [FWAPP-004](FWAPP-004.md) | Server app | crash | Overlap job pools and the ID pool are used from several threads without a lock |
| [FWAPP-005](FWAPP-005.md) | Server app | crash | A lost session walks the overlap job map without its lock |
| [FWAPP-006](FWAPP-006.md) | Server app | minor | A 0x6009 message leaks when the target queue refuses it |
| [FWAPP-007](FWAPP-007.md) | Server app | minor | A massive relay leaves its job registered when the copy fails |
| [FWAPP-008](FWAPP-008.md) | Server app | crash | The lost-session log indexes the error name table without bounds |
| [FWAPP-009](FWAPP-009.md) | Server app | crash | The body-state observer keeps pointing to the deleted trigger |
| [FWAPP-010](FWAPP-010.md) | Server app | crash | The frame window pointer dangles when the window cannot be created |
| [FWAPP-011](FWAPP-011.md) | Server app | wrong | The patch-file directory is formatted but never appended |
| [FWAPP-012](FWAPP-012.md) | Server app | crash | The file-transfer error log passes a `std::string` object for `%s` |
| [FWAPP-013](FWAPP-013.md) | Server app | crash | The service name is copied with a 256-character limit into 64 bytes |
| [FWAPP-014](FWAPP-014.md) | Server app | minor | A second instance writes its startup error file to the drive root |
| [FWAPP-015](FWAPP-015.md) | Server app | wrong | The quit request never reaches the console and service loops |
| [FWAPP-016](FWAPP-016.md) | Server app | minor | Service uninstall leaks handles and always reports failure |
| [FWDATA-001](FWDATA-001.md) | Server data | minor | The second route map is freed only when it is already empty |
| [FWDATA-002](FWDATA-002.md) | Server data | minor | Status broadcasts go to session 0 for notify bodies that are not connected |
| [FWDATA-003](FWDATA-003.md) | Server data | minor | A duplicate privileged-IP group leaks its address set |
| [FWUI-001](FWUI-001.md) | Monitor GUI | none | Withdrawn: the popup menus do pass `TPM_RETURNCMD` (0x100); not a bug |
| [FWUI-002](FWUI-002.md) | Monitor GUI | crash | The monitor view is deleted while its window still exists (use after free at shutdown) |
| [FWUI-003](FWUI-003.md) | Monitor GUI | crash | Graph names copied with a 256-character limit into a 64-byte field |
| [FWUI-004](FWUI-004.md) | Monitor GUI | minor | Architecture view icons are freed with `DeleteObject`; overlay handle not cleared |
| [FWUI-005](FWUI-005.md) | Monitor GUI | crash | Cord status and body state index tables without a range check |
| [FWUI-006](FWUI-006.md) | Monitor GUI | wrong | Rebuilding the architecture view keeps old entries and duplicates children |
| [FWUI-007](FWUI-007.md) | Monitor GUI | minor | Colour codes below '0' read before the colour table |
| [FWUI-008](FWUI-008.md) | Monitor GUI | minor | The PERFMON log line is formatted into itself and starts with ", " |
| [FWUI-009](FWUI-009.md) | Monitor GUI | crash | Counters of type 0 have no type name; the legend calls strlen(NULL) |
| [FWUI-010](FWUI-010.md) | Monitor GUI | crash | Queued dialog texts are freed but stay in the list (double free) |
| [FWUTIL-001](FWUTIL-001.md) | Server config | crash | Server.cfg certification addresses copied with a 256-character limit into 16-byte fields |
| [FWUTIL-002](FWUTIL-002.md) | Server config | crash | Server.cfg tokenizer copies tokens into a 1 KB stack buffer without a size limit |
| [FWUTIL-003](FWUTIL-003.md) | Server config | minor | The Server.cfg text buffer is never freed |
| [FWUTIL-004](FWUTIL-004.md) | Monitor | wrong | Net engine counters are registered with a sample limit of 0, so their graphs stay empty |
| [FWUTIL-005](FWUTIL-005.md) | Monitor | minor | The monitor thread handle is never closed; a stale stop event is kept |
| [FWUTIL-006](FWUTIL-006.md) | Date/time | crash | `CDateTime` getters dereference NULL when `localtime` rejects the time |
| [FWUTIL-007](FWUTIL-007.md) | Date/time | wrong | Local smalldatetime ignores daylight saving time |
| [GFX-001](GFX-001.md) | GFXFileManager | crash | `InitExePath` copies the whole command line into a MAX_PATH buffer; long command lines crash the host |
| [GFX-002](GFX-002.md) | GFXFileManager | crash | A full shared container table leaves `m_pInfo` NULL; the first file open writes through it |
| [GFX-003](GFX-003.md) | GFXFileManager | minor | The shared open-file counter drifts (`OpenFindData` does not count; slots are not reset) |
| [GFX-004](GFX-004.md) | GFXFileManager | wrong | `OpenFindData` leaves an uninitialised open-file entry behind when it refuses a record |
| [GFX-005](GFX-005.md) | GFXFileManager | minor | `OpenFile` reports an unknown access mode as a missing folder |
| [GFX-006](GFX-006.md) | GFXFileManager | crash | `GetFileName` picks the name by the current lock state; garbage or freed name pointer |
| [GFX-007](GFX-007.md) | GFXFileManager | minor | The page cache holds one page more than its limit |
| [GFX-008](GFX-008.md) | GFXFileManager | wrong | Plain file system find: a name of 91+ characters overwrites the attributes, times and size |
| [GFX-009](GFX-009.md) | GFXFileManager | minor | `ImportFile` leaks the source file handle when the target exists and overwrite is off |
| [GFX-010](GFX-010.md) | GFXFileManager | wrong | Import/ExportDirectory with overwrite copy into `<name>\<name>` when the directory exists |
| [GFX-011](GFX-011.md) | GFXFileManager | minor | The file dialog shows files below 25 bytes as 0 KB |
| [GFX-012](GFX-012.md) | GFXFileManager | minor | RemoveDirectory and SetCurrentDirectory error texts state the opposite of the failed check |
| [GFX-013](GFX-013.md) | GFXFileManager | minor | A `MakeDirectoryPath` error text is cut short |
| [GW-001](GW-001.md) | Gateway | crash | Unknown shard ID in 0x6105 writes through a NULL pointer (any handshaked client) |
| [GW-002](GW-002.md) | Gateway | wrong | One shard without an AgentServer ends the shard map build |
| [GW-003](GW-003.md) | Gateway | crash | Failed `_PrivilegedIP` load frees the module version lists twice |
| [GW-004](GW-004.md) | Gateway | security | Account database connection string, password included, written to the log |
| [GW-005](GW-005.md) | Gateway | security | Quote filter of the login strings tests the wrong byte; quotes reach the certification SQL |
| [GW-006](GW-006.md) | Gateway | minor | Notice count of 0xA104 wraps at 256 |
| [GWCERT-001](GWCERT-001.md) | Gateway cert | crash | Handler table entries for divisions 0 and 27 are invalid; logins there crash the certifier thread |
| [GWCERT-002](GWCERT-002.md) | Gateway cert | wrong | Certification records leak on failed logins and failed relays |
| [GWCERT-003](GWCERT-003.md) | Gateway cert | security | Captcha codes come from a never-seeded `rand()`; the sequence repeats after every start |
| [GWCERT-004](GWCERT-004.md) | Gateway cert | minor | The reserve captcha images of the start-up are never made |
| [GWCERT-005](GWCERT-005.md) | Gateway cert | security | Yahoo certification logs passwords in clear text |
| [GWCERT-006](GWCERT-006.md) | Gateway cert | crash | Yahoo login check reads up to 1024 bytes into a 256-byte buffer |
| [GWCERT-007](GWCERT-007.md) | Gateway cert | hang | A privileged address range ending at 255.255.255.255 loops forever |
| [GWCERT-008](GWCERT-008.md) | Gateway cert | wrong | Yahoo age check takes its last field from the wrong string |
| [GWCERT-009](GWCERT-009.md) | Gateway cert | wrong | Joymax login-fail notice repeats the login request when parsing fails |
| [GWCERT-010](GWCERT-010.md) | Gateway cert | minor | Captcha image record lost when drawing fails |
| [GWCERT-011](GWCERT-011.md) | Gateway cert | wrong | Captcha failure counts per address never reset |
| [GWCERT-012](GWCERT-012.md) | Gateway cert | minor | Handlers read the result row when the query returned none |
| [GWCERT-013](GWCERT-013.md) | Gateway cert | security | `_CertifyUser_SU` puts the unfiltered password into the SQL text (SQL injection) |
| [MM-001](MM-001.md) | MachineManager | wrong | `PdhCloseQuery` gets the address of the query handle; the query is never closed |
| [MM-002](MM-002.md) | MachineManager | minor | 0x6301 never closes the process and thread handles of a started module |
| [MM-003](MM-003.md) | MachineManager | wrong | WM_CLOSE to a windowless module goes to MachineManager's own queue; the module is always killed after the timeout |
| [MM-004](MM-004.md) | MachineManager | wrong | Windowless modules are found by exe-name prefix; a stop can terminate an unrelated program |
| [NET-001](NET-001.md) | NetEngine | minor | `Initialize` starts Winsock with the previous parameter block's version |
| [NET-002](NET-002.md) | NetEngine | minor | `GetStatistics` reports the accepted-socket pool for the connect pool too |
| [NET-003](NET-003.md) | NetEngine | wrong | `Connect` and `AddKeepAliveTarget` resolve the bind address but never use it |
| [NET-004](NET-004.md) | NetEngine | minor | MAC address lookup allocates 640 times the needed buffer |
| [NET-005](NET-005.md) | NetEngine | crash | Logging crashes when there is no engine (before construction or after `Shutdown`) |
| [NET-006](NET-006.md) | NetEngine | minor | A session event that cannot be queued is never released |
| [NET-007](NET-007.md) | NetEngine | wrong | A session whose socket cannot be attached stays registered after its connect event |
| [NET-008](NET-008.md) | NetEngine | wrong | A file transfer offset only moves the byte counter, not the file position |
| [NET-009](NET-009.md) | NetEngine | minor | `CreateNewSession` leaks the session when no ID is left |
| [NET-010](NET-010.md) | NetEngine | crash | `DumpMsgPool` walks the in-use set without the pool lock |
| [NET-011](NET-011.md) | NetEngine | wrong | Accepted sessions are announced before the peer address is stored |
| [NET-012](NET-012.md) | NetEngine | minor | Keep-alive reconnects block with the lock held, stalling session closes |
| [NET-013](NET-013.md) | NetEngine | minor | A second disconnect overwrites the close reason and posts another `TransmitFile` |
| [PROACT-001](PROACT-001.md) | Proactor | crash | A failed completion of a pooled message is released twice |
| [PROACT-002](PROACT-002.md) | Proactor | crash | Event proactor leaves NULL handles in its wait array; the worker exits |
| [PROACT-003](PROACT-003.md) | Proactor | minor | Failed stop packets are never detected |
| [PROACT-004](PROACT-004.md) | Proactor | crash | `Proactor_Create` initializes the created job without a NULL check |
| [PROACT-005](PROACT-005.md) | Proactor | wrong | Stopping the overlapped peer process does not drain its send queue; messages leak |
| [SEC-001](SEC-001.md) | Security | wrong | Blowfish encryption does not pad buffers shorter than 7 bytes and reads 8 source bytes |
| [SEC-002](SEC-002.md) | Security | crash | Random prime search can divide by zero or return 1 for small start values |
| [THREAD-001](THREAD-001.md) | Threads | crash | Thread start thunk runs from heap memory; faults when DEP is enforced |
| [THREAD-002](THREAD-002.md) | Threads | crash | `CThreadControl::Stop` uses the job pointer without a NULL check |
| [THREAD-003](THREAD-003.md) | Threads | crash | Random ideal-processor choice can divide by zero or pick invalid CPUs |
| [THREAD-004](THREAD-004.md) | Threads | minor | Stopped thread controls stay in the manager's map until shutdown |
| [THREAD-005](THREAD-005.md) | Threads | crash | Task destructor clears its thread manager first, so worker threads are never stopped |
| [THREAD-006](THREAD-006.md) | Threads | crash | Task queue stopped without a NULL check |
| [SOCK-001](SOCK-001.md) | Sockets | crash | mswsock.dll is freed after `AcceptEx`/`TransmitFile` pointers are taken from it |
| [SOCK-002](SOCK-002.md) | Sockets | wrong | Socket buffer size helper halves the size after every success |
| [SOCK-003](SOCK-003.md) | Sockets | wrong | A message rejected by the send queue limit is never released |
| [SOCK-004](SOCK-004.md) | Sockets | minor | A failed `TransmitFile` disconnect is never detected |
| [SOCK-005](SOCK-005.md) | Sockets | crash | A datagram without a message task is released twice (unreachable today) |
| [SOCK-006](SOCK-006.md) | Sockets | minor | UDP ping packets carry four uninitialised stack bytes |
| [SOCK-007](SOCK-007.md) | Sockets | crash | A UDP ping host name that does not resolve crashes the process |
| [SOCK-008](SOCK-008.md) | Sockets | minor | UDP ping receive errors are only reported when formatting fails |
| [SOCK-009](SOCK-009.md) | Sockets | wrong | Removing a UDP ping target is inverted |
| [SOCK-010](SOCK-010.md) | Sockets | wrong | The handshake state byte is never initialised |
| [SRVFW-001](SRVFW-001.md) | ServerFramework | crash | Crash-dump fallback writes its .txt only when `fopen_s` fails, through an invalid `FILE*` |
| [SRVFW-002](SRVFW-002.md) | CMassiveMsg | wrong | Reads and writes cross at most one part boundary and throw for anything larger |
| [SRVFW-003](SRVFW-003.md) | CMassiveMsg | minor | Peeking the inner opcode leaves the read cursor one byte further on two paths |
| [AS-001](AS-001.md) | AgentServer | crash | A refused complete massive message is freed twice (Dispatch and OnMsg_600D) |
| [AS-002](AS-002.md) | AgentServer | wrong | A session ID 0 stops the 0x220A multi-session relay |
| [AS-003](AS-003.md) | AgentServer | minor | 0x2209 counts the bytes of an already released message |
| [AS-004](AS-004.md) | AgentServer | crash | XTrap_S_SetActiveCode is called without being checked after the DLL load |
| [AS-005](AS-005.md) | AgentServer | minor | 0x6103 compares the token with an unset address when the peer address is unknown |
| [AS-006](AS-006.md) | AgentServer | crash | A forwarded client packet is released twice |
| [SM-001](SM-001.md) | SR_ShardManager DB records | crash | A full stream record buffer ends the process with an empty rethrow |
| [SM-002](SM-002.md) | SR_ShardManager DB records | minor | A blank CHAR column is stored as one blank instead of an empty string |
| [SM-003](SM-003.md) | SR_ShardManager DB records | minor | COS owner changes are never marked for the database update |
| [SM-004](SM-004.md) | SR_ShardManager DB records | minor | Resetting a server event reward does not mark RewardID for the update |
| [SM-005](SM-005.md) | SR_ShardManager DB records | crash | An item with more than 12 magic parameters overruns the parameter array |
| [SM-006](SM-006.md) | SR_ShardManager reference data | crash | Reading past the end of a reference data row |
| [SM-007](SM-007.md) | SR_ShardManager reference data | minor | A reference row with a duplicate key leaks |
| [SM-008](SM-008.md) | SR_ShardManager reference data | minor | A reference row out of service leaks |
| [SM-009](SM-009.md) | SR_ShardManager reference data | minor | Siege rows out of service are loaded |
| [SM-010](SM-010.md) | SR_ShardManager reference data | minor | Every _RefGameWorldNPC row leaks |
| [SM-011](SM-011.md) | SR_ShardManager reference data | major | A _RefRentItem row out of service stops the build |
| [SM-012](SM-012.md) | SR_ShardManager reference data | minor | A _RefMagicOptAssign Race of 4 or more writes past the assign tables |
| [SM-013](SM-013.md) | SR_ShardManager reference data | minor | The "can't find MagicOptGroup" message passes a std::string to %s |
| [SM-020](SM-020.md) | SR_ShardManager reference data | minor | The silk price check of the package items never fails |
| [SM-021](SM-021.md) | SR_ShardManager reference data | minor | Every _RefPricePolicyOfItem row leaks |
| [SM-022](SM-022.md) | SR_ShardManager reference data | minor | The shop goods are never freed |
| [SM-030](SM-030.md) | SR_ShardManager reference data | minor | A rejected _RefDropItemGroup row is kept in group 0 |
| [SM-031](SM-031.md) | SR_ShardManager reference data | major | A _RefMonster_AssignedItemRndDrop row out of service fails the reference build |
| [SM-032](SM-032.md) | SR_ShardManager reference data | minor | A drop item of a country above 3 is added past the drop class tables |
| [SM-033](SM-033.md) | SR_ShardManager reference data | wrong | A customizing drop of group 16 is written over the monster's Except columns |
| [SM-040](SM-040.md) | SR_ShardManager reference data | minor | A _RefObjCommon row with a duplicate ID leaks its object |
| [SM-041](SM-041.md) | SR_ShardManager reference data | none | Withdrawn: a missing object item row returns 0 after the assert; not a bug |
| [SM-042](SM-042.md) | SR_ShardManager reference data | minor | A structure is added to its region twice |
| [SM-050](SM-050.md) | SR_ShardManager reference data | major | A teleport link with an unknown owner teleport crashes the start-up |
| [SM-051](SM-051.md) | SR_ShardManager reference data | minor | A teleport link out of service leaks |
| [SM-052](SM-052.md) | SR_ShardManager reference data | minor | A fortress area without its region is reported as an unknown fortress |
| [SM-060](SM-060.md) | SR_ShardManager reference data | minor | A nest of an unknown hive crashes the reference data build |
| [SM-061](SM-061.md) | SR_ShardManager reference data | minor | The ranking table rows are never freed |
| [SM-070](SM-070.md) | SR_ShardManager reference data | minor | The "already has this index" line of the collection book has three %s and two arguments |
| [SM-071](SM-071.md) | SR_ShardManager reference data | major | A gacha free parameter with '<' but no '>' never finishes parsing |
| [SM-072](SM-072.md) | SR_ShardManager reference data | minor | A gacha item set row with an unknown object crashes the reader |
| [SM-080](SM-080.md) | SR_ShardManager reference data | minor | A LOSE gacha set whose rows cannot share the remainder hangs the build |
| [SM-081](SM-081.md) | SR_ShardManager reference data | minor | A gacha item set without gacha code crashes the win / lose table |
| [SM-082](SM-082.md) | SR_ShardManager reference data | minor | An unknown data stream tag of an item crashes the item reader |
| [SM-083](SM-083.md) | SR_ShardManager shard DB | minor | The mixed-case table names of the SQL keyword check never match |
| [SM-084](SM-084.md) | SR_ShardManager shard DB | minor | A failed reference table load leaves a dangling table pointer in the reference data |
| [SM-100](SM-100.md) | SR_ShardManager climate | minor | A second climate row with the same ID leaks its CClimate |
| [SM-101](SM-101.md) | SR_ShardManager climate | minor | Rain and snow amounts wrap instead of being held at 255 |
| [SM-102](SM-102.md) | SR_ShardManager game worlds | minor | A reused game world layer keeps the old create parameter list |
| [SM-103](SM-103.md) | SR_ShardManager game worlds | minor | Instance worlds with WorldMaxCount 0 cannot open a layer |
| [SM-104](SM-104.md) | SR_ShardManager game worlds | minor | "Already Closed World" logs the packed world and layer as the world ID |
| [SM-110](SM-110.md) | SR_ShardManager association reputation | minor | The association records are never given back |
| [SM-111](SM-111.md) | SR_ShardManager association reputation | minor | Unknown temple codes count as Anubis |
| [SM-112](SM-112.md) | SR_ShardManager association reputation | minor | A Haroeris draw has no winner |
| [SM-113](SM-113.md) | SR_ShardManager log jobs | minor | The log functions keep the job on their early failures |
| [SM-114](SM-114.md) | SR_ShardManager guild siege authority | minor | The missing member check of the siege authority never fires |
| [SM-131](SM-131.md) | SR_ShardManager schedules | minor | A service-start event without a group crashes before the NULL check |
| [SM-132](SM-132.md) | SR_ShardManager schedules | minor | DeleteInstance destroys the running job copy as IScheduleJob |
| [SM-133](SM-133.md) | SR_ShardManager schedules | minor | The "WorkingStateWhenServiceStart is not exist" log passes the string object for %s |
| [SM-134](SM-134.md) | SR_ShardManager temple gates | cosmetic | The Anubis and Isis temple opening is logged as "Anubis And Neith" |
| [SM-135](SM-135.md) | SR_ShardManager server events | minor | Completion and reward message leaks on the error returns |
| [SM-136](SM-136.md) | SR_ShardManager server events | cosmetic | The remaining reward time update logs a failed delete |
| [SM-137](SM-137.md) | SR_ShardManager server events | minor | The delayed job heap is ordered by the delay, not by the due time |
| [SM-138](SM-138.md) | SR_ShardManager server events | major | A failed load frees records that loaded events already hold |
| [SM-139](SM-139.md) | SR_ShardManager server events | major | A recycled CServerEvent cannot be attached again |
| [SM-140](SM-140.md) | SR_ShardManager server events | minor | The record is used after it went back to its table |
| [SM-141](SM-141.md) | SR_ShardManager server events | minor | A missing event is handed to the end log as NULL |
| [SM-142](SM-142.md) | SR_ShardManager server events | minor | DeleteServerEvent loses the event on its late failures |
| [SM-143](SM-143.md) | SR_ShardManager server events | minor | AllocNewServerEventReward leaks on its failures |
| [SM-144](SM-144.md) | SR_ShardManager server events | minor | SyncData leaves the stream writer bound on its early returns |
| [SM-145](SM-145.md) | SR_ShardManager schedules | minor | The running copy of a schedule job is never freed |
| [SM-160](SM-160.md) | SR_ShardManager siege fortress | minor | Siege fortress relay broadcasts the received message and leaks the relay |
| [SM-161](SM-161.md) | SR_ShardManager flag world | minor | Flag world level request keeps the JID of a participant who went offline |
| [SM-162](SM-162.md) | SR_ShardManager battle arena | major | Battle arena check answer is not range checked |
| [SM-163](SM-163.md) | SR_ShardManager battle arena | minor | Party arena layer opened before the party members are looked up |
| [SM-164](SM-164.md) | SR_ShardManager battle arena | minor | Random arena team keeps the level of the removed member |
| [SM-165](SM-165.md) | SR_ShardManager battle arena | minor | Party and guild level lists are not cleared before the team building |
| [SM-166](SM-166.md) | SR_ShardManager battle arena | crash | Job arena team without members divides by zero |
| [SM-200](SM-200.md) | SR_ShardManager guilds | minor | A guild level-up whose master is offline is answered as a failure |
| [SM-201](SM-201.md) | SR_ShardManager guilds | minor | The failed hostile-guild withdrawal is logged with a missing argument |
| [SM-202](SM-202.md) | SR_ShardManager guilds | minor | The GP history clean-up result of a guild load is never checked |
| [SM-203](SM-203.md) | SR_ShardManager guilds | major | A guild war start that fails is answered as success or not at all |
| [SM-240](SM-240.md) | SR_ShardManager messenger | minor | `_Friend_Remove` error codes are never recognised |
| [SM-241](SM-241.md) | SR_ShardManager party matching | minor | The master's party matching notice names the requester |
| [SM-242](SM-242.md) | SR_ShardManager party matching | minor | A failed accepted party matching join keeps the entry locked |
| [SM-243](SM-243.md) | SR_ShardManager party matching | major | Party matching answer crashes when both users are gone |
| [SM-270](SM-270.md) | SR_ShardManager party matching | minor | Party matching requests trust the user's party ID |
| [SM-271](SM-271.md) | SR_ShardManager party matching | minor | A party matching entry that fails to write leaves bytes in the list page |
| [SM-272](SM-272.md) | SR_ShardManager party matching | minor | Party matching list rebuild leaks a page message |
| [SM-273](SM-273.md) | SR_ShardManager training camps | minor | A failed accepted mentor application keeps the recruit entry locked |
| [SM-274](SM-274.md) | SR_ShardManager training camps | minor | Recruit list rebuild leaks a page message |
| [SM-275](SM-275.md) | SR_ShardManager training camps | minor | Training camp honor points are cut to one byte |
| [SM-276](SM-276.md) | SR_ShardManager training camps | minor | A failed camp disband removes the members from the character map |
| [SM-277](SM-277.md) | SR_ShardManager votes | major | A reused vote keeps the tally of the previous vote |
| [SM-300](SM-300.md) | SR_ShardManager admin queries | minor | The association reputation statement is used as a format string |
| [SM-301](SM-301.md) | SR_ShardManager admin queries | withdrawn | A character data request with an unknown mode calls through a NULL editor (withdrawn: the original catches it) |
| [SM-302](SM-302.md) | SR_ShardManager shard maintainer | minor | A failed revive statement is reported as a restored character |
| [SM-303](SM-303.md) | SR_ShardManager shard maintainer | none | Withdrawn: the delete buckets are searched with find (0x49E1A0); not a bug |
| [SM-304](SM-304.md) | SR_ShardManager one-by-one processor | major | The job timeout check steps from an erased map node |
| [SM-305](SM-305.md) | SR_ShardManager one-by-one processor | minor | Silk history queries leak their message in the group 3 divisions |
| [SM-306](SM-306.md) | SR_ShardManager one-by-one processor | minor | A repeated silk history key leaks its request data |
| [SM-307](SM-307.md) | SR_ShardManager admin queries | minor | The statement jobs use their statement as a format string |
| [SM-308](SM-308.md) | SR_ShardManager admin queries | major | Statement jobs put console strings into SQL unchecked |
| [SM-309](SM-309.md) | SR_ShardManager admin queries | minor | Record lists freed through the wrong table |
| [SM-310](SM-310.md) | SR_ShardManager admin queries | minor | The character information query leaks its records |
| [SM-311](SM-311.md) | SR_ShardManager admin queries | crash | Skill page reads the reference row of an unknown skill or mastery (find result end) through NULL |
| [SM-312](SM-312.md) | SR_ShardManager admin queries | minor | The unknown server event type log misses an argument |
| [SM-313](SM-313.md) | SR_ShardManager admin queries | minor | The log query jobs leak the selected records |
| [SM-314](SM-314.md) | SR_ShardManager admin queries | major | Standard shard schedules copy their parameter text with a 256-byte limit |
| [SM-315](SM-315.md) | SR_ShardManager admin queries | minor | Log job descriptions grow with every reuse of the job object |
| [SM-316](SM-316.md) | SR_ShardManager admin queries | minor | The siege data answer counts requests it does not write |
| [SM-317](SM-317.md) | SR_ShardManager admin queries | minor | The rent information query leaks its records |
| [SM-318](SM-318.md) | SR_ShardManager admin queries | minor | A cut SMC log statement of the character data editor is still executed |
| [SM-340](SM-340.md) | SR_ShardManager admin queries | major | A timed job edit with an unknown operation runs an uninitialised statement |
| [SM-341](SM-341.md) | SR_ShardManager admin queries | major | Item edits put unchecked names from the item row into the statement |
| [SM-350](SM-350.md) | SR_ShardManager admin queries | minor | Some magic options replace the item description built so far |
| [SM-351](SM-351.md) | SR_ShardManager admin queries | minor | The guild and training camp queries leak their records |
| [SM-352](SM-352.md) | SR_ShardManager admin queries | minor | The pet query leaks records when an item query fails |
| [SM-353](SM-353.md) | SR_ShardManager admin queries | minor | LoadPetItem frees the pet list through a NULL table |
| [SM-400](SM-400.md) | SR_ShardManager main process | minor | The main loop's exception filter writes a dump only for repeated faults |
| [SM-401](SM-401.md) | SR_ShardManager main process | minor | A broken enter sequence is disconnected but still processed |
| [SM-402](SM-402.md) | SR_ShardManager main process | minor | A character name that is not available leaks the create data |
| [SM-403](SM-403.md) | SR_ShardManager main process | minor | A failed character create is acknowledged twice |
| [SM-404](SM-404.md) | SR_ShardManager main process | major | The notice chat relay releases the broadcast message twice |
| [SM-405](SM-405.md) | SR_ShardManager party | major | The party manager releases its broadcast messages twice |
| [SM-430](SM-430.md) | SR_ShardManager main process | major | The suspected user answer is released twice |
| [SM-431](SM-431.md) | SR_ShardManager main process | major | Three handlers release the request they were given |
| [SM-432](SM-432.md) | SR_ShardManager main process | minor | The 0x4004 failure answer dereferences the missing self body |
| [SM-433](SM-433.md) | SR_ShardManager main process | major | The 0xB11C relay never releases its message |
| [SM-434](SM-434.md) | SR_ShardManager main process | minor | The temple request gets no answer when a temple has no schedule |
| [SM-435](SM-435.md) | SR_ShardManager main process | minor | The character rename answers the JID as error code |
| [SM-436](SM-436.md) | SR_ShardManager main process | minor | An unknown rename type leaks the answer |
| [SM-437](SM-437.md) | SR_ShardManager main process | major | A finished character rename looks the character up through a missing user |
| [SM-438](SM-438.md) | SR_ShardManager transactions | major | The party summon answer is sent through an unchecked requester |
| [SM-460](SM-460.md) | SR_ShardManager overlapped jobs | minor | A finished transaction gives its ID back while the pooled job keeps it |
| [SM-461](SM-461.md) | SR_ShardManager overlapped jobs | minor | An answered transaction is released twice |
| [SM-462](SM-462.md) | SR_ShardManager overlapped jobs | major | A rejected answer releases the transaction but leaves it registered |
| [GS-001](GS-001.md) | SR_GameServer main process | minor | The endless loop checker spins without sleeping until the main loop has run |
| [GS-002](GS-002.md) | SR_GameServer main process | minor | The process check leaks a snapshot handle on every call |
| [GS-003](GS-003.md) | SR_GameServer main process | crash | 0x7803 writes the relay ID into a lobby entry that EnterGame deleted |
| [GS-004](GS-004.md) | SR_GameServer agent messages | wrong | CAgentMsg sends wrong client lists to agents with more than 1019 clients |
| [GS-005](GS-005.md) | SR_GameServer agent jobs | minor | The town return of AJStateChanger keeps the job alive |
| [GS-020](GS-020.md) | SR_GameServer client configuration | minor | Resetting the client configuration does not reset the option records |
| [GS-040](GS-040.md) | SR_GameServer reference data | minor | A random value of an empty parameter range is 0 instead of the minimum |
| [GS-041](GS-041.md) | SR_GameServer reference data | minor | The skill level cost uses a stale or uninitialised grade |
| [GS-042](GS-042.md) | SR_GameServer reference data | crash | The level data sum reads address 0x10 for a level beyond the table |
| [GS-043](GS-043.md) | SR_GameServer game | crash | InitializeGame uses the town guard it could not create |
| [GS-060](GS-060.md) | SR_GameServer game | minor | The save progress line of the shutdown reads a missing argument |
| [GS-061](GS-061.md) | SR_GameServer game | minor | The Chin's tomb gate notice is not released when its reference data is missing |
| [GS-100](GS-100.md) | SR_GameServer buy-back | minor | A refused sale still drops the oldest buy-back item |
| [GS-120](GS-120.md) | SR_GameServer shard manager link | minor | A packet for a missing shard manager session is never released |
| [GS-140](GS-140.md) | SR_GameServer game objects | none | Withdrawn: the relation notice checks the observer set with find (0x42A230); not a bug |
| [GS-141](GS-141.md) | SR_GameServer lobby | minor | The character data job of a login is lost when it cannot be posted |
| [GS-160](GS-160.md) | SR_GameServer lobby | minor | The data saver job of a player who leaves the world is lost when it cannot be posted |
| [GS-161](GS-161.md) | SR_GameServer lobby | minor | A duplicated JID at the world exit deletes the other lobby entry and leaks the new one |
| [GS-180](GS-180.md) | SR_GameServer character data load | minor | The binding options of the avatar inventory are selected with the item columns |
| [GS-181](GS-181.md) | SR_GameServer character data load | minor | A failed magic cube storage load leaks the COS records already loaded |
| [GS-182](GS-182.md) | SR_GameServer character data load | crash | A failed COS inventory or timed job load returns COS records that the character data still holds |
| [GS-200](GS-200.md) | SR_GameServer database jobs | minor | The gold of a trade is logged only when it is negative |
| [GS-201](GS-201.md) | SR_GameServer database jobs | minor | A new COS record gets the maximum HP as its MP |
| [GS-202](GS-202.md) | SR_GameServer database jobs | wrong | COS operation 2 runs an uninitialized buffer as its statement |
| [GS-203](GS-203.md) | SR_GameServer database jobs | minor | AQ_GameWorld with a kind other than 0 / 1 runs an uninitialized buffer |
| [GS-204](GS-204.md) | SR_GameServer database jobs | minor | AQ_WhisperBlockingJob with an unknown kind formats an uninitialized procedure name |
| [GS-220](GS-220.md) | SR_GameServer database jobs | minor | AQ_BindOptionWithItem binds two parameters to a statement with one marker |
| [GS-230](GS-230.md) | SR_GameServer database jobs | wrong | AQ_QuestDataManager always passes operation 0 to _quest_manage |
| [GS-231](GS-231.md) | SR_GameServer database jobs | minor | DoWorkReceipt logs the source file name as the line number |
| [GS-260](GS-260.md) | SR_GameServer database jobs | wrong | The gold-only chest operation queues an unwritten statement |
| [GS-261](GS-261.md) | SR_GameServer database jobs | crash | OnComplete disconnects a player that may not exist |
| [GS-300](GS-300.md) | SR_GameServer log builder | minor | The guild text of a kill by a mercenary asserts on success |
| [GS-301](GS-301.md) | SR_GameServer log builder | wrong | Two item log operations test one item and read another |
| [GS-310](GS-310.md) | SR_GameServer transactions | minor | The counted unlock log swaps the query type and the lock count |
| [GS-311](GS-311.md) | SR_GameServer transactions | wrong | The training camp failure of a wait response loses the high byte of the error |
| [GS-312](GS-312.md) | SR_GameServer transactions | wrong | Game server transactions never time out |
| [GS-313](GS-313.md) | SR_GameServer transactions | crash | The guild job locks a player without a NULL check |
| [GS-314](GS-314.md) | SR_GameServer stalls | minor | A stall sale whose job cannot be posted leaks the job |
| [GS-315](GS-315.md) | SR_GameServer stalls | minor | A failed stall sale job is logged as a failed post too |
| [GS-330](GS-330.md) | SR_GameServer open market | crash | An open market request without its player disconnects a NULL player |
| [GS-331](GS-331.md) | SR_GameServer open market | crash | The putout of a NULL goods entry logs through the NULL pointer |
| [GS-332](GS-332.md) | SR_GameServer open market | wrong | A failed puton releases goods the agent still holds |
| [GS-333](GS-333.md) | SR_GameServer open market | wrong | A partly failed receipt leaves goods marked as received |
| [GS-350](GS-350.md) | SR_GameServer open market | minor | The open market fee setters leak their copy of the value |
| [GS-351](GS-351.md) | SR_GameServer open market | crash | The open market fee setters write past the rate array |
| [GS-352](GS-352.md) | SR_GameServer open market | crash | The invalid stock count log passes its arguments out of order |
| [GS-353](GS-353.md) | SR_GameServer trades | minor | A trade whose exchange job cannot be posted leaks the job |
| [GS-354](GS-354.md) | SR_GameServer trades | minor | A failed exchange job is logged as a failed post too |
| [GS-370](GS-370.md) | SR_GameServer trades | minor | The pet abuse log of DealIt names the donor twice |
| [GS-371](GS-371.md) | SR_GameServer trades | wrong | DealIt stops in the middle of a trade and keeps what it moved |
| [GS-372](GS-372.md) | SR_GameServer trades | crash | A failed exchange post reads the deleted trade |
| [GS-373](GS-373.md) | SR_GameServer trades | wrong | A close by an object that is no side deletes the trade but not the trade state |
| [GS-382](GS-382.md) | SR_GameServer log builder | minor | The item log serial of some operations is the BOOL of IsTeleportGate |
| [GS-383](GS-383.md) | SR_GameServer game objects | minor | The display text of a game object is formatted twice |
| [GS-390](GS-390.md) | SR_GameServer object factory | crash | The log of an unknown reference object reads the missing reference |
| [GS-391](GS-391.md) | SR_GameServer movers | minor | The destination mover passes the step pointer as the elapsed time of Turn |
| [GS-392](GS-392.md) | SR_GameServer movers | crash | The move type read from a message is not range checked |
| [GS-393](GS-393.md) | SR_GameServer movers | crash | StartMove checks the current move type and uses the new one unchecked |
| [GS-394](GS-394.md) | SR_GameServer movers | wrong | The destination mover compares angles without wrapping them |
| [GS-410](GS-410.md) | SR_GameServer skill objects | wrong | An area buff target in a far region keeps the buff |
| [GS-411](GS-411.md) | SR_GameServer items | crash | The log of a missing magic option level passes its arguments swapped |
| [GS-412](GS-412.md) | SR_GameServer items | minor | The item log text prints the 64-bit parameters with "%i64d" |
| [GS-430](GS-430.md) | SR_GameServer items | minor | The silk pet rent time of the summoner item drops the seconds |
| [GS-450](GS-450.md) | SR_GameServer expendable items | minor | The potion recovery queues an HP potion at full HP, an MP potion only below the maximum |
| [GS-451](GS-451.md) | SR_GameServer expendable items | crash | The fortress structure upgrade tests the caller instead of the looked-up next object |
| [GS-452](GS-452.md) | SR_GameServer expendable items | minor | The siege summon monster failure log passes a std::string object to "%s" |
| [GS-470](GS-470.md) | SR_GameServer abnormal states | crash | The abnormal state manager leaves nine handler slots uninitialised and calls them without a check |
| [GS-471](GS-471.md) | SR_GameServer reference data | wrong | The value list lookup checks the wrong index (last entry never returned, index 0 throws) |
| [GS-472](GS-472.md) | SR_GameServer expendable items | crash | The return scroll calls the target game world without a NULL check |
| [GS-473](GS-473.md) | SR_GameServer expendable items | wrong | The BFI1 notice reads a byte past the data stream |
| [GS-490](GS-490.md) | SR_GameServer characters | wrong | Slot 316 returns inside the bit 1 block, so the position notice of a player is never sent |
| [GS-491](GS-491.md) | SR_GameServer characters | wrong | The turn-based party share stalls on a member that is not on this game server |
| [GS-510](GS-510.md) | SR_GameServer automatic commands | minor | The second handler call of Update tests only kind > 5, so kind 0 would call the request time (latent) |
| [GS-511](GS-511.md) | SR_GameServer automatic commands | wrong | A skill range of exactly 10 is not added to the command ranges |
| [GS-512](GS-512.md) | SR_GameServer automatic commands | crash | The trace command reads its target without a NULL test |
| [GS-513](GS-513.md) | SR_GameServer automatic commands | crash | The skill command uses the usable skill without a NULL test |
| [GS-514](GS-514.md) | SR_GameServer character messages | wrong | The move answer compares the direction with the destination position |
| [GS-515](GS-515.md) | SR_GameServer character messages | wrong | The alliance chat text is not cut to 128 characters |
| [GS-516](GS-516.md) | SR_GameServer character messages | wrong | "@ResetQuestData" only calls the GM check; nothing is reset |
| [GS-530](GS-530.md) | SR_GameServer storage | crash | The over-size log of CGStorage::Init reads the slot list without a NULL test |
| [GS-550](GS-550.md) | SR_GameServer storage | wrong | FindItemByDBID returns the last item of the range when nothing matches |
| [GS-551](GS-551.md) | SR_GameServer storage | crash | The storage writers call through a NULL operation object for an unknown storage type |
| [GS-552](GS-552.md) | SR_GameServer storage | crash | Popping from an empty magic cube reads the record of a NULL item |
| [GS-553](GS-553.md) | SR_GameServer objects | minor | CanBorrow (slot 51) tests the flag bit 0x8 that the reference loader never sets |
| [GS-570](GS-570.md) | SR_GameServer event handlers | minor | The first read of every written game event argument asserts (cursor tested before the rewind) |
| [GS-590](GS-590.md) | SR_GameServer NPCs | wrong | Chat by proxy sends the BYTE arguments (kinds 4 / 5) as kind 3, a WORD |
| [GS-591](GS-591.md) | SR_GameServer NPCs | minor | Chat by proxy leaks the filled message on an unknown argument kind |
| [GS-592](GS-592.md) | SR_GameServer NPCs | minor | The gacha log names the win reward's item after a lose |
| [GS-593](GS-593.md) | SR_GameServer NPCs | crash | The missing event zone log passes std::string objects to %s |
| [GS-610](GS-610.md) | SR_GameServer siege objects | crash | A siege object with an unknown owner guild is written with the name of NULL |
| [GS-611](GS-611.md) | SR_GameServer reference data | minor | The gacha codes "LOSE" and "WIN" are tested as prefixes |
| [GS-630](GS-630.md) | SR_GameServer COS | minor | A turn / stop command of a COS the queue refused is never released |
| [GS-631](GS-631.md) | SR_GameServer COS | wrong | A pet may give a picked item to a dead or far-away party member |
| [GS-632](GS-632.md) | SR_GameServer COS | none | Withdrawn: the gold pet experience shares are looked up with find (0x9A25C0); not a bug |
| [GS-670](GS-670.md) | SR_GameServer player | none | Withdrawn: the PK partner is erased after find (0x4B3D50); not a bug |
| [GS-671](GS-671.md) | SR_GameServer player | wrong | The camp buff list of the world entry counts other slots than its count |
| [GS-672](GS-672.md) | SR_GameServer player | minor | A failed inventory expansion leaks its database job |
| [GS-673](GS-673.md) | SR_GameServer player | none | Withdrawn: a new PK partner is looked up with find (0x4B3D50); not a bug |
| [GS-674](GS-674.md) | SR_GameServer player | wrong | Taking off a weapon swaps the base values of the parameters 35 and 36 |
| [GS-675](GS-675.md) | SR_GameServer player | wrong | An overflowing skill point gain sets the skill points to 0 |
| [GS-690](GS-690.md) | SR_GameServer player | crash | The trijob death penalty reads the level row without a check |
| [GS-691](GS-691.md) | SR_GameServer player | minor | The level-up loop compares the row offset with 0x1B6, never reached |
| [GS-692](GS-692.md) | SR_GameServer player | minor | The type filter of the interaction NPC is half uninitialised |
| [GS-693](GS-693.md) | SR_GameServer player | wrong | The new guild ID of a player is stored without a dirty bit |
| [GS-694](GS-694.md) | SR_GameServer player | wrong | The failed package item job is read at the update offset of another job |
| [GS-695](GS-695.md) | SR_GameServer player | wrong | A changed nick name is not added to the name map |
| [GS-696](GS-696.md) | SR_GameServer player | wrong | The WORD of a package result is compared with two 32-bit codes |
| [GS-697](GS-697.md) | SR_GameServer player | wrong | The out-of-stock error of a package purchase is cut to a byte |
| [GS-698](GS-698.md) | SR_GameServer player | minor | The expand storage logs pass a 64-bit ID for a %d |
| [GS-710](GS-710.md) | SR_GameServer player | crash | The volatile quest / event data of an unknown ID is a small bogus pointer |
| [GS-711](GS-711.md) | SR_GameServer player | minor | AddItem_EXT logs the character name as a format string |
| [GS-712](GS-712.md) | SR_GameServer player | wrong | AddItem_EXT for a pet stacks the items in the player's inventory |
| [GS-713](GS-713.md) | SR_GameServer player | crash | CountEmptyInventory of a pet counts on no storage |
| [GS-714](GS-714.md) | SR_GameServer player | minor | Returning rented capsules takes messages it never gives back |
| [GS-715](GS-715.md) | SR_GameServer player | minor | A mutated item job that cannot be posted is lost |
| [GS-716](GS-716.md) | SR_GameServer player | crash | IsTargeting of a player without relations reads a NULL relation |
| [GS-730](GS-730.md) | SR_GameServer alchemy merit | crash | The alchemy merit of an item reads the option of an unknown magic parameter through NULL |
| [GS-731](GS-731.md) | SR_GameServer tokens | crash | Paying with tokens without token stacks of the kind dereferences NULL |
| [GS-732](GS-732.md) | SR_GameServer tokens | wrong | A token search that finds nothing keeps the stacks of the last search |
| [GS-733](GS-733.md) | SR_GameServer teleport | wrong | The cart distance of a teleport can come from an unset vector |
| [GS-734](GS-734.md) | SR_GameServer teleport | wrong | A refused instance world is answered with the error code 1 |
| [GS-735](GS-735.md) | SR_GameServer teleport | crash | A spawn teleport to an unknown game world dereferences NULL |
| [GS-736](GS-736.md) | SR_GameServer teleport | wrong | A spawn teleport checks the last link when none starts an instance world |
| [GS-750](GS-750.md) | SR_GameServer COS manager | minor | The COSData entry of a cart that despawns with its dead owner is never freed |
| [GS-751](GS-751.md) | SR_GameServer COS manager | crash | The rent time answer calls a slot on a NULL summon item |
| [GS-752](GS-752.md) | SR_GameServer COS manager | minor | A mercenary whose release fails loses its COSData entry without destroying it |
| [GS-770](GS-770.md) | SR_GameServer enchant | wrong | The attribute stone writes an item of another type at make-stuff entry -1 |
| [GS-771](GS-771.md) | SR_GameServer enchant | wrong | The magic stone assimilation always changes magic parameter 0 |
| [GS-772](GS-772.md) | SR_GameServer enchant | wrong | The magic stone assimilation can pick an attribute index past the item's attributes |
| [GS-773](GS-773.md) | SR_GameServer enchant | minor | The shield's PDStr / MDInt are logged without their fraction |
| [GS-774](GS-774.md) | SR_GameServer enchant | wrong | A magic assimilation is refused on an item whose parameters are full |
| [GS-790](GS-790.md) | SR_GameServer make-stuff | minor | The make-stuff factory frees the enchant objects without their destructors |
| [GS-791](GS-791.md) | SR_GameServer enchant | crash | The socket stone eraser's log of an invalid socket misses its arguments |
| [GS-792](GS-792.md) | SR_GameServer enchant | wrong | A weapon socket stone fits every item with TypeID4 3 .. 15 |
| [GS-793](GS-793.md) | SR_GameServer enchant | minor | The socket stone inserter reseeds the global random generator |
| [GS-794](GS-794.md) | SR_GameServer enchant | crash | The upper reinforce posts its job after returning it to the pool |
| [GS-810](GS-810.md) | SR_GameServer make-stuff | minor | The alchemy make-stuff objects leak the entry of a refused item |
| [GS-811](GS-811.md) | SR_GameServer make-stuff | crash | The compound result picks from an empty byte list (rand() % 0) |
| [GS-812](GS-812.md) | SR_GameServer make-stuff | minor | The material resolution object is freed without destroying its names |
| [GS-813](GS-813.md) | SR_GameServer make-stuff | wrong | The equipment resolution request lets avatar items through |
| [GS-814](GS-814.md) | SR_GameServer COS requests | crash | The pet store request uses the COS of a COSData entry without the NULL test the release request makes |
| [GS-830](GS-830.md) | SR_GameServer job requests | crash | The job nick name request (kind 0) does not limit the name length; strcpy_s into 64 bytes terminates the server |
| [GS-831](GS-831.md) | SR_GameServer teleport | minor | The relayed teleport also answers 0xB05A {2, 1} after posting 0x7CE6 |
| [GS-832](GS-832.md) | SR_GameServer stall | minor | A blocked stall visit is answered with 0xB0B1 instead of 0xB0B3 |
| [GS-833](GS-833.md) | SR_GameServer party | minor | A party invite refused by the party manager is answered with 0xB060 instead of 0xB062 |
| [GS-834](GS-834.md) | SR_GameServer guild | minor | Guild disband answers its first 3 refusals with the kick answer 0xB0F4 |
| [GS-850](GS-850.md) | SR_GameServer training camp | minor | Camp request 0xB471 answers the refusals of its check with 0xB470 |
| [GS-851](GS-851.md) | SR_GameServer training camp | minor | The camp leave refusal 0x6821 is answered with 0xB473 |
| [GS-852](GS-852.md) | SR_GameServer training camp | crash | Camp request 0xB477 from a player without a camp dereferences a NULL camp |
| [GS-853](GS-853.md) | SR_GameServer GM command | minor | GM KillMob on an unknown or non-monster target leaks the answer packet and returns without a log |
| [GS-854](GS-854.md) | SR_GameServer GM command | minor | The GM Invisible / Invincible log names the mode twice |
| [GS-870](GS-870.md) | SR_GameServer event daemon | minor | ED_Job frees its actions through a base without a virtual destructor; EDA_ShowMsg texts leak |
| [GS-871](GS-871.md) | SR_GameServer event daemon | crash | EDA_SpawnGObj::Read does not check the BYTE count against its 140-entry array |
| [GS-872](GS-872.md) | SR_GameServer event daemon | minor | EDA_SpawnGObj writes the field at +0x270 as a BYTE but reads it as a DWORD |
| [GS-873](GS-873.md) | SR_GameServer storage | wrong | The cart range check of a specialty pick-up measures a zero vector and never fails |
| [GS-874](GS-874.md) | SR_GameServer storage | wrong | A dead or other-world party member can stay the receiver of a shared pick-up when last in the rotation |
| [GS-875](GS-875.md) | SR_GameServer storage | none | Withdrawn: the silk mall group is looked up with find (0x5A2090); not a bug |
| [GS-876](GS-876.md) | SR_GameServer storage | crash | Storage ops 0x19, 0x1C, 0x25, 0x26, 0x29 and 0x2C..0x35 call an empty table entry |
| [GS-877](GS-877.md) | SR_GameServer storage | wrong | A failed 0x20 / 0x21 post rolls back the chest gold instead of the guild chest gold |
| [GS-890](GS-890.md) | SR_GameServer combat | minor | The player's slot 307 trade-state switch has no case for the open market search |
| [GS-891](GS-891.md) | SR_GameServer combat | none | Withdrawn: the NPC damage map is looked up with find (0x4B3D50); not a bug |
| [GS-892](GS-892.md) | SR_GameServer combat | crash | The siege structure's slot 318 calls IsPC on a NULL attacker |
| [GS-893](GS-893.md) | SR_GameServer combat | none | Withdrawn: the self-defence map is looked up with find (0x4B3D50); not a bug |
| [GS-894](GS-894.md) | SR_GameServer combat | minor | The COS refuses an out-of-sight target without writing the error code |
| [GS-910](GS-910.md) | SR_GameServer map | minor | CMap::OnTimeChanged reads the 0x3027 message's refcount after ReleaseMsg |
| [GS-930](GS-930.md) | SR_GameServer regions | wrong | CMsgBlock::SendToLayerPCs with layer 0xFFFF stops at the first layer without players |
| [GS-931](GS-931.md) | SR_GameServer regions | crash | CRgnObject::CollectBlocks checks cell index <= block count; index == count throws out_of_range |
| [GS-950](GS-950.md) | SR_GameServer regions | minor | CWorldMap::Release deletes the regions only for world 1; every other world's regions leak |
| [GS-951](GS-951.md) | SR_GameServer AI | crash | AI::CTactics::Update logs m_pRef->TacticsID when the owner is NULL, and m_pRef is NULL then too |
| [GS-970](GS-970.md) | SR_GameServer AI | crash | AI::CTactics::MoveInDungeon asserts a NULL portal point, then reads it |
| [GS-971](GS-971.md) | SR_GameServer AI | minor | AI::CTactics::GetWanderDirection uses the Z component of the owner's direction as its angle |
| [GS-990](GS-990.md) | SR_GameServer AI | crash | GameAI_ReleaseCmdMsg resets the message before its NULL check |
| [GS-991](GS-991.md) | SR_GameServer AI | wrong | AI action 9 tests GetHPGrade() >= 0, always true, so monsters never call for help |
| [GS-1010](GS-1010.md) | SR_GameServer AI | minor | CRefClassFactory::Alloc's CLAMP re-reads the upper bound; with fewer than 4 IDs it grows by 1 and fails |
| [GS-1030](GS-1030.md) | SR_GameServer AI navigation | minor | CRefDungeon::GetBlock's out-of-range assert is inverted; a bad ID silently returns NULL |
| [GS-1031](GS-1031.md) | SR_GameServer AI navigation | wrong | CRefBlock::GetPortalPoints returns the current cell ID for an out-of-range cell instead of -1 |
| [GS-1032](GS-1032.md) | SR_GameServer AI navigation | minor | LoadNavData returns without FindClose when a file fails to load |
| [GS-1033](GS-1033.md) | SR_GameServer AI navigation | minor | LoadSimpleDungeonData leaks the entry it loads when the end marker is invalid |
| [GS-1050](GS-1050.md) | SR_GameServer AI | wrong | AI_GetDirectionSlot divides the angle by 180, so the slot is always 0 and places are handed out in a fixed order |
| [GS-1070](GS-1070.md) | SR_GameServer AI hive | minor | GetSlotValue: a random pick of 0 gives no spawn nest |
| [GS-1071](GS-1071.md) | SR_GameServer AI hive | minor | OnNestLeave clamps a pick % (n+1), so the last nest is chosen twice as often |
| [GS-1072](GS-1072.md) | SR_GameServer AI hive | minor | CNest::OnLeave reads the hive index before the NULL assert |
| [GS-1073](GS-1073.md) | SR_GameServer AI hive | wrong | UpdateSpawnRate divides by a MaxCount of 0 |
| [GS-1090](GS-1090.md) | SR_GameServer display window | minor | DrawEffects draws the effect text as a format string |
| [GS-1091](GS-1091.md) | SR_GameServer display window | minor | Create calls GetDeviceCaps on a DC it already released |
| [GS-1092](GS-1092.md) | SR_GameServer display window | minor | The ctor writes CharDrawOption_* values to the next free slot; one missing key shifts the rest |
| [GS-1093](GS-1093.md) | SR_GameServer display window | minor | DrawAI never advances the nearest-monster iterator; only the first monster gets lines |
| [GS-1094](GS-1094.md) | SR_GameServer display window | crash | DrawAI counts in a BYTE; more than 255 nearest monsters hang the loop |
| [GS-1095](GS-1095.md) | SR_GameServer display window | minor | Destroy drops the effects without giving them back to the pool |
| [GS-1096](GS-1096.md) | SR_GameServer display window | minor | Create registers a global WM_KEYDOWN handler that returns 0; no window gets WM_KEYDOWN |
| [GS-1110](GS-1110.md) | SR_GameServer quest manager | crash | UpdateStartDataAll reads contents 1 .. count via operator[]; a gap inserts NULL and dereferences it |
| [GS-1111](GS-1111.md) | SR_GameServer quest manager | crash | UpdateQuestStatus only asserts a missing quest, then uses the NULL pointer |
| [GS-1130](GS-1130.md) | SR_GameServer quest manager | crash | AddAchievementCount only asserts a missing quest, then uses it |
| [GS-1131](GS-1131.md) | SR_GameServer quest manager | crash | SetAchievementCount only asserts a missing quest, then uses it |
| [GS-1132](GS-1132.md) | SR_GameServer quest manager | crash | A new quest without a quest reference is only asserted and kept with a NULL reference |
| [GS-1150](GS-1150.md) | SR_GameServer quest server | crash | Quest::CGameServer::SpawnMonster never checks the game world for NULL |
| [GS-1151](GS-1151.md) | SR_GameServer quest server | minor | Quest::CGameServer::Log passes the formatted text as the LogPrintf format |
| [GS-1152](GS-1152.md) | SR_GameServer quest server | crash | DelItemsMode2 writes past a 10-int stack array when given more than 10 items |
| [GS-1170](GS-1170.md) | SR_GameServer quest server | crash | Quest::CGameServer::LogChar uses Game_FindObjectByID's result without a NULL check |
| [GS-1171](GS-1171.md) | SR_GameServer quest manager | crash | sub_580240 erases inside a ++ loop; erasing the last value steps past the end and throws out_of_range |
| [GS-1172](GS-1172.md) | SR_GameServer quest manager | crash | ResetScripts calls slots 13 / 14 on the quest object without a NULL check |
| [GS-1190](GS-1190.md) | SR_GameServer skills | crash | An unknown skill param or 'getv' value reloads the parse position from stale globals; the server start loops forever |
| [GS-1191](GS-1191.md) | SR_GameServer skills | minor | The "unknown get param" log shows the 'getv' code, not the bad value |
| [GS-1192](GS-1192.md) | SR_GameServer skills | crash | The skill character tests check the character pointer only in the first test |
| [GS-1193](GS-1193.md) | SR_GameServer skills | crash | An unknown Basic_ChainCode makes SkillSystem_Initialize write through NULL |
| [GS-1194](GS-1194.md) | SR_GameServer skills | crash | The PK loop of CheckSkillPreEngageCondition calls IsPC on a target that left |
| [GS-1210](GS-1210.md) | SR_GameServer skills | crash | The damage share of a link reads the skill and its 'lkag' value without a NULL check |
| [GS-1250](GS-1250.md) | SR_GameServer Roc world | crash | The Roc notice to the shard manager releases its packet a second time after MainProcess_SendToShardManager |
| [GS-1310](GS-1310.md) | SR_GameServer skills | crash | The top learned skill of a group reads a skill ID unknown to the reference data through NULL |
| [GS-1330](GS-1330.md) | SR_GameServer skills | crash | An area kind 0 (or above 7) calls the DWORD before the collection table |
| [GS-1331](GS-1331.md) | SR_GameServer skills | wrong | The party test of the skill areas reads +0x1CB8 of characters that are not players |
| [GS-1332](GS-1332.md) | SR_GameServer skills | crash | A 'tb' skill value whose first DWORD is 0 divides by zero on every hit |
| [GS-1333](GS-1333.md) | SR_GameServer skills | minor | The stun test of a shield is dead code: any shield keeps 'st' away |
| [GS-1334](GS-1334.md) | SR_GameServer skills | wrong | The attack rate of an area attack is divided by every target's parameter 57 in turn |
| [GS-1350](GS-1350.md) | SR_GameServer skills | minor | Resetting the default skills of a skill block leaks the learned skill blocks |
| [GS-1351](GS-1351.md) | SR_GameServer timed jobs | crash | A timed skill job with a skill ID the reference data does not know reads NULL |
| [GS-1352](GS-1352.md) | SR_GameServer skills | minor | The MP drain of a 'dmgt' skill is capped by the target's HP instead of its MP |
| [GS-1353](GS-1353.md) | SR_GameServer skills | crash | A monster summon skill whose 'ssou' entry names an unknown reference object reads NULL |
| [GS-1354](GS-1354.md) | SR_GameServer skills | minor | A skill with 'reqn' and five used 'reqi' slots never passes the equipment check |
| [GS-1370](GS-1370.md) | SR_GameServer skills | minor | An item skill with 'efr3' never gives its target block back to the pool |
| [GS-1371](GS-1371.md) | SR_GameServer skills | crash | An item skill with 'efr3' and 'lnks' reads the game ID of a failed NPC summon |
| [GS-1372](GS-1372.md) | SR_GameServer skills | crash | Withdrawing a usable but unlearned skill (riding / transformed) writes through NULL |
| [GS-1390](GS-1390.md) | SR_GameServer skills | minor | A mastery request for several levels charges all of them and raises the mastery by one |
| [GS-1391](GS-1391.md) | SR_GameServer skills | minor | A recovery status with both 'pmdg' and 'pmdp' never applies 'pmdp' (one shared flag) |
| [GS-1410](GS-1410.md) | SR_GameServer timed jobs | crash | A timed job record of an unknown category makes the job loading loop spin forever |
| [GS-1610](GS-1610.md) | SR_GameServer reference data | minor | The item option level lookup returns the rows of the nearest lower key (another level or item) for a key without rows |
| [GS-1670](GS-1670.md) | SR_GameServer items | crash | A given 'pern' magic option makes the magic option roll of an item loop forever |
| [GS-1730](GS-1730.md) | SR_GameServer guild | minor | The guild permission update leaks the list for the master when a pair names an unknown member |
| [GS-1731](GS-1731.md) | SR_GameServer guild | crash | The guild chest release without a lock member reads the member through NULL |
| [GS-1732](GS-1732.md) | SR_GameServer guild | crash | The guild rename calls the other guild of a war through NULL when it is not found |
| [GS-1733](GS-1733.md) | SR_GameServer guild | minor | A member value update of an unknown kind leaks the allocated notification |
| [GS-1734](GS-1734.md) | SR_GameServer guild war | wrong | The guild war kill notification writes an extra empty string before a name taken from the packet |
| [GS-1735](GS-1735.md) | SR_GameServer guild | minor | A GP history record for an unknown guild is created and never released |
| [GS-1736](GS-1736.md) | SR_GameServer guild war | minor | A guild war start with an unknown guild or a known war ID leaks the new war record |
| [GS-1750](GS-1750.md) | SR_GameServer guild war | minor | The guild war result packet of a guild that is not found is neither sent nor freed |
| [GS-1751](GS-1751.md) | SR_GameServer training camp | minor | A member value message with an unknown kind asserts and leaks the 0x3C80 notification |
| [GS-1752](GS-1752.md) | SR_GameServer training camp | wrong | The save-up buff job gets the one-character result of _itoa_s instead of the converted RemainBuffPoint |
| [GS-1753](GS-1753.md) | SR_GameServer teleport | wrong | A refused 0x3833 teleport answer maps an entry result that holds a byte of the packet pointer to the error code |
| [GS-1770](GS-1770.md) | SR_GameServer server event | wrong | Re-registered ExpUPForPlayers rewards add uninitialised stack values as the exp / SP rates |
| [GS-1771](GS-1771.md) | SR_GameServer trade | minor | The thief / hunter monster pick never uses the level 1 band |
| [GS-1950](GS-1950.md) | SR_GameServer navigation | crash | The region manager's object value setter has its found / not found test inverted and writes through the end iterator |
| [GS-1951](GS-1951.md) | SR_GameServer navigation | minor | The "_r<degrees>" suffix parser of object names reads the byte before the string |
| [GS-1970](GS-1970.md) | SR_GameServer navigation | wrong | The navmesh builder's triangle corner match joins all nine corner tests with "and" and only matches six equal values |
| [GS-1971](GS-1971.md) | SR_GameServer navigation | crash | The map loader's direction lookup loops for ever when the direction is not in its table (BYTE index against 256) |
| [GS-2010](GS-2010.md) | SR_GameServer quest scripts | minor | The script data constructor zero-fills its block after constructing its string, vectors and map (map head node leaked and NULL) |
| [GS-2011](GS-2011.md) | SR_GameServer events | minor | The event reward destructor deletes its items only when the item map is empty, so loaded reward items leak |
| [GS-2030](GS-2030.md) | SR_GameServer events | minor | Every event constructor allocates a new event script data object and leaks the previous one |
| [GS-2050](GS-2050.md) | SR_GameServer cool times | wrong | The world entry cool time packet counts every entry but writes only the entries with a record |
| [GS-2051](GS-2051.md) | SR_GameServer skills | minor | A learned skill record with an unknown reference skill leaves the list without being freed |
| [GS-2052](GS-2052.md) | SR_GameServer guilds | crash | The alliance invitation reads any object of the target ID as a player (guild pointer at +0x1CBC) |
| [GS-2053](GS-2053.md) | SR_GameServer collection book | minor | Registering an item uses (and saves into) a theme object released after a failed Init |
| [GS-2070](GS-2070.md) | SR_GameServer triggers | minor | A trigger variable with a duplicate code name never goes back to its pool |
| [GS-2071](GS-2071.md) | SR_GameServer triggers | crash | Events of a trigger that failed to load stay in the layer's event map |
| [GS-2072](GS-2072.md) | SR_GameServer triggers | minor | A trigger action, condition or event whose set-up fails is not released |
| [GS-2073](GS-2073.md) | SR_GameServer siege | crash | Most siege fortress statements use the job from the pool without a NULL check |
| [GS-2074](GS-2074.md) | SR_GameServer siege | wrong | The fortress introduction is cached before its statement is posted |
| [GS-2075](GS-2075.md) | SR_GameServer siege | wrong | The saved fortress tax moves on when the tax statement could not be posted |
| [GS-2090](GS-2090.md) | SR_GameServer siege | minor | The unknown siege reward log prints the RewardValue as the FortressID |
| [GS-2091](GS-2091.md) | SR_GameServer siege | wrong | The fortress introduction goes into its UPDATE statement unescaped (SQL injection) |
| [GS-2150](GS-2150.md) | SR_GameServer navmesh | wrong | A dungeon block's circles never stop a move without x extent (vertical line skipped) |
| [GS-2151](GS-2151.md) | SR_GameServer navmesh | minor | CJArchiveFm::Refill can leave fewer bytes buffered than the caller reads |
| [GS-2170](GS-2170.md) | SR_GameServer trigger | wrong | A layer's variable lookup swaps the "Layer" and "Trigger" scopes |
| [GS-2171](GS-2171.md) | SR_GameServer world | crash | SpawnObject crashes when a failed spawn's object has no record (NULL data pointer) |
| [GS-2172](GS-2172.md) | SR_GameServer trigger | wrong | A game world's own variables are looked up by the scope string, not the name |
| [GS-2190](GS-2190.md) | SR_GameServer siege | crash | An item forge with an unknown item crashes the forge check |
| [GS-2191](GS-2191.md) | SR_GameServer world | crash | The world / layer check reads through NULL after its asserts |
| [GS-2192](GS-2192.md) | SR_GameServer world | crash | The temple association entry check crashes without a suit |
| [GS-2193](GS-2193.md) | SR_GameServer world | crash | The party relay entry reads the master's world through NULL |
| [GS-2210](GS-2210.md) | SR_GameServer game | crash | Shard notices and chat are released again after the broadcast released them |
| [GS-2230](GS-2230.md) | SR_GameServer item | wrong | A set that falls below two items takes the bonus group of the set before it |
| [GS-2250](GS-2250.md) | SR_GameServer guild | minor | The guild recall request leaks its message when the recall item is missing |
| [GS-2270](GS-2270.md) | SR_GameServer reference data | minor | The random event item lookup inserts empty lists and asserts once per key for an unknown kind |
| [GS-2290](GS-2290.md) | SR_GameServer item drop | crash | The drop class fall-back can step below class 0 and throw out_of_range (step 0 hangs) |
| [GS-2310](GS-2310.md) | SR_GameServer wicket | crash | The wicket entry divides by zero for a world without start positions |
| [GS-2311](GS-2311.md) | SR_GameServer wicket | crash | The party wicket dereferences an unknown party |
| [GS-2312](GS-2312.md) | SR_GameServer guild | crash | A failed alliance creation frees the record the new alliance keeps |
| [GS-2313](GS-2313.md) | SR_GameServer battle arena | crash | The arena begin play writes through a NULL arena |
| [GS-2314](GS-2314.md) | SR_GameServer game trigger | minor | The trigger conditions never delete their parameters |
| [GS-2315](GS-2315.md) | SR_GameServer siege | minor | A siege fortress that refuses its record is leaked |
| [GS-2330](GS-2330.md) | SR_GameServer guild | crash | The guild war answer reads the guilds of both players without a check |
| [GS-2331](GS-2331.md) | SR_GameServer game trigger | minor | The trigger actions never delete their parameters |
| [GS-2332](GS-2332.md) | SR_GameServer siege | wrong | The siege quest reward goes to the killer when the top attacker is offline |
| [GS-2333](GS-2333.md) | SR_GameServer event daemon | minor | The height step of the event daemon monster spawn has no effect |
| [GS-2350](GS-2350.md) | SR_GameServer siege | minor | A stone state whose add fails stays taken in its pool |
| [GS-2351](GS-2351.md) | SR_GameServer siege | minor | Duplicate request / battle record rows leak at load |
| [GS-2352](GS-2352.md) | SR_GameServer siege | minor | A stone state with 0 damage is treated as missing |
| [GS-2390](GS-2390.md) | SR_GameServer battle arena | minor | Missing NPC data log passes a std::string object to %s |
| [GS-2391](GS-2391.md) | SR_GameServer quest scripts | minor | The script folder loaders never close their find handle |
| [GS-2430](GS-2430.md) | SR_GameServer quest scripts | wrong | QNO_WC_SOLDIER_SO_1 looks the chosen reward item up by the quest ID |
| [GS-2450](GS-2450.md) | SR_GameServer NavMesh_new | minor | CMapLoader release leaves the dungeon name map with deleted entries |
| [GS-2451](GS-2451.md) | SR_GameServer NavMesh_new | minor | NavMesh builder segment test misses collinear overlaps |
| [GS-2452](GS-2452.md) | SR_GameServer quest scripts | crash | Summon scroll event registers a monster code name without checking its reference object |
| [GS-2453](GS-2453.md) | SR_GameServer quest scripts | minor | Summon scroll use leaks its position buffer |
| [GS-2454](GS-2454.md) | SR_GameServer records | crash | Rent period getter reads the missing rent info after setting the defaults |
| [GS-2455](GS-2455.md) | SR_GameServer quest scripts | wrong | Quest reward choice looks up the item by the quest ID (find); the chosen item is not marked |
| [GS-2456](GS-2456.md) | SR_GameServer quest scripts | crash | Potion quest item deletion writes its result over its own return address |
| [GS-2457](GS-2457.md) | SR_GameServer quest scripts | crash | Potion quest talk writes five answers into an array of three |
| [GS-2458](GS-2458.md) | SR_GameServer quest scripts | minor | Potion quest pay logs format the code name with %d |
| [GS-2459](GS-2459.md) | SR_GameServer quest scripts | crash | Quest clear deletes the static mission handlers |
| [GS-2460](GS-2460.md) | SR_GameServer quest scripts | none | Withdrawn: the quest value list looks the key up with find; not a bug |
| [GS-2461](GS-2461.md) | SR_GameServer quest scripts | wrong | Quest start check uses a stale index for the "any quest done" list |
| [GS-2462](GS-2462.md) | SR_GameServer quest scripts | minor | Quest reward index list runs over its array |
| [GS-2463](GS-2463.md) | SR_GameServer quest scripts | minor | Quest talk log formats the code name with %d |
| [GS-2464](GS-2464.md) | SR_GameServer quest scripts | minor | Tutorial quest talk log formats the code name with %d |
| [GS-2470](GS-2470.md) | SR_GameServer timed jobs | minor | Premium ticket start never removes the minute parameters |
| [GS-2471](GS-2471.md) | SR_GameServer game worlds | minor | Roc top layer data starts with uninitialised high DWORDs |
| [GS-2490](GS-2490.md) | SR_GameServer billing | minor | Silk data MD5 mismatch log prints the third value as the received MD5 |
| [GS-2510](GS-2510.md) | SR_GameServer trijob | wrong | Contribution offset: decreases ignored, overflow past the cap adds twice |
| [GS-2511](GS-2511.md) | SR_GameServer party | crash | Last member leaving divides by zero in CountMembers |
| [GS-2512](GS-2512.md) | SR_GameServer siege | minor | Failed structure save leaks the pooled AQ_Siege job |
| [GS-2530](GS-2530.md) | SR_GameServer timed jobs | minor | Buff item sends its message also when none was allocated |
| [GS-2531](GS-2531.md) | SR_GameServer shop | crash | Cart limit of a package trade good divides by a price of 0 |
| [GS-2590](GS-2590.md) | SR_GameServer guild | wrong | Hostile war list writes a bare DWORD 0 for an unknown other guild |
| [GS-2591](GS-2591.md) | SR_GameServer triggers | wrong | Hive kill condition keeps the spawn slot of the first layer for good |
| [GS-2690](GS-2690.md) | SR_GameServer rent items | minor | Rent meter time always takes the first value of the rent row |
| [GS-2691](GS-2691.md) | SR_GameServer guild | minor | Guild vote notification leaks its packet for an unknown kind |
| [GS-2692](GS-2692.md) | SR_GameServer messenger | minor | Memo whose delete statement fails leaves the list and leaks |
| [GS-2693](GS-2693.md) | SR_GameServer flag world | crash | Flag world gate notice walks the team map of a NULL match |
| [GS-2710](GS-2710.md) | SR_GameServer flag world | crash | Flag return notice releases every packet a second time |
| [GS-2711](GS-2711.md) | SR_GameServer flag world | crash | Flag take / return without a matching team object uses the state past the match |
| [GS-2712](GS-2712.md) | SR_GameServer trigger | minor | Monster kill condition runs the base set-up twice and leaks parameter copies |
| [GS-2713](GS-2713.md) | SR_GameServer timed job | minor | Item time limit start releases or sends a NULL packet |
| [GS-2730](GS-2730.md) | SR_GameServer shop | wrong | Goods list cached per _RefShop ID is shared between shop groups and emptied by any shop |
| [GS-2731](GS-2731.md) | SR_GameServer shop | wrong | Yearly stock period rebuilt with the day of the month as the hour |
| [GS-2732](GS-2732.md) | SR_GameServer shop | minor | Failed rent info frees the item record into table 0x34 and leaks the item copy |
| [GS-2733](GS-2733.md) | SR_GameServer shop | minor | Gold reason of a shop purchase has uninitialised upper bytes |
| [GS-2770](GS-2770.md) | SR_GameServer nav mesh | minor | Cell side values accepted up to a fourth entry, written into the cached triangle |
| [GS-2790](GS-2790.md) | SR_GameServer training camp | minor | Manager Clear / Reload empty the camp map without deleting the camps |
| [GS-2810](GS-2810.md) | SR_GameServer siege | crash | Fortress info writer copies the name of an owner guild that may be NULL |
| [GS-2811](GS-2811.md) | SR_GameServer triggered actor | minor | Actor destructor drops the queued trigger data without deleting them |
| [GS-2812](GS-2812.md) | SR_GameServer triggered actor | minor | Message sender keeps (leaks) its message when the player is offline |
| [GS-2830](GS-2830.md) | SR_GameServer shop | minor | Package item build leaks the record of a scrap item that fails the pet scroll check |
| [GS-2910](GS-2910.md) | SR_GameServer guild vote | crash | A refused ballot goes back to its pool but stays in the vote's ballot map |
| [GS-2911](GS-2911.md) | SR_GameServer guild vote | minor | The end of a vote of an unknown guild removes the vote twice |
| [GS-2930](GS-2930.md) | SR_GameServer item drop | wrong | The magic options of an assigned monster drop all go into the same parameter slot |
| [GS-2931](GS-2931.md) | SR_GameServer schedule | minor | The running copy of an ended game schedule job deletes its own NULL instance and leaks |
| [GS-2932](GS-2932.md) | SR_GameServer triggered actor | minor | A message sender's trigger data clears its pending message without releasing it |
| [GS-3050](GS-3050.md) | SR_GameServer flag world | minor | A finished flag world event leaks the matches whose world or layer is gone |
| [GS-3051](GS-3051.md) | SR_GameServer server event | minor | The server event completion leaks its answer for an unknown reward class |
| [GS-3052](GS-3052.md) | SR_GameServer server event | minor | The server event sync leaks its answer when it is not broadcast |
| [GS-3070](GS-3070.md) | SR_GameServer instance world | wrong | The wicket deletes the instance world row with the world key DWORD as WorldID, so layered rows stay |
| [GS-3071](GS-3071.md) | SR_GameServer siege fortress | wrong | Any guild member without an alliance passes the owner check of the fortress dungeon answer |
| [GS-3072](GS-3072.md) | SR_GameServer Roc world | minor | The Tahomet Roc of the Roc front spawns with an uninitialised place WORD |
| [GS-3073](GS-3073.md) | SR_GameServer Roc world | minor | The Roc top escape notice indexes its minute table without a bound |
| [GS-3074](GS-3074.md) | SR_GameServer Roc world | minor | A non-spirit death in the Roc top writes the layer value RocTop_ |
| [GS-3090](GS-3090.md) | SR_GameServer schedule job | minor | Chin's tomb schedule start leaks its notice when a floor reference is missing |
| [GS-3091](GS-3091.md) | SR_GameServer schedule job | minor | Chin's tomb schedule end leaks its notice when a floor reference is missing |
| [GS-3670](GS-3670.md) | SR_GameServer quest script | crash | unknown quest IDs make the quest script functions use an argument as the quest pointer |
| [GS-3671](GS-3671.md) | SR_GameServer quest script | wrong | LuaGetQuestAchievementCount pushes the quest ID instead of the count |
| [GS-3672](GS-3672.md) | SR_GameServer quest script | minor | LuaSetStartCodition memsets the script block over its std::string, vectors, map and player pointer |
| [GS-3673](GS-3673.md) | SR_GameServer quest | wrong | kind-9 missions are built but never pushed into m_vecMission |
| [GS-3674](GS-3674.md) | SR_GameServer quest | minor | the block mission NPC list (LuaInsertMissionNPC) is not emptied after the copy |
| [GS-3675](GS-3675.md) | SR_GameServer quest script | crash | unchecked counts of the quest scripts overflow fixed arrays |
| [GS-3676](GS-3676.md) | SR_GameServer quest | minor | each CBasicQuest constructor re-registers the script functions and leaks the previous quest script data |
| [GS-3092](GS-3092.md) | SR_GameServer server event | crash | server event sync loading returns records to their table twice on a failure |
| [GS-3093](GS-3093.md) | SR_GameServer server event | minor | server event sync loading never returns the records it used |
| [GS-3094](GS-3094.md) | SR_GameServer schedule | minor | temple gate opening leaks its notice on every failure path |
| [GS-3110](GS-3110.md) | SR_GameServer trigger | minor | a trigger bound twice to a game world leaks |
| [GS-3111](GS-3111.md) | SR_GameServer reference data | minor | a duplicate gacha free parameter entry leaks |
| [GS-3691](GS-3691.md) | SR_GameServer quest | minor | the general-kill handlers reset the step with an 8-byte value whose high DWORD is unset |
| [GS-3692](GS-3692.md) | SR_GameServer quest | wrong | the QEV_ALL_BASIC dialog missions list NPC_EU_POTION twice and miss NPC_WC_POTION |
| [GS-3130](GS-3130.md) | SR_GameServer monster drops | wrong | random group drops can loop forever or divide by zero |
| [GS-3131](GS-3131.md) | SR_GameServer monster drops | minor | an accessory skips MATTR_NOT_REPARABLE and draws one more item |
| [GS-3132](GS-3132.md) | SR_GameServer monster drops | minor | a customizing drop item of a Rarity 8 monster leaks |
| [GS-3133](GS-3133.md) | SR_GameServer monster drops | crash | unique drops crash without MATTR_NOT_REPARABLE |
| [GS-3693](GS-3693.md) | SR_GameServer quest missions | crash | the monster event check reads address 8 for a code name without reference object |
| [GS-3694](GS-3694.md) | SR_GameServer quest missions | minor | the catch-monster mission clears its done bit only for mission 0 |
| [GS-3695](GS-3695.md) | SR_GameServer quest missions | minor | the talisman mission tests bit 0 instead of its own bit |
| [GS-3710](GS-3710.md) | SR_GameServer quest scripts | crash | QTUTORIAL2_CH_1 reads the country of a missing reference object |
| [GS-3310](GS-3310.md) | SR_GameServer navigation mesh | minor | saving an object mesh leaks the kept file head when the file cannot be rewritten |
| [GS-3711](GS-3711.md) | SR_GameServer quest scripts | wrong | QSP_ALL_POTION_2 takes the herbs but only dry-runs the potions |
| [GS-3712](GS-3712.md) | SR_GameServer quest scripts | minor | QSP_ALL_POTION_2 exchanges reward group 0, which is never loaded |
| [GS-3730](GS-3730.md) | SR_GameServer quest scripts | wrong | LuaSetStep reads the quest ID twice and stores it as the step |
| [GS-3731](GS-3731.md) | SR_GameServer quest scripts | minor | LuaQuestChk returns two results without pushing them |
| [GS-3311](GS-3311.md) | SR_GameServer skill | minor | The attack link tick clears the target ID of the first target block instead of the second |
| [GS-3312](GS-3312.md) | SR_GameServer skill | minor | The parasite spread reads the party (+0x1CB8) of a non-player caster |
| [GS-3750](GS-3750.md) | SR_GameServer quests | minor | QNO_RM_OLDWOMAN_2 switches the completion chat of the quest object for every player |
| [GS-3751](GS-3751.md) | SR_GameServer quests | wrong | The kind-11 time mission of QNO_RM_OLDWOMAN_2 is smaller than the mission handler reads |
| [GS-3330](GS-3330.md) | SR_GameServer skill | minor | A refused 'nmf' / 'curl' cast leaks its action and parameter block |
| [GS-3331](GS-3331.md) | SR_GameServer skill | crash | A 'fitp' cast on a target that is gone reads a NULL object |
| [GS-3332](GS-3332.md) | SR_GameServer items | crash | The invalid socket skill log passes the line number to a %s |
| [GS-3333](GS-3333.md) | SR_GameServer party | minor | A refused party member recall leaks its transaction message |
| [GS-3752](GS-3752.md) | SR_GameServer quests | minor | QNO_EU_EASTEU_14_1 shows the "cannot pay" text of QNO_EU_IVY_1 |
| [GS-3753](GS-3753.md) | SR_GameServer quests | wrong | QNO_EU_IVY_1 closes its fetch menu at once |
| [GS-3754](GS-3754.md) | SR_GameServer quests | minor | QNO_EU_IVY_3 leaves the reward menu open without the proof item |
| [GS-3790](GS-3790.md) | SR_GameServer quests | minor | LuaGetInsDungeon stores the player object address in the quest data |
| [GS-3791](GS-3791.md) | SR_GameServer quests | crash | LuaMobSpawn reads the reference object of an unknown code name (NULL) without a check |
| [GS-3350](GS-3350.md) | SR_GameServer game world | minor | The object vectors of a data driven world layer are never freed |
| [GS-3351](GS-3351.md) | SR_GameServer game world | crash | An unknown game world normalize type crashes the start-up |
| [GS-3352](GS-3352.md) | SR_GameServer game world | crash | A refused party entry lowers the entry count through a NULL record |
| [GS-3353](GS-3353.md) | SR_GameServer event daemon | minor | The event daemon's equipment spawn leaks the item record |
| [GS-3810](GS-3810.md) | SR_GameServer quests | crash | LuaShowMenu / LuaShowMenuCommon overflow a 5-entry stack array with the script's answer count |
| [GS-3811](GS-3811.md) | SR_GameServer quests | wrong | LuaNpcMethodCanAchieveEvent gives the NPC a stack buffer address as its talk menu title |
| [GS-3812](GS-3812.md) | SR_GameServer quests | crash | LuaSpawnObject reads the reference object of an unknown code name (NULL) without a check |
| [GS-3813](GS-3813.md) | SR_GameServer quests | wrong | CQNO_CH_BIGMAN_1 page 3 tests a stale stack value, not the AddItem_EXT result |
| [GS-3814](GS-3814.md) | SR_GameServer quests | crash | CQNO_CH_BIGMAN_1 indexes the bet values with the unchecked menu answer |
| [GS-3815](GS-3815.md) | SR_GameServer quests | crash | CQNO_CH_BIGMAN_1 writes the lottery quest data without a NULL check |
| [GS-3370](GS-3370.md) | SR_GameServer siege | minor | The guard spawn answer keeps its block when the place has no cell |
| [GS-3371](GS-3371.md) | SR_GameServer siege | crash | A missing battle record is erased from the map anyway |
| [GS-3372](GS-3372.md) | SR_GameServer siege | minor | The structure update answer sends an empty packet for an unknown value |
| [GS-3373](GS-3373.md) | SR_GameServer siege | minor | An item forge or battle record whose add fails stays taken in its pool |
| [GS-3374](GS-3374.md) | SR_GameServer siege | crash | The request removal notice calls through a NULL guild |
| [GS-3830](GS-3830.md) | SR_GameServer quest | minor | CQNO_EU_EASTEU_19's spawn raise leaks the 14-byte position block when MOB_QT_01_LADON is missing |
| [GS-3390](GS-3390.md) | SR_GameServer trigger | crash | A wave step without a CodeName parameter is read through NULL |
| [GS-3391](GS-3391.md) | SR_GameServer flag world | crash | A failed event monster spawn of the flag world is used through NULL |
| [GS-3392](GS-3392.md) | SR_GameServer timed job | minor | The limited use work sends its messages also when none was allocated |
| [GS-3393](GS-3393.md) | SR_GameServer battle arena | crash | The point arena reads the NPC data vector of its world although it is missing |
| [GS-3394](GS-3394.md) | SR_GameServer battle arena | minor | A guild arena registration with a short packet loses its shard manager message |
| [GS-3395](GS-3395.md) | SR_GameServer battle arena | minor | The arena registration indexes the open state table with the client's kind unchecked |
| [GS-3831](GS-3831.md) | SR_GameServer quest | crash | CQNO_CA_THIEF_2's full-inventory path writes page 150 into the mission handler vector (corrupts a handler pointer) |
| [GS-3850](GS-3850.md) | SR_GameServer quest | minor | CQNO_CA_GORIA_6's hand-in swaps the step and the seconds: the timer runs on and sends the time-over text |
| [GS-3851](GS-3851.md) | SR_GameServer quest | minor | CQNO_CA_GORIA_6's talk enters the pay path with a reward key or the item instead of both |
| [GS-3832](GS-3832.md) | SR_GameServer quest | wrong | CQNO_CA_WAREHOUSE_2's full-inventory path writes page 150 into the saved quest data and reads the NPC index from the handler object |
| [GS-3852](GS-3852.md) | SR_GameServer quest | minor | CQNO_TQ_BAEKRYOUNG_16's lost-COS slot (folded with BAEKRYOUNG_14) compares BAEKRYOUNG_14's COS name |
| [GS-3410](GS-3410.md) | SR_GameServer schedule | crash | the 0x34FE handler reads a NULL packet raw through CMassiveMsg::Read (unreachable) |
| [GS-3411](GS-3411.md) | SR_GameServer schedule | minor | the Haroeris gate notice leaks on every early return of OpenGates |
| [GS-3412](GS-3412.md) | SR_GameServer trigger | minor | the layer's triggers are only cleared, never deleted (leak per layer reset) |
| [GS-3413](GS-3413.md) | SR_GameServer trigger | minor | MONSTER_RARITY_KILL / MONSTER_LEVEL_KILL run the base Init twice; the second LoadParams leaks its copies |
| [GS-3853](GS-3853.md) | SR_GameServer quest | minor | QEV_WINTER_EVENT_2009's talk shows the "not enough" page and goes on to the exchange (several menus) |
| [GS-3854](GS-3854.md) | SR_GameServer quest | minor | CQEV_PANDORA_BOX_100LV lists level 28 twice; the second monster is never used |
| [GS-3870](GS-3870.md) | SR_GameServer quest | minor | QNO_EU_HWAN_1_1 shows the "no job" text of QNO_CH_HWAN_1_1 |
| [GS-3871](GS-3871.md) | SR_GameServer quest | wrong | QNO_EU_HWAN_1_4_1 reacts to every item but the fetch item |
| [GS-3872](GS-3872.md) | SR_GameServer quest | minor | QNO_RM_SLAVE2_2 leaks the position block when the monster is missing |
| [GS-3873](GS-3873.md) | SR_GameServer quest | minor | QNO_RM_SLAVE2_2 shows the text code SN_TALK_RM_SLAVE2_2_05 |
| [GS-3890](GS-3890.md) | SR_GameServer quest | minor | QNO_WC_POTION_4 accepts with the text of QNO_WC_POTION_3 |
| [GS-3650](GS-3650.md) | SR_GameServer navmesh | wrong | The dungeon mesh loader ignores the result of the dungeon file load |
| [GS-3651](GS-3651.md) | SR_GameServer navmesh | minor | A simplified resource mesh is lost when its copy fails |
| [GS-3652](GS-3652.md) | SR_GameServer navmesh | crash | The terrain loader dereferences a missing object instance |
| [GS-3891](GS-3891.md) | SR_GameServer quest | minor | QNO_KT_SMITH_2 checks the quest data of quest ID 42 when it reopens QNO_KT_SMITH_3 |
| [GS-3892](GS-3892.md) | SR_GameServer quest | minor | The Qin-Shi tomb treasure boxes skip the key check when FindEmptySlotNum gives 0 or 1 |
| [GS-4100](GS-4100.md) | SR_GameServer temple | minor | The 0x3CDE temple gate notice leaks on the paths that do not send it |
| [GS-4101](GS-4101.md) | SR_GameServer temple | crash | The 0x3CDE handler reads the code name of a world row it did not check for NULL |
| [GS-4120](GS-4120.md) | SR_GameServer siege | minor | The forged item insert log passes the 64-bit character ID for one %d |
| [GS-3910](GS-3910.md) | SR_GameServer quest | wrong | QNO_EU_FERRY2_1 gives the reward item by an unchecked answer index |
| [GS-3911](GS-3911.md) | SR_GameServer quest | minor | THIEF_5 drop passes a NULL code name to GetQuestIDByCodeName for a choice other than 0 / 1 / 2 |
| [GS-3912](GS-3912.md) | SR_GameServer quest | crash | QNO_CA_TREASURE_5 item use registers the timer on an untested spawn result |
| [GS-3930](GS-3930.md) | SR_GameServer quest | wrong | QTUTORIAL2_EU_5 gives the step weapon twice on the accepted page |
| [GS-3950](GS-3950.md) | SR_GameServer quest | minor | The instance quest OnEnterWorld / OnDead handlers write layer values with unwritten high DWORDs |
| [GS-3951](GS-3951.md) | SR_GameServer quest | crash | QNO_RM_OLDWOMAN_6 OnUpdate step 2 messages every instance user without a NULL check |
| [GS-3970](GS-3970.md) | SR_GameServer quest | wrong | The TQ OnDeadForGeneral4 handlers attach the teleport inside the user loop |
| [GS-3971](GS-3971.md) | SR_GameServer quest | crash | The TQ four-general OnUpdate messages the users of time stages 0 / 1 without a NULL check |
| [GS-3972](GS-3972.md) | SR_GameServer quest | wrong | The TQ four-general OnUpdate keeps its all-dead flag in _MobKillTime |
| [GS-3973](GS-3973.md) | SR_GameServer quest | crash | QNO_TQ_BAEKRYEOUNG_14 OnUpdate uses spawn results and a reference row without NULL checks |
| [GS-3974](GS-3974.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYEOUNG_14 OnUpdate adds the elapsed time to the next sweep time |
| [GS-3975](GS-3975.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYEOUNG_14 OnUpdate time-out messages the player once per user |
| [GS-3990](GS-3990.md) | SR_GameServer quest | crash | The Hwan ghost instance OnUpdate spawns the ghost without its reference row |
| [GS-3991](GS-3991.md) | SR_GameServer quest | crash | QNO_CH_HWAN_2_1 OnDeadForSoldier_2_2 uses the killer without a NULL check |
| [GS-3992](GS-3992.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYOUNG_17 OnDeadForWhiteSnake counts the dungeon stage and attaches the teleport once per user |
| [GS-3993](GS-3993.md) | SR_GameServer quest | wrong | QNO_TQ_BAEKRYOUNG_17 OnUpdate takes the all-dead flag for a kill and moves the party on |
| [GS-3994](GS-3994.md) | SR_GameServer quest | crash | QNO_TQ_BAEKRYOUNG_17 OnDeadForWhiteSnake uses the killer without a NULL check |
| [GS-3995](GS-3995.md) | SR_GameServer quest | wrong | The Hwan soldier OnUpdate end check stops at the first user that keeps the instance |
| [GS-3996](GS-3996.md) | SR_GameServer quest | crash | The Hwan soldier OnUpdate spawns a soldier without its reference row |
| [GS-4010](GS-4010.md) | SR_GameServer quest rewards | minor | The quest reward destructor frees its items only when the maps are empty |
| [CL-0969](CL-0969.md) | sro_client CResourceMgr | leak | CreateCompoundFromResource leaks the compound when +0xA4 init fails |
| [CL-0970](CL-0970.md) | sro_client CResourceMgr | crash | The vertex-buffer creators use a null allocation as receiver and leak on failed init |
| [CL-0971](CL-0971.md) | sro_client CResourceMgr | crash | The index-buffer creators use a null allocation as receiver and leak on failed init |
| [CL-0972](CL-0972.md) | sro_client CClientProcess | crash | The handler table overreads for opcode 0xFFFF |
| [CL-0973](CL-0973.md) | sro_client CClientProcess | wrong | Initialize reports success even when the timer fails |
| [CL-0974](CL-0974.md) | sro_client CClientProcess | crash | OnMsg_1004 progress divide has no zero-size guard |
| [CL-0975](CL-0975.md) | sro_client CClientProcess | crash | OnMsg_1005 progress divide has no zero-count guard |
| [CL-0976](CL-0976.md) | sro_client CClientProcess | wrong | OnMsg_600D mishandles out-of-order massive parts |
| [CL-0977](CL-0977.md) | sro_client CClientProcess | wrong | OnMsg_200F notifies through a buggy peer removal |
| [CL-0978](CL-0978.md) | sro_client CClientProcess | crash | OnMsg_2013 dereferences the message with no null guard |
| [CL-0979](CL-0979.md) | sro_client CRTModSet | leak | CreateAndAttachModifier leaks the modifier when the list-node allocation throws |
| [CL-0980](CL-0980.md) | sro_client CObjChild | hang | DisableFirstMatchingEntry can spin on a malformed list |
| [CL-0981](CL-0981.md) | sro_client CGEffSoundBody | uninit-read | SetMasterVolume/StopMusic return an uninitialized value on the no-op path |
| [CL-0982](CL-0982.md) | sro_client CGWnd | hang / uninit-read | DispatchEnabledPhases recurses forever on a bare CGWnd and returns uninitialized on the disabled path |
| [CL-0983](CL-0983.md) | sro_client CPMLLayer | uninit-read | PopFontStyle/PopSpacingStyle return an uninitialized pointer when the stack is empty |
| [CL-0984](CL-0984.md) | sro_client CLinkedScroll | uninit-read | SetScrollBar returns an uninitialized value when the current and new bars are both null |
| [CL-0985](CL-0985.md) | sro_client CBufRender | robustness/leak | BeginRendering/EndRendering ignore graphics failures and never roll back |
| [CL-0987](CL-0987.md) | sro_client CPartyRegDataMgr | minor | Destructor leaks the pooled CPartyRegData registration values (only ClearRegistrations deletes them) |
