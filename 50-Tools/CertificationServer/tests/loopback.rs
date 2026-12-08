//! Loopback tests: a small client that speaks the module side of the certification protocol
//! (as JMX_ServerFramework CServerProcessMain and BSNet CSockStream do it) against the server
//! on 127.0.0.1, and plain HTTP requests against the billing pages.

use std::sync::Arc;
use std::time::Duration;

use certification_server::billing::{self, BillingContext, SilkData, SilkError, SilkFuture,
                                    SilkSource};
use certification_server::cert_server::{self, ServerContext};
use certification_server::config::SecurityMode;
use certification_server::massive::{self, Assembler};
use certification_server::packet::{opcode, Packet, PacketReader};
use certification_server::security::{CrcTable, HandshakeParams, Role, SecurityState};
use certification_server::topology::*;
use tokio::io::{AsyncReadExt, AsyncWriteExt};
use tokio::net::{TcpListener, TcpStream};

fn topology() -> Topology {
    let m = |id: u8, n: &str| Module { id, name: n.into() };
    let mut t = Topology {
        modules: vec![m(1, "Certification"), m(2, "GlobalManager"), m(3, "MachineManager"),
                      m(4, "GatewayServer"), m(5, "FarmManager"), m(6, "SR_ShardManager")],
        contents: vec![Content { id: 1, name: "SR".into() }],
        divisions: vec![Division { id: 1, name: "Division".into(), db_config: "DB=acc".into(),
                                   global_manager_id: 0 }],
        farms: vec![Farm { id: 1, division_id: 1, name: "Farm".into(), db_config: "DB=f".into() }],
        farm_contents: vec![FarmContent { farm_id: 1, content_id: 1 }],
        shards: vec![Shard { id: 64, farm_id: 1, content_id: 1, name: "TestShard".into(),
                             db_config: "DB=shard".into(), log_db_config: "DB=log".into(),
                             max_user: 1000, shard_manager_id: 6 }],
        machines: vec![ServerMachine { id: 1, division_id: 1, name: "Machine".into(),
                                       public_ip: "192.0.2.1".into(),
                                       private_ip: "127.0.0.1".into(), machine_manager_id: 0 }],
        bodies: Vec::new(),
        cords: Vec::new(),
        cert_module_name: "Certification".into(),
    };
    let b = |id: u16, module: u8, div: u8, farm: u8, shard: u16, certifier: u16, port: u16| {
        ServerBody { id, division_id: div, farm_id: farm, shard_id: shard, machine_id: 1,
                     module_id: module, module_type: 0, certifier_id: certifier,
                     bind_port: port, state: 0 }
    };
    t.bodies = vec![b(1, 1, 0, 0, 0, 0, 32000), b(2, 2, 1, 0, 0, 1, 15880),
                    b(3, 3, 1, 0, 0, 2, 0), b(4, 4, 1, 0, 0, 2, 15779),
                    b(5, 5, 1, 1, 0, 2, 15882), b(6, 6, 1, 1, 64, 5, 0)];
    t.cords = vec![
        ServerCord { id: 1, child_id: 2, parent_id: 1, bind_type: 1, state: 0 },
        ServerCord { id: 2, child_id: 3, parent_id: 2, bind_type: 1, state: 0 },
        ServerCord { id: 3, child_id: 4, parent_id: 2, bind_type: 1, state: 0 },
        ServerCord { id: 4, child_id: 5, parent_id: 2, bind_type: 1, state: 0 },
        ServerCord { id: 5, child_id: 6, parent_id: 5, bind_type: 1, state: 0 },
    ];
    t.finish_load().unwrap();
    t
}

/// A test seed table (reflected CRC-32 polynomial rows), not the vSRO one.
fn test_table() -> Arc<CrcTable> {
    let mut seeds = [0u32; 256];
    for (i, s) in seeds.iter_mut().enumerate() {
        let mut c = i as u32;
        for _ in 0..8 {
            c = if c & 1 != 0 { 0xEDB8_8320 ^ (c >> 1) } else { c >> 1 };
        }
        *s = c;
    }
    seeds[0] = 0x0BAD_F00D;
    Arc::new(CrcTable::from_seeds(&seeds))
}

