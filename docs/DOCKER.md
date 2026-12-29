# The servers in Docker

`docker/` runs the [Linux servers](LINUX.md) as containers: the certification server, GlobalManager,
FarmManager, MachineManager, DownloadServer, GatewayServer, SR_ShardManager, AgentServer and
SR_GameServer. The SQL Server is not part of it: the containers use the one you have.

It works on a Linux machine with Docker Engine, and on Windows with Docker Desktop. What was tested is
in [State](#state).

## Before the first start

You need

- Docker 25 or later with Compose 2.24 or later, x86-64;
- the server folder of Windows: `Server.cfg`, `Data`, `Map`, `Script`, `regioninfo.txt` and the rest;
- the vSRO databases, the certification database included, with the fixes of [sql/](../sql/README.md).

**1. The SQL Server must take TCP connections and SQL logins.** Windows logins do not work from a
container. In *SQL Server Configuration Manager*, *Protocols* of the instance:

1. enable **TCP/IP**;
2. in its properties, *IP Addresses*, *IPAll*: empty *TCP Dynamic Ports*, set *TCP Port* to `1433` (another
   free port if a second instance has it);
3. restart the instance, and allow the port in the firewall when the SQL Server is on another machine.

The login of the connection strings needs *SQL Server and Windows Authentication mode* (properties of the
server in Management Studio, *Security*).

**2. The connection strings.** Those in the tables `Division`, `Farm` and `Shard` of the certification
database stay as they are when they have the form

```
DRIVER={SQL Server};SERVER=MYPC\VSRO;UID=...;PWD=...;DATABASE=...
```

`SERVER=` may be `.`, `(local)`, `localhost`, `MYPC` or `PUBLIC_IP`, each with or without `\INSTANCE`: all
lead to the database of `DB_HOST` and `DB_PORT`. `MYPC` is `DB_NAME` in `.env`. Two forms do not work and have to be
changed: `Trusted_Connection=yes` (no Windows login) and a port other than 1433 (inside the
containers it is always 1433; the real one is in `DB_PORT`).

**3. The addresses** stay too. The containers take the `PublicIP` and `PrivateIP` that `ServerMachine`
has for this machine, so `Server.cfg` and the database can be the same as on Windows.

## Start

```
cd docker
cp .env.example .env          # Windows: copy .env.example .env
```

Fill in `.env`. These lines have no useful default:

| Line | Value |
|---|---|
| `SERVER_DIR` | the server folder. It is only read |
| `PUBLIC_IP`, `PRIVATE_IP` | `PublicIP` and `PrivateIP` of `ServerMachine` (`PRIVATE_IP` empty: the same) |
| `DB_HOST`, `DB_PORT` | where the SQL Server is. The same machine is `host.docker.internal`, not `localhost` and not `PUBLIC_IP` |
| `DB_NAME` | the name after `SERVER=` in the connection strings, without `\INSTANCE`. Only for the name of a computer; leave it for `.`, `(local)` or an address |
| `CERTIFICATION_DB` | connection string of the certification database |
| `ACCOUNT_DB` | connection string of the account database. The billing pages read the silk of the players there |
| `SILK_DATA_HASH_KEY` | any text of your own; the certification server and SR_GameServer both get it, also in place of a key in `Server.cfg` |
| `..._PORT` | `BindPort` of the servers in `ServerBody`. A wrong `GLOBAL_PORT` or `FARM_PORT` stops the start at that server |
| `CODEPAGE` | the ANSI code page of the Windows machine the servers ran on: `1252`, `1258` (Vietnamese), `949` (Korean), ... |

Stop the Windows servers first: they use the same ports, and two farms must not work on one database.

```
docker compose up -d --build
docker compose ps
```

The first build downloads the release named in `docker/Dockerfile` and checks its SHA-256. The servers start in
the order of the certification tree. SR_GameServer needs some minutes for `Data`, most of all from a Windows drive;
`docker compose logs -f game` ends with *SR_GameServer is initialized successfully*.

At the end [put the servers in service](#in-service-with-and-without-the-smc): until then no player can join.

Players need the ports 15779 (gateway), 15881 (download) and 15884 (agent) of `PUBLIC_IP`, TCP.

## In service, with and without the SMC

`docker compose` starts the programs. Taking players is a second step, after every start: wait for *SR_GameServer
is initialized successfully* in `docker compose logs -f game`, then set the shard manager, the game server, the
agents and the gateway in service.

**With the SMC.** It is a Windows program, but the servers may be on another machine, a Linux one too:

1. `SMC_BIND_IP` in `docker/.env`: the address of the server machine that the SMC connects to. Then
   `docker compose up -d`.
2. `ServiceManager.cfg` of the SMC: `DivisionManager "<that address>",15880`.

**With the script**, where there is no Windows. It needs Python 3 and this repository, and an SMC account:

```
python3 tests/service_manager.py in 8,7,9,4 --manager <SMC_BIND_IP>:15880 --id <account> --pw <password>
```

`in` puts in service, `out` takes out. The numbers are the `ID`s in `ServerBody`: here AgentServer,
SR_ShardManager, SR_GameServer and GatewayServer; add that of a second AgentServer. The script does nothing else of
the SMC (characters, punishments, notices, patches).

**Port 15880 must not be open to the internet**: the GlobalManager checks the account and not the address. On
a rented server leave `SMC_BIND_IP=127.0.0.1` and use a tunnel from the Windows PC, with
`DivisionManager "127.0.0.1",15880` in the SMC:

```
ssh -L 15880:127.0.0.1:15880 user@server
```

## Moving to another machine

A new machine has another address. Change it in

- `docker/.env`: `PUBLIC_IP`, `PRIVATE_IP`, `PUBLIC_IP_2`, `SMC_BIND_IP`, and `DB_HOST` when the SQL Server stays behind;
- `Server.cfg`: the `Certification` lines, `BILLING_SERVER_URL`, `CREST_FTP_URL`;
- the table `ServerMachine` of the certification database: `PublicIP`, `PrivateIP`;
- the game client, and `ServiceManager.cfg` of the SMC.

## A second AgentServer

For a certification database that has a second `ServerMachine` with a MachineManager and an AgentServer:

```
COMPOSE_PROFILES=agent2
PUBLIC_IP_2=192.168.1.11      # PublicIP of that machine; PrivateIP has to be the same
AGENT_PORT_2=16884            # BindPort of its AgentServer
```

`PUBLIC_IP_2` has to be an address of the same computer. This adds the services `net2`, `machine2` and `agent2`; they run in
`RUN_DIR/MachineManager_2` and `RUN_DIR/AgentServer_2`. Without the line these servers are only
missing from the farm.

## Daily use

| | |
|---|---|
| State | `docker compose ps` |
| Output of a server | `docker compose logs -f agent` |
| Restart a server | `docker compose restart agent` |
| Restart SR_ShardManager | `docker compose restart shard game`: SR_GameServer has to start again with it |
| Stop | `docker compose stop` |
| Start again | `docker compose up -d` |
| Remove the containers | `docker compose down`. The files in `RUN_DIR` stay |

The services are `net`, `certification`, `global`, `farm`, `machine`, `download`, `gateway`, `shard`,
`agent` and `game`.

A stop is an orderly one: the servers save their data as with `quit`. SR_ShardManager may take 45 seconds, and
SR_GameServer first finishes loading when it is stopped during the start. Compose waits up to 5 minutes. Do not use `docker kill`.

**After a change**

- of `Server.cfg` or a file of the server folder: `docker compose restart <service>`;
- of `.env`: `docker compose up -d`;
- of the version (`OPENVSRO_VERSION` and `OPENVSRO_SHA256` in `docker/Dockerfile`):
  `docker compose up -d --build`.

**Files.** Every server runs in its own folder `RUN_DIR/<program>` (default `docker/run`): the program, links to the
server folder, its logs and crash files. Two folders hold data to back up:
`SR_ShardManager/Crest` and `DownloadServer/download_files`. They start as a copy of those in the server
folder; files added there later are copied at the next start, existing ones are not replaced.

`RUN_DIR/*/Server.cfg` and `.env` have passwords. Git ignores `.env` and `docker/run`.

**Programs from this checkout** instead of a release: `SERVERS=source` in `.env`, then
`docker compose up -d --build`.

## How it works

- **One network.** The certification system knows a server by its address, and the servers of one machine
  expect each other at one address. So all containers share the network of the service `net`. It has
  `PUBLIC_IP` and `PRIVATE_IP` as its own addresses (this is what `NET_ADMIN` is for), and
  it alone publishes the ports.
- **The second machine** has a network of its own, `net2`, because a server runs only once per network. The two reach
  each other at `PUBLIC_IP` and `PUBLIC_IP_2` over the network of Docker.
- **The database.** Because `PUBLIC_IP` is a container address there, the real machine is not reachable
  under it. `net` listens on port 1433, passes the connections on to `DB_HOST:DB_PORT`, and answers for the
  SQL Server Browser (UDP 1434), so that `HOST\INSTANCE` works.
- **`Server.cfg`.** `entrypoint.sh` writes it at every start: first `PublicIP`, `IBUVEnabled "0"` for the
  GatewayServer, `SilkDataHashKey` for SR_GameServer and the `Certification` block from `.env`, then your file as
  it is. The first
  line with a key counts.
- The servers run as the user `SERVER_UID`, not as root.

## Limits

- **Start and stop from the SMC do not work.** MachineManager would start a server inside its own
  container. Use `docker compose`. In service / out of service works.
- **No image code at the login and no XTrap**: there are no Linux libraries for them.
- **One shard, two AgentServers at most.** More servers need further services in `docker-compose.yml`, as
  `net2`, `machine2` and `agent2` there.
- **Docker Desktop hides the players' addresses**: the servers may see all of them with one address. IP
  bans and limits per IP are then useless, or hit everybody. Use Linux for a public server.
- When only `net` is restarted the others lose their network: use `docker compose up -d --force-recreate`.

## Problems

| What you see | Reason |
|---|---|
| `net`: *nothing answers at ...* | TCP/IP of the SQL Server is off, wrong `DB_PORT`, or the firewall |
| `net`: *DB_HOST ... is this machine* | use `host.docker.internal` |
| `certification`: *cannot connect DB* | the line above it has the text of the driver: login, name of the database, `DB_NAME` |
| *Unable to connect to data source* in another server | the connection string of `Division`, `Farm` or `Shard`; see step 2 |
| A server repeats *request server certification* | its parent is not ready: look at the log of `global` or `farm`. Or `PUBLIC_IP` is not the `PublicIP` in `ServerMachine` |
| *port is already allocated*, *bind* | a Windows server is still running on that port |
| The client gets the server list and then no connection | the client cannot reach `PUBLIC_IP` on the agent port |
| `shard` starts again and again: *BillingServer is Dead!!* | SR_ShardManager ends when `BILLING_SERVER_URL` of `Server.cfg` does not answer, as the original does. The URL is `http://<PUBLIC_IP>:<BILLING_PORT>/` |
| Players are logged out in the world: *Failed to getting silk data* | the billing pages do not reach the account database: `ACCOUNT_DB` |
| *Could not find stored procedure ...* | a script of [sql/](../sql/README.md) is missing |
| *GM cannot login from the PC that has not privileged ip* | the address at the end of the line is not in `_PrivilegedIP` of the account database. With Docker Desktop it is that of the Docker network, e.g. `172.18.0.1`, for every player: see below |
| Wrong letters in names | `CODEPAGE` |
| *Permission denied* in `RUN_DIR` (Linux) | `SERVER_UID` and `SERVER_GID` are those of `id -u` and `id -g` |

**GM login with Docker Desktop.** Add the address of the message to the account database, then
`docker compose restart gateway` and put the gateway in service again:

```sql
INSERT INTO _PrivilegedIP (IP1, IP2, IP3, IP4, IP5, IP6, IP7, IP8) VALUES (172,18,0,1, 172,18,0,1);
```

All players come from this address there, so a GM account is then protected by its password only, and everybody
counts as privileged. Do this on a test server, not on a public one. The address can change when
the Docker network is made again (`docker compose down`).

## State

Tested on Docker Desktop for Windows (Docker 29, Compose 5) with the release v0.0.36, SQL Server 2022 in a
container and the vSRO 1.188 databases:

- all nine servers certify each other and stay up, with the `Server.cfg` and the connection strings of a Windows
  server unchanged but for the login;
- `tests/service_manager.py` puts them in service; `tests/world_client.py` logs in, makes a character, walks,
  speaks and logs out;
- a second machine with its AgentServer: certified, connected, players on both agents;
- restart of a server, orderly stop of all, start again;
- the image builds with `SERVERS=release` and `SERVERS=source`.

Not tested: a Linux machine as the host, the real client and the SMC program, players from other machines, `PUBLIC_IP` and
`PRIVATE_IP` that differ, load, and the start after a reboot of the machine (look at
`docker compose ps`, then `docker compose up -d`).
