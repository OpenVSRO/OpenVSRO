# CertificationServer

The certification root module of the server stack, built like the other
`JMX_CommonServers` modules on the 2008 framework (window mode, framework session
security with key exchange, architecture view). It replaces the standalone
`tools\CertificationServerCpp` port and the community `Replace.Certification.exe`:
the GlobalManager (and, in topologies that certify it directly, the MachineManager)
connect to it with the framework's own certification flow, and the framework's
`CertArch_OnCertificationRequest` answers `0x6003` from the architecture loaded from
`SRO_CERTIFICATION` — exactly how the GlobalManager certifies its children. A `0x6310`
shard update relayed to this body is written back to `SRO_CERTIFICATION`.

Only bodies and cords with `Service = 1` are loaded (the in-service instances; the
extra Agent/GameServer instances carry `Service = 0`).

## Build

```
build.cmd cert
```

Produces `build\bin\CertificationServer.exe` plus a generated
`build\bin\ServerFrameworkRes.dll` (menu and architecture icons, compiled from
`res\ServerFrameworkRes.rc` — the repository ships no resource binary, and the
framework modules need the DLL next to the exe).

## Configuration: Server.cfg next to the exe

```
common
{
	certification "192.168.1.120", 32000
}

Certification
{
	CertificationDBConfig "DRIVER={SQL Server};SERVER=DESKTOP\SQLEXPRESS;DATABASE=SRO_CERTIFICATION;Trusted_Connection=Yes"
	AccountDBConfig "DRIVER={SQL Server};SERVER=DESKTOP\SQLEXPRESS;DATABASE=SRO_VT_ACCOUNT;Trusted_Connection=Yes"
	BillingIP "192.168.1.120"
	BillingPort 7020
	BillingWhitelistIPs "192.168.1.120,127.0.0.1"
	BillingWhitelistHosts "localhost"
	SilkDataHashKey "..."
}
```

Notes:

* The connection strings go to the ODBC driver named in `DRIVER=...` verbatim
  (`SQLDriverConnect`), so with this 32-bit module the driver must have a 32-bit
  build (`{SQL Server}` or `ODBC Driver 11 for SQL Server`); the named instance is
  resolved through the SQL Server Browser service.
* The `common` certification address is the address the other modules dial; this
  module listens on all interfaces on its own body's `nListenerPort`, so the two
  must agree.
* Without `SilkDataHashKey`, `billing_silkdatacall.asp` answers `-5`. The key is the
  same one the `SR_GameServer` block carries (`tools\gen_silk_constants.py` reads it
  from your game server binary).
* Without `BillingPort` the billing pages are off; without `AccountDBConfig` they
  answer `-1`.