async fn start(mode: SecurityMode, table: Option<Arc<CrcTable>>) -> (std::net::SocketAddr,
                                                                     Arc<ServerContext>) {
    let listener = TcpListener::bind("127.0.0.1:0").await.unwrap();
    let addr = listener.local_addr().unwrap();
    let ctx = Arc::new(ServerContext::new(topology(), mode, table, None));
    tokio::spawn(cert_server::run(listener, ctx.clone()));
    (addr, ctx)
}

/// The module side of a session.
struct ModuleClient {
    stream: TcpStream,
    security: SecurityState,
    assembler: Assembler,
}

impl ModuleClient {
    async fn connect(addr: std::net::SocketAddr, table: Option<Arc<CrcTable>>) -> Self {
        let stream = TcpStream::connect(addr).await.unwrap();
        let mut c = ModuleClient { stream, security: SecurityState::new(Role::Connected),
                                   assembler: Assembler::default() };
        // First 0x5000: the options; the client applies them and answers 0x9000 signed.
        let hello = c.read_raw().await.expect("handshake");
        assert_eq!(hello.opcode, opcode::HANDSHAKE);
        let params = HandshakeParams::decode(&hello.payload).unwrap();
        c.security.apply(&params, table, None).unwrap();
        let accept = Packet::new(opcode::HANDSHAKE_ACCEPT);
        let wire = c.security.encode(&accept, true);
        c.stream.write_all(&wire).await.unwrap();
        c
    }

    async fn read_raw(&mut self) -> Option<Packet> {
        let mut size = [0u8; 2];
        let r = tokio::time::timeout(Duration::from_secs(5), self.stream.read_exact(&mut size))
            .await.expect("timeout");
        if r.is_err() {
            return None;
        }
        let field = u16::from_le_bytes(size);
        let mut wire = vec![0u8; 2 + self.security.remaining_wire_len(field)];
        wire[..2].copy_from_slice(&size);
        self.stream.read_exact(&mut wire[2..]).await.unwrap();
        Some(self.security.decode(&wire).unwrap())
    }

    async fn read(&mut self) -> Packet {
        loop {
            let p = self.read_raw().await.expect("connection closed");
            if p.opcode != opcode::MASSIVE {
                return p;
            }
            if let Some(m) = self.assembler.push(&p).unwrap() {
                return m;
            }
        }
    }

    async fn send(&mut self, p: &Packet) {
        let mut wire = Vec::new();
        if p.massive {
            for part in massive::split(p) {
                wire.extend(self.security.encode(&part, true));
            }
        } else {
            wire = self.security.encode(p, true);
        }
        self.stream.write_all(&wire).await.unwrap();
    }

    /// 0x2001 {name, 1} -> 0x2001 {certification module, 1}.
    async fn identify(&mut self, name: &str) {
        let mut p = Packet::new(opcode::MODULE_IDENTIFICATION);
        p.writer().string(name).u8(1);
        self.send(&p).await;
        let a = self.read().await;
        assert_eq!(a.opcode, opcode::MODULE_IDENTIFICATION);
        let mut r = a.reader();
        assert_eq!(r.string().unwrap(), "Certification");
        assert_eq!(r.u8().unwrap(), 1);
    }

    async fn certify(&mut self, module: &str, address: &str, encrypted: bool) -> Packet {
        let mut p = Packet::new(opcode::CERTIFICATION_REQ);
        p.encrypted = encrypted;
        p.writer().string(module).string(address);
        self.send(&p).await;
        let a = self.read().await;
        assert_eq!(a.opcode, opcode::CERTIFICATION_ACK);
        assert!(a.massive);
        a
    }
}

/// CServerProcessMain_ParseA003CertArchAndBuildTargets / ReadCertList: BYTE 0, then
/// (BYTE flag, record) until the flag is 2.
fn read_list(r: &mut PacketReader, size: usize) -> Vec<Vec<u8>> {
    let mut out = Vec::new();
    r.u8().unwrap();
    loop {
        let flag = r.u8().unwrap();
        if flag == 2 {
            return out;
        }
        assert_eq!(flag, 1);
        out.push(r.bytes(size).unwrap().to_vec());
    }
}

