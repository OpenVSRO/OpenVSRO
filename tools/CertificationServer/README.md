# CertificationServer

Certification and billing server for the vSRO server stack, written in Rust. It replaces the
community .NET tool `Replace.Certification.exe`: it reads the same `Certification.xml`, serves
the certification protocol the server modules speak (GlobalManager and MachineManager certify
here; the other modules certify through the GlobalManager and the FarmManager), and serves the
billing pages the game servers call.

The certification server only hands out the server topology and configuration. It does not
take part in the game world.

## Build

```
cd tools\CertificationServer
cargo build --release
```

The result is a single file, `target\release\CertificationServer.exe`.

`Cargo.toml` pins tokio, mio, socket2, schannel and chrono below the versions that moved to
`windows-link`. Those versions need `dlltool.exe` on `PATH`, and the rustup
`x86_64-pc-windows-gnu` toolchain does not put it there. With the MSVC toolchain, or with
`dlltool` on `PATH`, you can raise the pins.

## Run

1. Copy `Config\Certification.example.xml` to `Config\Certification.xml` next to the exe, or use
   the existing `Certification.xml` of Replace.Certification. The format is the same.
2. Fill in the connection strings, the billing address and the white lists.
3. Start the server:

```
CertificationServer.exe                       (Config\Certification.xml next to the exe)
CertificationServer.exe D:\srv\Config\Certification.xml
CertificationServer.exe <config> --check      (load everything, print a summary, exit)
```

The configuration is looked up in this order: the path on the command line, then
`<exe dir>\Config\Certification.xml`, then `<exe dir>\Certification.xml`, then the same two paths
in the current directory.

The server listens on the `PrivateIP` of the certification body's machine and on its
`BindPort` (both from the certification tables), like the original. Start it before the
GlobalManager. Press ESC or Ctrl+C to stop it.

### SMC control center

The existing SMC ServerControl tab can start this executable as a child process, collect its
stdout/stderr in the shared SMC log, request a graceful stop, and restart only a process started by
that SMC instance. For an owned process it displays PID, uptime, exit status, executable path,
configuration argument and working directory. It reports Certification as ready only when the live
topology reports the Certification body as operating or standby; a successful `CreateProcess` call
alone is not readiness. Start All waits for this topology state and checks that configured
MachineManagers are operating before dispatching the existing dependency-aware server launch
sequence. Stop All reuses the existing ServerControl shutdown order and requests the Certification
stop only after dependent server bodies have gone offline.

The SMC verifies that the configured executable and configuration paths exist, but it does not yet
run `--check` before startup. The existing SMC topology protocol does not expose remote module PIDs,
uptime, executable/configuration paths, startup arguments, or log streams; remote configuration
editing and aggregation of module-owned log files are therefore unavailable. Start All/Stop All
also reuse the existing ServerControl scope and do not start or stop GlobalManager, FarmManager, or
MachineManager. An offline remote MachineManager must be started by its own deployment procedure
before Start All can proceed. A Certification process started outside the current SMC is not
terminated by it, and an external instance still starting before topology publication cannot
always be distinguished from an absent instance.

Configure paths in the SMC's existing `ServiceManager.cfg` using its native brace-delimited
settings syntax:

```
CertificationServer
{
    Executable "..\..\..\..\tools\CertificationServer\target\release\CertificationServer.exe"
    Configuration "..\..\..\..\tools\CertificationServer\Config\Certification.xml"
}
```

Paths are relative to the SMC executable directory. If omitted, SMC checks for the executable in
its directory and the repository's `tools\CertificationServer\target\release` and `target\debug`
locations, and checks for `Config\Certification.xml` or `Certification.xml` beside the executable,
in the crate directory for `target\release`/`target\debug`, or beside the SMC. Configure explicit
paths for deployed installations. A Certification process not started by the current SMC is shown
from topology state but is never terminated by SMC.

## Configuration

