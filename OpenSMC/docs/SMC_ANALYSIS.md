# OpenSMC Reverse Engineering & Architecture Map

Cross-referenced between `D:\Workplace\Silkroad\OpenVSRO\DecompileDLLs\SMC\` (analyzed with Ghidra 12.2) and `OpenVSRO` server sources (`JMX_CommonServers/GlobalManager/`).

---

## 1. `SMC.exe` (`0x400000`, x86 Static MFC)
- **Original Source Paths (embedded in binary):**
  - `D:\WORK2005\JMX_CommonServers\Tools\ServiceManager\SMC\ServerArchitecture.cpp` (`0x494f00`)
  - `D:\WORK2005\JMX_CommonServers\Tools\ServiceManager\Framework\MassiveMsg.cpp` (`0x496b18`)
  - `D:\WORK2005\JMX_Library\BSLib\thread\threadmanager.cpp` (`0x4968cc`)

### Key Functions
| Address | Name / Role | Details |
| :--- | :--- | :--- |
| `0x4014c0` | `CPluginLoader::LoadAll` | Scans `.\SMPlugins\*.dll`, strips `d.dll`, checks `SMC_Plugin_<Name>` permission, calls `GetProcAddress(..., "?CreatePlugin@@YA_NPAUsPluginCreateInfo@@@Z")`, gets tab `HWND` via `IPlugin` vtable `+0x08` (`FUN_0044fd30`). |
| `0x404150` | `CLoginDlg::OnOK` | Reads controls `1000` (ID), `1001` (Password), and `1002` (Key) from the login dialog (`0x66`). |
| `0x421920` | `WinMain` | Shows `CLoginDlg`; hashes `Password` (`DAT_004ed4d4`) and `Key` (`DAT_004ed5d8`) with `CMD5` (`0x438a10`/`0x438a20`/`0x438a30`, lowercase `%02x` 32-char hex) while keeping `Username` raw (`DAT_004ed3d0`), then opens main window (`0x4011c0`). |
| `0x421ca0` | `LoadServiceManagerCfg` | Parses `ServiceManager.cfg`: `SMC { DivisionManager "IP",Port; ApplyAutoStartService 0|1 }` and other `<Section> { <Key> <Value> }` blocks into `ServerArchitecture`. |
| `0x422da0` | `InitNetworkAndConnect` | Initializes `IBSNet` (`DAT_004ed008`), registers `CSMProcess` (`0x495308`) as proactor (`RegisterProactor`), starts proactor worker (`StartProactorWorkers`), connects to `DivisionManager` (`DAT_004ed2c4`, `DAT_004ed3c8`). |
| `0x4231d0` | `InitBSNetParam` | Initializes `BSNET_INIT_PARAM` and sets `pfnDumpMsgPool = 0x423350`. |
| `0x423370` | `CSMProcess::CreateObject` | Allocates `0x40054` bytes, calls `CProcess` ctor `0x4242c0` and installs `CSMProcess::vftable`. |
| `0x423da0` | `OnLoginCompleted` | Calls `FUN_00405910` (`BuildServerArchitectureInfo`), logs `"server manager login completed"`, calls `FUN_00450840` to open main UI and load plugins. |
| `0x405910` | `BuildServerArchitectureInfo` | Matches `ServerFramework/ServerBody.h` & `CertArch.h` 1:1 (`CERT_CONTENT` `0x41`, `CERT_MODULE` `0x41`, `CERT_DIVISION` `0x123`, `CERT_FARM` `0x122`, `CERT_FARM_CONTENT` `0x06`, `CERT_SHARD` `0x22F`, `CERT_MACHINE` `0x47`, `SERVER_BODY` `0x28`, `SERVER_CORD` `0x11`). |
| `0x406750` | `ParseCertificationData` | Matches `ServerFramework/CertData.h` 1:1 (`CERT_DATA_GROUP` `0x121`, `CERT_DATA_SETTING` `0x144`, `CERT_DATA_GROUP_IP` `5`). |
| `0x4088f0` | `ResetUserSecurity` | Stores `bySecurity` into `DAT_004ed1b0` and clears allowed security description set `DAT_004ed1a8`. |
| `0x4242c0` | `CServiceObject::CServiceObject` | Base class of `CSMProcess` (`CBase` -> `CServiceObject` -> `CSMProcess`). |

### `GlobalManager` <-> `SMC` Protocol (`ServiceManagerAccount.cpp`)
- **`0x5000` / `0x9000`**: `BSNet` security handshake (`SECURITY_OPT_BLOWFISH | SECURITY_OPT_COUNT_CRC | SECURITY_OPT_KEY_EXCHANGE`, Diffie-Hellman two-step proof `CKeyRepicient`, then signed `0x9000` accept).
- **`0x2001`**: Module identification: `SMC.exe` (`0x423770` -> `0x49531c`) sends `{ string "ServiceManager", BYTE 0 }`; waits (`0x423960`) for server `{ string "GlobalManager", BYTE }`.
- **`0x7001` -> `0xB001` (`CMassiveMsg` `0x600D`)**: SMC Login `{ string ID, string MD5(Password), string MD5(Key), DWORD 24 }` (`CMD5` lowercase `%02x` 32-char hex from `0x421920`/`0x438a30`; `0x18` at `0x423abb`) -> `{ 1, bySecurity, byDivisionID, CertData (CERT_DATA_GROUP, CERT_DATA_SETTING, CERT_DATA_GROUP_IP) }` or `{ 2, error (1..4) }`.
- **`0x7002` -> `0xB002` (`CMassiveMsg` `0x600D`)**: Request `ServerArchitecture` 9 record lists (each terminated by `BYTE 0`, records prefixed by `BYTE 1`).
- **`0x2002` / `0x7204` -> `0xB204`**: Keepalive and 5-second user/shard stats query `{ BYTE division, DWORD users, DWORD daily, DWORD total, BYTE shardCount, [WORD shardID, WORD curUsers]... }`.

### `CSMProcess` (`0x495308`, `sizeof = 0x40054`, `vftable = 0x4954ac`)
- **VTable Slots:**
  - `0`: `0x423500` (`GetRuntimeClass`)
  - `1`: `0x423430` (`~CSMProcess`)
  - `2`: `0x423550` (`OnCreate` — initializes 65535-slot opcode table at `this + 0x4c`)
  - `3`: `0x4235f0` (`OnConnect` / proactor pump loop)
  - `4`: `0x423670` (`OnDisconnect`)
  - `5`: `0x424190` (`OnMsg`)
  - `8`: `0x4238a0` (`OnConnectionClosed` -> posts `0x4f2`, logs `"connection closed"`)
- **Registered Opcode Handlers (`this + 0x4c + opcode * 4`):**
  - `0x1001` -> `0x424170`
  - `0x1002` -> `0x424100`
  - `0x1003` -> `0x424120`
  - `0x2001` -> `0x424150`
  - `0x2007` -> `0x424180`
  - `0x600D` -> `0x424110` -> `0x423de0` (`CMassiveMsg`: `bStart=1` reads `[WORD count][WORD innerOpcode]`; `bStart=0` appends chunk; dispatches to `this + innerOpcode * 4 + 0x4c`)
  - `0xB001` -> `0x424130` -> `0x423c80` (Login response: `1`=OK -> reads security/division -> sends `0x7002`; `2`=Error -> fatal error & `WM_CLOSE`)
  - `0xB002` -> `0x424160` -> `0x423da0` (`ServerArchitecture` response -> `BuildServerArchitectureInfo`)
  - `0xB203` -> `0x4240f0` -> `0x423ee0` (Relayed server message -> `PostMessageA(hWnd, 0x4f0, ...)`)

- **`CServerArchitecture` (`0x4ed010`, `vftable = 0x495044`):**
  - `+0x00` `0x407880`: `FindModuleByName`
  - `+0x04` `0x407820`: `FindModuleById`
  - `+0x08` `0x4079e0`: `FindMachine`
  - `+0x0C` `0x407a40`: `FindBody`
  - `+0x10` `0x407aa0`: `FindBodyPing`
  - `+0x14` `0x407b00`: `FindCord`
  - `+0x18` `0x4080b0`: `GetDivisionStats(byDivID)` (`16` bytes: `dwUsers`, `nOnline`, `dwDailyVisited`, `dwTotalVisited`)
  - `+0x1C` `0x408110`: `GetShardStats(wShardID)` (`20` bytes: `curUsers`, `activeChar`, `agentPassiveClient`, reserved, `nOnline` at `+0x10`)
  - `+0x20` `0x408610`: `GetMachinePerf(dwMachineID)` (`sMachinePerfStats`)
  - `+0x24` `0x408670`: `FindShard(wShardID)`
  - `+0x5C` `0x408170`: updates division & shard online flags (`+0x60` `0x408190` & `+0x64` `0x408300`) on `0x2005`
  - `+0x68` `0x4084e0`: `CountCordsForBody` (`dwStatus == 0 || dwStatus == 5` counted as disconnected; others counted as connected)
- **`0x2005` & `0xB204` Parsers (`0x407b60`, `0x407c90`):**
  - `0x407b60` (`0x2005`): parses `bFlags & 1` (`wBodyID`, `nState` -> `SERVER_BODY+0x10`, then calls `vtable + 0x5C`) and `bFlags & 2` (`dwCordID`, `dwStatus` -> `SERVER_CORD+9`).
  - `0x407c90` (`0xB204`): reads `BYTE divisionID`, `DWORD users`, `DWORD dailyVisited`, `DWORD totalVisited`, `BYTE shardCount`, `[WORD shardID, WORD curUsers]...`.
- **`CLogWindow` (`0x4011c0`, `0x404390`, `0x404440`, `0x404460`, `0x45ef10`):**
  - `0.8f` (`0x3f4ccccd`) vertical split: `TabControl` top 80%, `SysListView32` (`WS_EX_CLIENTEDGE`, `0x50000005`, ext style `0x130`) bottom 20%.
  - Columns: `Type` (`60`), `Log` (`360`), `Time` (`150`).
  - Severity (`0x404440` -> `0x4aa86c`): `(dwFlags >> 24)` -> `0: "notify"`, `1: "warnning"`, `2: "fatal"`, `>=3: "unknown"`.
  - Timestamp format: `"%04d/%02d/%02d - %02d:%02d:%02d %03d"` (`GetLocalTime`).

---

## 2. `MailSender.dll` (`24 KB`)
- **Exports (1):**
  - `SendMail` (`0x100010b0`): COM Automation via `Outlook.Application` -> `CreateItem(0)` -> sets `To`, `Subject`, `Body`, `Attachments.Add` -> `Send()`.

---

## 3. `VerData.dll` (`77 KB`)
- **Exports (5):**
  - `VDDLL_GetFileExtList` (`0x10001000`)
  - `VDDLL_GetFileExtVersion` (`0x100010e0`)
  - `VDDLL_GetFileVersion` (`0x10001170`): Reads 12-byte `JMXV` header (`0x4A4D5856`) and returns 4-byte version.
  - `VDDLL_GetPakName` (`0x100013a0`): 5 Pak names (`Data`, `Map`, `Media`, `Music`, `Particles`).
  - `VDDLL_GetPathName` (`0x10001400`): Returns `1`.
- **Tables:** `0x1000ba24` (5 Pak names), `0x1000ba50` (32 extension entries with exact descriptions and version integers).

---

## 4. `CommonGuiControl.dll` (`598 KB`)
- **Exports (28):** `CAlarmWindow` class (`sizeof` + `StartAlarm` `0x100013a0`, `OnTimer` `0x100012f0`, `Beep` at `+0x20`/`+0x24`, `ListView` helpers).
- **Resources:** `OpenSMC/res/CommonGuiControl.res` (`531,716` bytes).

---

## 5. `SMPlugins\ServerControl.dll` (`962 KB`)
- **Exports (1):** `?CreatePlugin@@YA_NPAUsPluginCreateInfo@@@Z` (`0x10010eb0`).
- **Init (`0x10010fe0` -> `0x10011140`):**
  - Sets `param_1[7] = this`, copies `"ServerControl"` to `param_1[8]`.
  - Creates `"ServerControlWindow"`, initializes 3 list/tree controls (`0x10018310`), installs 65535-slot opcode dispatch table at `this + 0x24c`.
  - Starts 5s refresh timer (`ID=0x101`) and sends `0x7012` to query shard service status.
- **Registered Opcode Handlers (`this + 0x24c + opcode * 4`):**
  - `0x2005` -> `0x10011640`
  - `0x8014` -> `0x100124d0`
  - `0xB005` -> `0x10011380`
  - `0xB006` -> `0x10011660`
  - `0xB007` -> `0x100117c0`
  - `0xB008` -> `0x10011a80`
  - `0xB009` -> `0x10011bf0`
  - `0xB010` -> `0x10011f60`
  - `0xB011` -> `0x100123f0`
  - `0xB012` -> `0x10012170`
  - `0xB202` -> `0x10011e30`
  - `0xB205` -> `0x10011ee0`
  - `0xB308` -> `0x10011920`
- **`sPluginCreateInfo` (`0x4014c0` / `0x10010eb0`):** 40-byte struct (`hParentWnd`, `pNet`, `pServerArch`, `pAppConfig`, `nMode`, `hAppModule`, `hPluginModule`, `pOutPlugin`, `pszOutName`, `pfnLog`); see Section 6 for full byte-level ABI.
- **`CLogWindow` (`SMC.exe` `0x4011c0`, `0x404390`, `0x404460`):** `0.8f` vertical split (TabControl top 80%, `SysListView32` `Type | Log | Time` bottom 20% with `"notify"`/`"warnning"`/`"fatal"`/`"unknown"`).
- **`CServerArchitecture` (`0x408190`, `0x408300`, `0x4084e0`):** `Common` online status excludes `MachineManager` and `Certification`; `CountCordsForBody` counts `dwStatus != 0 && dwStatus != 5` as connected.
- **Opcodes & Payloads:**
  - `0x7005` / `0xB005`: Ping body `{ WORD wBodyID }` -> `{ result, wBodyID, DWORD elapsedMs }`.
  - `0x7006` / `0xB006`: Launch process via `MachineManager` `{ WORD wBodyID }`.
  - `0x7007` / `0xB007`: Graceful shutdown via `MachineManager` `{ WORD wBodyID }`.
  - `0x7308` / `0xB308`: Direct body stop (`0x631D`) `{ WORD wBodyID }`.
  - `0x7008` / `0xB008`: Operate Service `{ BYTE op (1=Operating, 2=Examine), WORD wBodyID }`.
  - `0x7009` / `0xB009`: Query status / MachineManager CPU+Mem perf stats `{ WORD wBodyID }` -> `{ 1, wBodyID, 8 DWORDs (cpu/mem val,min,max,mean) }`.
  - `0x7010` / `0xB010`: Change Shard setting `{ WORD wShardID, BYTE type (0=Name, 1=MaxUser), string/WORD }`.
  - `0x7011` / `0xB011`: Change Shard ServiceType `{ WORD wShardID, BYTE type (0=Operating, 1=Examine, 2=Hidden) }`.
  - `0x7012` / `0xB012`: Query all Shard ServiceTypes `{ 1, [1, WORD wShardID, BYTE type]..., 0 }`.
  - `0x4014` / `0x8014`: Suspected users (`SuspectedUserJID.txt`: `0=Register`, `1=Unregister`, `2=Show`).
  - `0x7202` / `0xB202`, `0x7205` / `0xB205`: GatewayServer notify & Reload Franchise IPs.
- **Visuals & Layout (`0x10011140`, `0x100112d0`, `0x10004140`..`0x10005700`):**
  - `ServerControlWindow` hosts `ArchitectureView` offscreen GDI canvas only (no top toolbar/summary, no `Module|IP|State|Machine` ListView, no EditBox; logs route to `SMC.exe` via `pfnLog`).
  - **Cards:**
    - `Common`: initial `(10, 10)`, `w=180`, `headerH=80`, `collapsedH=60`, `rowH=70`, `bg=RGB(200,200,200)`, `headerBg=RGB(120,120,120)`, title `"^3Common[^0%s^3]"` / `"Common[%s]"`; excludes `MachineManager` & `Certification` (`0x10007510`); stats gated by `Detail_Statistics` (`0x1b8`): `"Content User : ^4%04d"`, `"Daily Visited User : ^4%04d"`, `"Total Visited User : ^4%04d"`.
    - `Shard`: initial `x=200`, stride `190`, `y=10`, `w=180`, `headerH=80`, `collapsedH=60`, `rowH=70`, `bg=RGB(200,200,255)` (`0xffc8c8`), `headerBg=RGB(120,120,140)` (`0x8c7878`), title `"^3Shard[^0%d^3][^0%s^3]"` / `"Shard[%s]"`; `"Service Type : %s"` (`0="^4Operating"`, `1="^2Examine"`, `2="^5Hidden"`); `Detail_Statistics`: `"Shard User : ^4%04d ^0/ %04d"`, `"Active Character : ^4%04d"`, `"Agent Passive Client : ^4%04d"`.
    - `ServerMachine`: grouped 7 per card (`[0] - [6]`), `w=230`, stride `240`, `bg=RGB(255,255,200)` (`0xc8ffff`), `headerBg=RGB(120,120,140)`, `"count: %d"`, `"%02d:^4%s"`, offline `"MachineMgr offline"` (`0x8080` bg), online `"cpu(^2%%^0) : ^4%d^0 - %d - %d - %d"` & `"mem(^2mb^0) : ^4%03d^0 - %03d - %03d - %03d"` (`>> 20`).
    - Body row (`0x10005110`, `70px`): `32x32` icon (`+0x8c + nState * 4`), `"%02d:^%d%s"`, and for `nState == 4 || 5`: `"Faculty [%d] : %d ms"` (alert icon `106` at `+0xa4` if `pingFailCount > 5`) and `"Cord(^4%02d^0) : ^4%02d^0 - ^2%02d^0"`.
    - Global alarm deactivated banner (`0x10004d70`): blinks `"alarm deactivated !!"` every 500ms at `(0, 0)` in `24pt` red.
  - **Color Palette (`0x1005a3f8`):** `^0` `(0,0,0)`, `^1` `(180,0,180)`, `^2` `(255,0,0)`, `^3` `(128,128,128)`, `^4` `(0,0,255)`, `^5` `(255,255,255)`, `^6` `(255,0,255)`, `^7` `(255,255,0)`, `^8` `(0,128,0)`, `^9` `(134,128,5)`.
  - **Icons (`0x10004a50`):** `+0x84`: `114` (red 16x16), `+0x88`: `115` (green 16x16), `+0x8c..+0xa8`: `{ 103, 107, 109, 104, 110, 108, 106, 105 }`.
- **Context Menus & Shutdown Sequence (`0x10005e70`..`0x10006a60`, `0x10008380`):**
  - `ServerMachine`: `Hide Figure` only.
  - `Common`: `Hide Figure`, `Launch Processes [n]`, `Shutdown Processes [n]`, `Start Service`, `Stop Service`, `Refresh Franchise IP Data (PC bang)` (`SMC_Franchise_IP_Control`), `Refresh Article`.
  - `Shard`: `Hide Figure`, `Launch Processes [n]` (`+All - AutoStart Process` if `ApplyAutoStartService`), `Shutdown Processes [n]`, `Start Service`, `Stop Service`, `Disable/Enable Alarm`, `Change Name`, `Change MaxUser`, `Change Service Type -> Operating/Examine/Hidden`, `Show Suspected User`.
  - Empty Canvas: `ResetScroll`, `RearrangeFigure`, `Deactivate/Reactivate Alarm`, `Start All Service`, `Change Shard Service -> Operating/Examine`, `Launch All Server`, `Shutdown All Server`, `Register/Unregister Suspected User`, `Show : <card>`.
  - Shutdown order: shuts down `AgentServer` first, waits 4s (`"wait ^44^0 seconds for shard servers save user data safely.. "`), then shuts down remaining shard servers; `SR_GameServer` falls back to `0x7308` force-kill if still online after 60s.
- **Dialogs & Config (`ServerControl.res`, `0x10007a30` / `0x10007b90`):**
  - `Dialog 117` (`Alarm`): `1001` (`Stop`), `1008` (`Stop and No More Alarm`), `1004` (`Current Time`), `1000` (`Progress1`), `116` (`List2`), plus `WAVE 122`.
  - `Dialog 121` (`Change Shard Data`): `1009` (new Name), `1010` (new MaxUser), `1011` (old Name), `1012` (old MaxUser).
  - `Dialog 124` (`Find shard figure by shard id`): `1013` (Input Shard ID).
  - `SMC_ServerControl.cfg`: binary `DWORD version (2)`, `DWORD cardCount`, per-card (`DWORD bExpanded`, `RECT bounds`, `DWORD bVisible`, `DWORD bAlarmEnabled`), trailing `POINT scrollOffset`.
- **Resources:** `OpenSMC/res/ServerControl.res` (`570,000` bytes).

---

## 6. Complete Binary ABI & Memory Layout Reference (`SMC.exe` 1:1)

Everything verified in Ghidra 12.2 against `SMC.exe` and `SMPlugins\ServerControl.dll`, plus cross-ABI runtime tested with MSVC 2005 SP1 (`/O2 /MT`, default `_SECURE_SCL=1`).

### 6.0 Verification Status (read this first)
- **Observed directly in Ghidra (addresses/offsets reliable):**
  - Slot addresses of the three vtables: `CServerArchitecture` (`0x495044`, bytes read), `CSMNet` (`0x4951d4`, 13 slots read), `IPlugin` of `ServerControl.dll` (`0x100517d8`, 5 slots read).
  - `sPluginCreateInfo` field offsets and types (`0x4014c0`, `0x10010eb0`, `0x10010fe0`), `sSMCAppConfig` offsets `+0x104` / `+0x208` / `+0x20C` (`0x4ed2c4` / `0x4ed3c8` / `0x4ed3cc` relative to `0x4ed1c0`).
  - The twelve list getters `0x404e40..0x404ef0` (each `lea eax,[ecx+N]`: `+0x04`, `+0x10`, `+0x1C`, `+0x28`, `+0x34`, `+0x40`, `+0x4C`, `+0x58`, `+0x64`, `+0x70`, `+0x7C`, `+0x88`), `0x404f00` (`[ecx+0x190]`), `0x404f10` (`ecx+0x194`).
  - `RelayMsg` (`0x423020`): packet `0x7203`, shard manager id read from `CERT_SHARD+0x226`.
  - `IPlugin::OnMsg` (`0x10011040`) forwards only its second argument to the dispatcher.
- **Inferred from call sites, NOT confirmed by reading the function body (names may be wrong):**
  - Names of `CServerArchitecture` slots `+0x28` (a map lookup at `this+0x100` returning the value at node+0x10; which record type is unknown), `+0x5C`, `+0x60`, `+0x64`, `+0x74`, `+0x7C`, `+0x88`, and the stats struct layouts behind `+0x18` / `+0x1C` / `+0x20`.
  - Which of the two `OnMsg` arguments `SMC.exe` fills for which packet source (`0x401ad0` calls it both ways).
  - Meaning of `0x4ed6dc` (used as the security-group argument) and of the `+0x000..+0x103` region of `sSMCAppConfig`.
  - STL sizes in 6.1 are the standard VC8 layouts, not measured in the originals.
- **Runtime test (`test_abi.exe`)**: both `ServerControl.dll` files load, return a valid `IPlugin` and `HWND`. For a bare `0x2005` message the OpenSMC plugin returns `1` and the original returns `0`; the original was not tested with real payloads.

### 6.1 Compiler & STL ABI Requirements
- **Compiler / CRT:** MSVC 2005 SP1 (`toolchain\msvc8sp1`), x86, `/O2 /MT` (default `_SECURE_SCL=1`).
- **`std::list<T>` (`12` bytes):** `+0x00` `_Myproxy`/alloc, `+0x04` `_Myhead`, `+0x08` `_Mysize`.
- **`std::map<K,V>` (`12` bytes):** `+0x00` `_Myproxy`/comp, `+0x04` `_Myhead`, `+0x08` `_Mysize`.
- **`std::string` (`28` bytes):** `+0x00` `_Myproxy`, `+0x04` 16-byte SSO buffer, `+0x14` `_Mysize`, `+0x18` `_Myres` (`0x0F`).
- **`BSNet` `CMsg` (`0x107C` bytes, `JMX_Library/BSNet/Msg.h`):**
  - `+0x0034` (`52`): `m_InlineBuf[4096]`
  - `+0x1034` (`4148`): `BYTE* m_pData`
  - `+0x103C` (`4156`): `WORD m_wReadPos`
  - `+0x103E` (`4158`): `WORD m_wWritePos`
  - `+0x1048` (`4168`): `DWORD m_bReadForward`
  - `+0x1050` (`4176`): `WORD* m_pOpcode`
  - `+0x1060` (`4192`): `DWORD m_dwSessionID`

### 6.2 `SMC.exe` Key Global Addresses
| Address | Type / Role | Notes |
| :--- | :--- | :--- |
| `0x4ecffc` | `CServerArchitecture*` | Points to `&0x4ed010`; passed as `sPluginCreateInfo::pServerArch` (`+0x08`). |
| `0x4ed000` | `ISMNet*` | Points to `&0x4ed6f0`; passed as `sPluginCreateInfo::pNet` (`+0x04`). |
| `0x4ed004` | `PFN_SMCLog` | Non-variadic `void (__cdecl*)(DWORD dwTypeFlags, const char* pszText)`; passed as `+0x24`. |
| `0x4ed008` | `IBSNet*` / `CNetEngine*` | `ISMNet + 4` (`AllocMsg` `+0x48`, `FreeMsg` `+0x4C`, `SendMsg` `+0x50`). |
| `0x4ed010` | `CServerArchitecture` | Static singleton (`vftable = 0x495044`). |
| `0x4ed1c0` | `sSMCAppConfig` | Passed as `+0x0C`: `+0x000..+0x103` INI map, `+0x104` (`0x4ed2c4`) `char szDivisionIP[0x104]`, `+0x208` (`0x4ed3c8`) `WORD wDivisionPort`, `+0x20C` (`0x4ed3cc`) `BOOL bApplyAutoStartService`. |
| `0x4ed3d0` | `char[]` | Raw login Username. |
| `0x4ed4d4` | `char[]` | Lowercase 32-char hex `MD5(Password)`. |
| `0x4ed5d8` | `char[]` | Lowercase 32-char hex `MD5(Key)`. |
| `0x4ed6dc` | `BYTE` | Logged-in user security group (`bySecurity`). |
| `0x4ed6f0` | `CSMNet` | Static singleton (`vftable = 0x4951d4`). |

### 6.3 `sPluginCreateInfo` (`40` bytes / `0x28`, `SMC.exe` `0x401688`)
Exported entry point: `?CreatePlugin@@YA_NPAUsPluginCreateInfo@@@Z` (`bool __cdecl CreatePlugin(sPluginCreateInfo*)`).
| Offset | Field | Type | Notes |
| :--- | :--- | :--- | :--- |
| `+0x00` | `hParentWnd` | `HWND` | Tab parent window (`FUN_0044fd30` also calls `SetParent(hPluginWnd, hTab)`). |
| `+0x04` | `pNet` | `ISMNet*` | Stored in `ServerControl.dll` `DAT_1005b474`; `CreatePlugin` immediately calls `pNet->GetNetEngine()` (`+0x2C`) -> `_DAT_1005b47c`. |
| `+0x08` | `pServerArch` | `ISMArchProvider*` | Stored in `ServerControl.dll` `DAT_1005b470`. |
| `+0x0C` | `pAppConfig` | `sSMCAppConfig*` | Stored in `ServerControl.dll` `DAT_1005b480` (`bApplyAutoStartService` at `+0x20C`). |
| `+0x10` | `nMode` | `int` | `0` = normal; `1` rejected immediately by `ServerControl.dll` (`0x10010eb0`). |
| `+0x14` | `hAppModule` | `HINSTANCE` | `GetModuleHandleA(NULL)`. |
| `+0x18` | `hPluginModule` | `HMODULE` | DLL `HMODULE` from `LoadLibraryA` (passed to `RegisterClassExA` in `0x10011140`). |
| `+0x1C` | `pOutPlugin` | `IPlugin*` | Output: set by plugin (`param_1[7] = this`). |
| `+0x20` | `pszOutName` | `char*` | Output buffer (`0x104` bytes); `strcpy_s(..., 0x104, "ServerControl")`. |
| `+0x24` | `pfnLog` | `PFN_SMCLog` | Stored in `DAT_1005b478`; plugin helper `0x1001f320` formats via `vsprintf_s` then calls `pfnLog(dwFlags, szBuf)`. |

### 6.4 `IPlugin` VTable (`ServerControl.dll` `0x100517d8`)
| Slot | Address (`ServerControl.dll`) | Signature & Notes |
| :--- | :--- | :--- |
| `+0x00` | `0x10010fe0` | `virtual bool Init(sPluginCreateInfo* pInfo)` |
| `+0x04` | `0x10011020` | `virtual void Cleanup()` (calls `0x100112c0`; host MUST NOT `delete` plugin because original plugins return static globals like `DAT_1005b488`, and host should `DestroyWindow(GetWindowHandle())` before `FreeLibrary`). |
| `+0x08` | `0x10011030` | `virtual HWND GetWindowHandle() const` (`return *(this + 0x18)`). |
| `+0x0C` | `0x10011040` | `virtual bool OnMsg(CMsg* pGlobalMsg, CMsg* pPluginMsg)` (`SMC.exe` `0x401ad0` calls `OnMsg(pMsg, NULL)` for GlobalManager packets and `OnMsg(NULL, pMsg)` for internal/division packets; `ServerControl.dll` reads `pPluginMsg`). |
| `+0x10` | `0x10010f60` | `virtual ~IPlugin()` (scalar deleting destructor at slot 4, NOT slot 0). |

### 6.5 `ISMNet` VTable (`SMC.exe` `0x4951d4`, no virtual destructor)
| Slot | Address (`SMC.exe`) | Signature & Behavior |
| :--- | :--- | :--- |
| `+0x00` | `0x422da0` | `virtual int Start()` (returns `0` on success) |
| `+0x04` | `0x422f70` | `virtual void Stop()` |
| `+0x08` | `0x422f80` | `virtual CMsg* AllocMsg(WORD wOpcode)` |
| `+0x0C` | `0x422fa0` | `virtual void FreeMsg(CMsg* pMsg)` |
| `+0x10` | `0x422fc0` | `virtual bool SendMsg(CMsg* pMsg)` (sends, updates ping tick, **and frees `pMsg`**) |
| `+0x14` | `0x423020` | `virtual bool RelayMsg(WORD wShardID, CMsg* pMsg)` (`FindShard(wShardID)->wManagerID` (`+0x226`), `FindBody`, builds `0x7203 [WORD wBodyID][WORD innerOpcode][unread payload]`, sends, **and frees `pMsg`**) |
| `+0x18` | `0x421770` | `virtual void SetConnected(bool bConnected)` (writes byte `this+0x3E0`; verified) |
| `+0x1C` | `0x421780` | `virtual bool IsConnected() const` (reads byte `this+0x3E0`; verified) |
| `+0x20` | `0x423130` | `virtual void UpdateLastPingTick()` (`this+0x3E4 = GetTickCount()`; verified) |
| `+0x24` | `0x423150` | `virtual DWORD GetLastPingTick() const` (reads `this+0x3E4`; verified) |
| `+0x28` | `0x421790` | `virtual DWORD GetSessionHandle() const` (returns `this+0x3DC`, the value stored from the connect call in `0x422da0`; not proven to be a numeric session ID) |
| `+0x2C` | `0x4217a0` | `virtual void* GetNetEngine()` (returns `this + 4`; verified) |
| `+0x30` | `0x4217b0` | `virtual void* GetSessionHandle2()` (also returns `this+0x3DC`; same value as `+0x28`) |

### 6.6 `CServerArchitecture` / `ISMArchProvider` VTable (`SMC.exe` `0x495044`, 35 slots, no virtual destructor)
| Slot | Address (`SMC.exe`) | Signature & Notes |
| :--- | :--- | :--- |
| `+0x00` | `0x407880` | `CERT_MODULE* FindModuleByName(const char* pszName) const` |
| `+0x04` | `0x407820` | `CERT_MODULE* FindModuleById(BYTE byID) const` |
| `+0x08` | `0x4079e0` | `CERT_MACHINE* FindMachine(DWORD dwMachineID) const` |
| `+0x0C` | `0x407a40` | `SERVER_BODY* FindBody(WORD wBodyID) const` |
| `+0x10` | `0x407aa0` | `DWORD GetBodyPing(WORD wBodyID) const` |
| `+0x14` | `0x407b00` | `SERVER_CORD* FindCord(DWORD dwCordID) const` |
| `+0x18` | `0x4080b0` | `sDivisionStats* GetDivisionStatsPtr(BYTE byDivisionID) const` |
| `+0x1C` | `0x408110` | `sShardStats* GetShardStatsPtr(WORD wShardID) const` |
| `+0x20` | `0x408610` | `sMachinePerfStats* GetMachinePerfPtr(DWORD dwMachineID) const` |
| `+0x24` | `0x408670` | `CERT_SHARD* FindShard(WORD wShardID) const` |
| `+0x28` | `0x4086d0` | `CERT_DIVISION* FindDivision(BYTE byID) const` |
| `+0x2C` | `0x404e40` | `const CertModuleList* GetModuleList() const` (`this + 0x04`) |
| `+0x30` | `0x404e50` | `const CertContentList* GetContentList() const` (`this + 0x10`) |
| `+0x34` | `0x404e60` | `const CertDivisionList* GetDivisionList() const` (`this + 0x1C`) |
| `+0x38` | `0x404e70` | `const CertFarmList* GetFarmList() const` (`this + 0x28`) |
| `+0x3C` | `0x404e80` | `const CertFarmContentList* GetFarmContentList() const` (`this + 0x34`) |
| `+0x40` | `0x404e90` | `const CertShardList* GetShardList() const` (`this + 0x40`) |
| `+0x44` | `0x404ea0` | `const CertMachineList* GetMachineList() const` (`this + 0x4C`) |
| `+0x48` | `0x404eb0` | `const ServerBodyList* GetBodyList() const` (`this + 0x58`) |
| `+0x4C` | `0x404ec0` | `const ServerCordList* GetCordList() const` (`this + 0x64`) |
| `+0x50` | `0x404ed0` | `const void* GetGroupList() const` (`this + 0x70`) |
| `+0x54` | `0x404ee0` | `const void* GetSettingList() const` (`this + 0x7C`) |
| `+0x58` | `0x404ef0` | `const void* GetGroupIPList() const` (`this + 0x88`) |
| `+0x5C` | `0x408170` | `UpdateOnlineStates()` (calls `+0x60` & `+0x64` on `0x2005`) |
| `+0x60` | `0x408190` | `UpdateDivisionOnlineStates()` |
| `+0x64` | `0x408300` | `UpdateShardOnlineStates()` |
| `+0x68` | `0x4084e0` | `void CountCordsForBody(WORD* pwBodyID, DWORD* pnTotal, DWORD* pnConnected, DWORD* pnDisconnected) const` (`dwStatus == 0 \|\| 5` -> disconnected) |
| `+0x6C` | `0x408760` | `bool HasSecuritySettingId(BYTE byGroupID, DWORD dwSettingID) const` |
| `+0x70` | `0x408730` | `bool HasSecuritySetting(const char* pszSettingName) const` |
| `+0x74` | `0x408880` | `Reserved74()` |
| `+0x78` | `0x404f00` | `BYTE GetSecurityLevel() const` (`*(this + 0x190)`) |
| `+0x7C` | `0x404f10` | `const void* GetUnknown7C() const` (`this + 0x194`) |
| `+0x80` | `0x408940` | `BYTE GetShardServiceType(WORD wShardID) const` (map at `this+0x1A4`; returns `1` when the shard is not in the map) |
| `+0x84` | `0x4089a0` | `void SetShardServiceType(WORD wShardID, BYTE byType)` (writes map at `this+0x1A4`; verified by decompilation, it is a setter, not a user-count getter) |
| `+0x88` | `0x408410` | `void CollectCordsForBody(WORD wBodyID, ServerCordList* pOutList) const` |