struct Arch {
    modules: Vec<Vec<u8>>,
    divisions: Vec<Vec<u8>>,
    shards: Vec<Vec<u8>>,
    machines: Vec<Vec<u8>>,
    bodies: Vec<Vec<u8>>,
    cords: Vec<Vec<u8>>,
}

fn parse_a003(p: &Packet) -> Option<Arch> {
    let mut r = p.reader();
    if r.u8().unwrap() == 2 {
        assert_eq!(r.remaining(), 0);
        return None;
    }
    let modules = read_list(&mut r, MODULE_SIZE);
    let _contents = read_list(&mut r, CONTENT_SIZE);
    let divisions = read_list(&mut r, DIVISION_SIZE);
    let _farms = read_list(&mut r, FARM_SIZE);
    let _farm_contents = read_list(&mut r, FARM_CONTENT_SIZE);
    let shards = read_list(&mut r, SHARD_SIZE);
    let machines = read_list(&mut r, MACHINE_SIZE);
    let bodies = read_list(&mut r, BODY_SIZE);
    let cords = read_list(&mut r, CORD_SIZE);
    assert_eq!(r.u8().unwrap(), 0, "no certification data");
    assert_eq!(r.remaining(), 0);
    Some(Arch { modules, divisions, shards, machines, bodies, cords })
}

fn word(b: &[u8], at: usize) -> u16 {
    u16::from_le_bytes([b[at], b[at + 1]])
}

fn check_global_manager_arch(a: &Arch) {
    assert_eq!(a.modules.len(), 6);
    assert_eq!(&a.modules[1][1..14], b"GlobalManager");
    // The module's own body is the first of the list (g_pSelfBody = pBody->front()).
    assert_eq!(word(&a.bodies[0], 0), 2);
    assert_eq!(word(&a.bodies[0], 12), 1, "parent: the certification body");
    assert_eq!(word(&a.bodies[0], 14), 15880);
    assert_eq!(a.bodies.len(), 6);
    // Certification body last, state Blue (5).
    let last = a.bodies.last().unwrap();
    assert_eq!(word(last, 0), 1);
    assert_eq!(u32::from_le_bytes([last[16], last[17], last[18], last[19]]), 5);
    assert_eq!(a.cords.len(), 5);
    // CERT_DIVISION +289: GlobalManager body; CERT_MACHINE +69: MachineManager body.
    assert_eq!(word(&a.divisions[0], 289), 2);
    assert_eq!(word(&a.machines[0], 69), 3);
    assert_eq!(&a.machines[0][53..62], b"127.0.0.1");
    assert_eq!(&a.shards[0][4..13], b"TestShard");
}

#[tokio::test]
async fn certifies_global_manager_without_security() {
    let (addr, _ctx) = start(SecurityMode::None, None).await;
    let mut c = ModuleClient::connect(addr, None).await;
    assert_eq!(c.security.options, 0x01);
    c.identify("GlobalManager").await;
    let a = c.certify("GlobalManager", "127.0.0.1", false).await;
    check_global_manager_arch(&parse_a003(&a).expect("certified"));
}

#[tokio::test]
async fn certifies_with_blowfish_and_count_crc() {
    let table = test_table();
    let (addr, _ctx) = start(SecurityMode::Basic, Some(table.clone())).await;
    let mut c = ModuleClient::connect(addr, Some(table)).await;
    assert_eq!(c.security.options, 0x06);
    c.identify("GlobalManager").await;
    // An encrypted request (AllocMsg(TRUE) on the module side).
    let a = c.certify("GlobalManager", "127.0.0.1", true).await;
    check_global_manager_arch(&parse_a003(&a).expect("certified"));
    // Status traffic after the certification still passes the count/CRC check.
    let mut q = Packet::massive(opcode::SERVER_STATUS_REQ);
    q.writer().u8(1).u8(0).u8(1).u16(1).u8(2);
    c.send(&q).await;
    let s = c.read().await;
    assert_eq!(s.opcode, opcode::SERVER_STATUS);
    assert_eq!(s.payload, [1, 0, 1, 1, 0, 5, 0, 0, 0, 2]);
}