| Element | Meaning |
| --- | --- |
| `CertificationConnectionString` | ADO.NET connection string of `SRO_CERTIFICATION` |
| `Billing@IP`, `Billing@Port` | Address of the billing pages (`BILLING_SERVER_URL` of the shard) |
| `Billing/ConnectionString` | Account database (`SRO_VT_ACCOUNT`) |
| `Billing/WhitelistHosts`, `WhitelistIPs` | Clients allowed to call the pages; host names are resolved on each request |
| `Billing/SilkHashKeySource` *(extension)* | `SR_GameServer.exe`; the silk data hash key is read from it at start-up |
| `Billing/SilkHashKey` *(extension)* | The key itself, instead of the binary |
| `CertificationModule` *(extension)* | Name of this server in table `Module` (default `Certification`) |
| `Security@Mode` *(extension)* | `None` (default, the same as Replace.Certification) or `Basic` |
| `Security@ConstantsSource` *(extension)* | For `Basic`: `GatewayServer.exe` or a `SecurityConstants.inl` with the CRC seed table |
| `Listen@IP`, `Listen@Port` *(extension)* | Override of the listen address |
| `CrashReportDsn` *(extension)* | Sentry DSN for panic reports, `off` to turn them off; without it `OPENVSRO_SENTRY_DSN` (environment, then the DSN CI compiled in) - on by default in release builds |

Replace.Certification ignores the elements marked as extensions, so both tools can use one file.
Relative paths are relative to the configuration file.

The connection strings work like System.Data.SqlClient: `.` and `(local)` mean the local host,
and a named instance (`host\INSTANCE`) is resolved through the SQL Server Browser service. If
the string has no `TrustServerCertificate` setting, the server certificate is not validated.
Integrated Security is supported.

No secret constant is in the source:

* The silk hash key is read from `SR_GameServer.exe`: the string pushed at `0x6A19CE` in
  `CCgiCallForMuiltiFarmMgr::GetSilkData`.
* The CRC seed table is read from `GatewayServer.exe` at `0x4F6CD0`, or from a `.inl` file that
  `tools\gen_security_constants.py` generates.
* Each binary is identified by its SHA-256 hash before an address is read.

## What it reads and writes

`SRO_CERTIFICATION` is read once at start-up with the same queries as Replace.Certification:

```
SELECT ID, Name FROM Module
SELECT ID, Name FROM Content
SELECT ID, Name, DBConfig FROM Division
SELECT ID, DivisionID, Name, DBConfig FROM Farm
SELECT FarmID, ContentID FROM FarmContent
SELECT ID, FarmID, ContentID, Name, DBConfig, LogDBConfig, MaxUser, ShardManagerID FROM Shard
SELECT ID, DivisionID, Name, PublicIP, PrivateIP FROM ServerMachine
SELECT ID, DivisionID, FarmID, ShardID, MachineID, ModuleID, ModuleType, CertifierID, BindPort FROM ServerBody
SELECT ID, ChildID, ParentID, BindType FROM ServerCord
```

It writes to the database only when the GlobalManager relays a shard change (`0x6008` /
`0x6310`, from the SMC). The change uses `UPDATE Shard SET Name = @P1 WHERE ID = @P2` or
`UPDATE Shard SET MaxUser = ...`. A name must be 1 to 32 characters long, and the user limit
must be greater than 0.

For each silk request it calls this procedure in the account database:

```
EXEC @ReturnValue = _GetSilkDataForGameServer <JID>, @SilkOwn OUTPUT, @SilkGift OUTPUT, @Mileage OUTPUT
```

## Protocol

The server side follows `JMX_Library\BSNet` and `JMX_ServerFramework\ServerFramework` of this
repository, and the behaviour of Replace.Certification.

* **Security.** On accept, the server sends `0x5000` with the handshake options and waits for
  `0x9000`.
  * `None`: option `0x01`, plain packets.
  * `Basic`: option `0x06`. The server sends an 8-byte Blowfish key and the count and CRC seeds,
    as `CServerProcessMain::OnSessionCreated` does. It then checks the count and CRC bytes of
    every packet from the module, and decrypts packets that have the `0x8000` size flag.
* **Massive messages.** `0x600D` header `{1, WORD parts, WORD opcode}`, then parts `{0, data}`
  of up to 4089 bytes. The server reassembles incoming massive messages and splits its own
  answers.