#[tokio::test]
async fn rejects_unknown_address_and_module() {
    let (addr, _ctx) = start(SecurityMode::None, None).await;
    let mut c = ModuleClient::connect(addr, None).await;
    c.identify("GlobalManager").await;
    let a = c.certify("GlobalManager", "192.0.2.1", false).await;
    assert!(parse_a003(&a).is_none());
    // GatewayServer is certified by the GlobalManager, not by the certification server.
    let a = c.certify("GatewayServer", "127.0.0.1", false).await;
    assert_eq!(a.payload, [2]);
    // An unknown module name in 0x2001 closes the session.
    let mut p = Packet::new(opcode::MODULE_IDENTIFICATION);
    p.writer().string("NoSuchModule").u8(1);
    c.send(&p).await;
    assert!(c.read_raw().await.is_none());
}

#[tokio::test]
async fn status_updates_and_queries() {
    let (addr, ctx) = start(SecurityMode::None, None).await;
    let mut c = ModuleClient::connect(addr, None).await;
    c.identify("GlobalManager").await;
    c.certify("GlobalManager", "127.0.0.1", false).await;
    // 0x2005 as OnMsg_2001 builds it: {1, 0, 1, WORD body, int state, 2}; plus a cord.
    let mut s = Packet::massive(opcode::SERVER_STATUS);
    s.writer().u8(3).u8(0).u8(1).u16(2).u32(5).u8(2).u8(0).u8(1).u32(1).u32(2).u8(2);
    c.send(&s).await;
    // 0x6005 {3, 0, (1, WORD)..., 2, 0, (1, DWORD)..., 2}
    let mut q = Packet::massive(opcode::SERVER_STATUS_REQ);
    q.writer().u8(3).u8(0).u8(1).u16(2).u8(1).u16(77).u8(2).u8(0).u8(1).u32(1).u8(2);
    c.send(&q).await;
    let a = c.read().await;
    assert_eq!(a.opcode, opcode::SERVER_STATUS);
    let mut want = Packet::new(0);
    want.writer().u8(3).u8(0).u8(1).u16(2).u32(5).u8(1).u16(77).u32(0).u8(2)
        .u8(0).u8(1).u32(1).u32(2).u8(2);
    assert_eq!(a.payload, want.payload);
    assert_eq!(ctx.topology.lock().unwrap().bodies.iter().find(|b| b.id == 2).unwrap().state, 5);
}

#[tokio::test]
async fn relayed_shard_update() {
    let (addr, ctx) = start(SecurityMode::None, None).await;
    let mut c = ModuleClient::connect(addr, None).await;
    c.identify("GlobalManager").await;
    c.certify("GlobalManager", "127.0.0.1", false).await;
    // 0x6008 {relay 7, target body 1, opcode 0x6310, shard 64, type 1, max user 500}
    let mut p = Packet::new(opcode::RELAY_REQ);
    p.writer().u32(7).u16(1).u16(0x6310).u16(64).u8(1).u16(500);
    c.send(&p).await;
    let a = c.read().await;
    let mut want = Packet::new(0);
    want.writer().u8(1).u32(7).u16(0xA310).u8(1).u16(64).u8(1).u16(500);
    assert_eq!((a.opcode, a.payload), (opcode::RELAY_ACK, want.payload));
    // rename
    let mut p = Packet::new(opcode::RELAY_REQ);
    p.writer().u32(8).u16(1).u16(0x6310).u16(64).u8(0).string("NewName");
    c.send(&p).await;
    let a = c.read().await;
    let mut want = Packet::new(0);
    want.writer().u8(1).u32(8).u16(0xA310).u8(1).u16(64).u8(0).string("NewName");
    assert_eq!(a.payload, want.payload);
    {
        let t = ctx.topology.lock().unwrap();
        assert_eq!(t.shards[0].max_user, 500);
        assert_eq!(t.shards[0].name, "NewName");
    }
    // unknown shard -> result 2
    let mut p = Packet::new(opcode::RELAY_REQ);
    p.writer().u32(9).u16(1).u16(0x6310).u16(99).u8(1).u16(10);
    c.send(&p).await;
    assert_eq!(c.read().await.payload[7], 2);
    // another target body -> {2, relay ID, opcode}
    let mut p = Packet::new(opcode::RELAY_REQ);
    p.writer().u32(10).u16(5).u16(0x6310);
    c.send(&p).await;
    assert_eq!(c.read().await.payload, [2, 10, 0, 0, 0, 0x10, 0x63]);
}

#[tokio::test]
async fn several_sessions_and_disconnects() {
    let table = test_table();
    let (addr, _ctx) = start(SecurityMode::Basic, Some(table.clone())).await;
    let mut a = ModuleClient::connect(addr, Some(table.clone())).await;
    let mut b = ModuleClient::connect(addr, Some(table.clone())).await;
    a.identify("GlobalManager").await;
    b.identify("MachineManager").await;
    // a disconnects in the middle of a request
    let mut half = Packet::new(opcode::CERTIFICATION_REQ);
    half.writer().string("GlobalManager");
    let wire = a.security.encode(&half, true);
    a.stream.write_all(&wire[..5]).await.unwrap();
    drop(a);
    // a garbage client
    let mut g = TcpStream::connect(addr).await.unwrap();
    g.write_all(&[0xFF; 64]).await.unwrap();
    drop(g);
    // b continues and a new session works
    let r = b.certify("GlobalManager", "127.0.0.1", false).await;
    check_global_manager_arch(&parse_a003(&r).unwrap());
    let mut c = ModuleClient::connect(addr, Some(table)).await;
    c.identify("GlobalManager").await;
    let r = c.certify("GlobalManager", "127.0.0.1", true).await;
    assert!(parse_a003(&r).is_some());
}

struct FixedSilk;
impl SilkSource for FixedSilk {
    fn get_silk(&self, jid: i32) -> SilkFuture<'_> {
        Box::pin(async move {
            if jid == 42 {
                Ok(SilkData { silk_own: 1234, silk_gift: 56, mileage: 7 })
            } else {
                Err(SilkError::UserNotFound(jid))
            }
        })
    }
}

async fn http_get(addr: std::net::SocketAddr, target: &str) -> (u16, String) {
    let mut s = TcpStream::connect(addr).await.unwrap();
    let req = format!("GET {} HTTP/1.1\r\nHost: {}\r\nUser-Agent: test\r\n\r\n", target, addr);
    s.write_all(req.as_bytes()).await.unwrap();
    let mut out = Vec::new();
    tokio::time::timeout(Duration::from_secs(5), s.read_to_end(&mut out)).await.unwrap().unwrap();
    let text = String::from_utf8(out).unwrap();
    let status = text[9..12].parse().unwrap();
    let body = text.split_once("\r\n\r\n").unwrap().1.to_string();
    (status, body)
}

#[tokio::test]
async fn billing_pages_over_http() {
    let listener = TcpListener::bind("127.0.0.1:0").await.unwrap();
    let addr = listener.local_addr().unwrap();
    let ctx = Arc::new(BillingContext {
        whitelist_hosts: vec!["localhost".into()],
        whitelist_ips: vec![],
        silk_hash_key: Some("TESTKEY".into()),
        source: Box::new(FixedSilk),
    });
    tokio::spawn(billing::run(listener, ctx));
    assert_eq!(http_get(addr, "/billing_serverstate.asp").await, (200, "1".into()));
    let (st, body) = http_get(addr, "/billing_silkdatacall.asp?JID=42").await;
    assert_eq!(st, 200);
    // The game server's check: MD5("%d.%d.%d.%d.%s") equals the text after the third value.
    let (code, rest) = body.split_once(':').unwrap();
    assert_eq!(code, "1");
    let v: Vec<&str> = rest.split(',').collect();
    assert_eq!(&v[..3], ["1234", "56", "7"]);
    assert_eq!(v[3], billing::md5_hex("42.1234.56.7.TESTKEY"));
    assert_eq!(http_get(addr, "/billing_silkdatacall.asp?JID=1").await.1, "-4");
    assert_eq!(http_get(addr, "/billing_silkdatacall.asp").await.1, "-2");
    assert_eq!(http_get(addr, "/nothing").await.0, 500);
}