* **`0x2001 {string module, BYTE}`** is answered with `0x2001 {"Certification", same BYTE}`. A
  module name that is not in table `Module` closes the session.
* **`0x6003 {string module, string address}`** looks for a cord to the certification body. The
  child of the cord must run the named module, must have the certification body as its
  certifier, and must have the given address on its machine for the cord's bind type (0 public,
  1 private).
  * The answer is the massive `0xA003 {1, nine record lists, 0}`, or `{2}` if no body matches.
  * Each list is `{0, (1, record)..., 2}`. The records are the packed `CERT_*`, `SERVER_BODY`
    and `SERVER_CORD` layouts of `ServerBody.h`: 65, 65, 291, 290, 6, 559, 71, 40 and 17 bytes.
* **`0x2005`** (body and cord states) is stored and logged.
* **`0x6005`** is answered with `0x2005`.
* **`0x6008`** to the certification body with `0x6310` changes the shard and is answered with
  `0xA008 {1, relay ID, 0xA310, result, shard, type, value}`. A relay with `0x631C` gets no
  answer. Every other relay gets `{2, relay ID, opcode}`.

### Differences from Replace.Certification

* The requesting body is the first record of the body list. The module takes the first record
  as its own body, so a MachineManager that certifies directly gets its own body. Replace sends
  the database order, with the certification body moved to the end.
* `0x2001` accepts every module of table `Module`. Replace accepts only `GlobalManager`, but its
  `0x6003` certifies any module.
* `0x6005` is answered in one `0x2005` with both flags, like the framework does. An unknown ID
  gets state 0. Replace throws an exception for an unknown ID.
* A failed relay carries its opcode, like the framework does. Replace writes 0.
* Billing errors get the codes the game server knows: `-1` no database connection, `-3` query
  failed, `-4` user not found, `-5` no hash key. Replace raises an exception and sends no
  answer.

## Billing pages

* `GET /billing_serverstate.asp` returns `1`.
* `GET /billing_silkdatacall.asp?JID=<n>` returns `1:<own>,<gift>,<mileage>,<md5>`.
  * The hash is the lower-case hex MD5 of `<JID>.<own>.<gift>.<mileage>.<key>`. This is the
    check in `CCgiCallForMuiltiFarmMgr::GetSilkData`.
  * Without a valid JID the page returns `-2`.
* A client that is not on a white list gets 403 with `<HTML><BODY>Access denied</BODY></HTML>`.
* Other pages get 500 with `<HTML><BODY>Unhandled Request</BODY></HTML>`.

## Logging

The log has the layout of the `NLog.config` shipped with Replace.Certification:

* **Console:** every level, `HH:mm:ss   <logger>  <level>   <message>`, coloured by level.
* **File:** Warn and above, in `<exe dir>\logs\<logger>_<yyyy-MM-dd>.log`, tab separated.

The logger names are `Program`, `CertificationManager`, `ServerInterface` and `BillingManager`.
Each module connection runs on its own task. A disconnect, a malformed packet or a failed
handshake ends only that session, with a `Session Lost` line.

## Tests

```
cargo test
```

* **Unit tests:**
  * header, string and massive layouts;
  * record sizes and field offsets against the C++ structs;
  * the handshake payload, the LFSR, the count byte and the CRC;
  * Blowfish with little-endian blocks;
  * the config parser, the billing answers and the MD5.
* **Loopback tests** (`tests\loopback.rs`): a test client speaks the module side on
  127.0.0.1, with and without `Basic` security. They cover:
  * handshake, identification, certification and rejection;
  * status updates and queries, relayed shard updates;
  * concurrent sessions and disconnects;
  * the billing pages over HTTP.

`tests\original_binaries.rs` checks the runtime extraction against your own binaries. It prints
nothing that it reads from them:

```
set VSRO_GATEWAY_EXE=...\GatewayServer.exe
set VSRO_GAMESERVER_EXE=...\SR_GameServer.exe
set VSRO_SECURITY_INL=...\JMX_Library\BSNet\security\SecurityConstantsVSRO.inl
cargo test --test original_binaries -- --ignored
```
