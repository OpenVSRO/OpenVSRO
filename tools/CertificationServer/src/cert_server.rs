//! The certification listener: the server side of the BSNet session (handshake, framing,
//! massive messages) and the certification messages of CServerProcessMain / Replace.Certification
//! ServerInterface:
//!
//! * 0x2001 {string module, BYTE not certified}: module identification, answered with
//!   0x2001 {this module's name, the same byte};
//! * 0x6003 {string module, string address}: certification request, answered with the massive
//!   0xA003 (topology::certification_answer);
//! * 0x2005 (massive): body / cord states of the peer, stored and logged;
//! * 0x6005 (massive): state query, answered with 0x2005;
//! * 0x6008 {DWORD relay ID, WORD target body, WORD opcode, data}: relayed request; 0x6310
//!   (shard name / max user change) is handled when the target is this body, everything else is
//!   answered 0xA008 {BYTE 2, DWORD relay ID, WORD opcode}.

use std::net::SocketAddr;
use std::sync::atomic::{AtomicU32, Ordering};
use std::sync::{Arc, Mutex};

use tokio::io::{AsyncReadExt, AsyncWriteExt};
use tokio::net::{TcpListener, TcpStream};

use crate::config::SecurityMode;
use crate::massive;
use crate::packet::{hex_dump, opcode, Packet, PacketReader};
use crate::security::{CrcTable, HandshakeParams, Role, SecurityState, OPT_BLOWFISH,
                      OPT_COUNT_CRC, OPT_NONE};
use crate::topology::Topology;
use crate::db;

const LOG: &str = "ServerInterface";

/// Database used for the shard updates (0x6310).
pub struct ShardDb {
    connection_string: String,
    local_ado: Option<(std::path::PathBuf, std::path::PathBuf)>,
    client: tokio::sync::Mutex<Option<db::SqlClient>>,
}

impl ShardDb {
    pub fn new(connection_string: String) -> Self {
        ShardDb { connection_string, local_ado: None, client: tokio::sync::Mutex::new(None) }
    }

    pub fn new_local_ado(config: std::path::PathBuf, bridge: std::path::PathBuf) -> Self {
        ShardDb { connection_string: String::new(), local_ado: Some((config, bridge)), client: tokio::sync::Mutex::new(None) }
    }

    async fn update(&self, shard: u16, name: Option<&str>, max_user: Option<i16>)
                    -> Result<u64, String> {
        if let Some((config, bridge)) = &self.local_ado {
            let mut args = vec!["-Operation".into(), "Update".into(), "-ShardID".into(), shard.to_string()];
            if let Some(name) = name {
                let encoded = name.as_bytes().iter().map(|b| format!("{:02x}", b)).collect::<String>();
                args.extend(["-NameHex".into(), encoded]);
            } else if let Some(limit) = max_user {
                args.extend(["-MaxUser".into(), limit.to_string()]);
            } else { return Ok(0); }
            let config = config.clone(); let bridge = bridge.clone();
            let output = tokio::task::spawn_blocking(move || db::local_ado_call(&config, &bridge, &args))
                .await.map_err(|e| format!("local SQL adapter task failed: {}", e))??;
            return String::from_utf8_lossy(&output).trim().parse::<u64>()
                .map_err(|_| "local SQL adapter returned an invalid affected-row count".into());
        }
        let mut guard = self.client.lock().await;
        for attempt in 0..2 {
            if guard.is_none() {
                *guard = Some(db::connect(&self.connection_string).await
                    .map_err(|e| format!("cannot connect: {}", e))?);
            }
            let client = guard.as_mut().unwrap();
            let r = match (name, max_user) {
                (Some(n), _) => db::update_shard_name(client, shard, n).await,
                (None, Some(m)) => db::update_shard_max_user(client, shard, m).await,
                _ => return Ok(0),
            };
            match r {
                Ok(n) => return Ok(n),
                Err(e) if attempt == 0 => {
                    warn!("CertificationManager", "shard update failed ({}), reconnecting", e);
                    *guard = None;
                }
                Err(e) => return Err(e),
            }
        }
        unreachable!()
    }
}

pub struct ServerContext {
    pub topology: Mutex<Topology>,
    pub security_mode: SecurityMode,
    pub crc_table: Option<Arc<CrcTable>>,
    /// None: shard updates change the loaded topology only (tests).
    pub shard_db: Option<ShardDb>,
    next_session: AtomicU32,
}

impl ServerContext {
    pub fn new(topology: Topology, security_mode: SecurityMode, crc_table: Option<Arc<CrcTable>>,
               shard_db: Option<ShardDb>) -> Self {
        ServerContext { topology: Mutex::new(topology), security_mode, crc_table, shard_db,
                        next_session: AtomicU32::new(1) }
    }

    fn topo(&self) -> std::sync::MutexGuard<'_, Topology> {
        self.topology.lock().unwrap_or_else(|e| e.into_inner())
    }
}

/// Accepts module connections until the listener fails; each session runs on its own task, so
/// a module that disconnects or misbehaves only ends its own session.
pub async fn run(listener: TcpListener, ctx: Arc<ServerContext>) {
    loop {
        match listener.accept().await {
            Ok((stream, addr)) => {
                let id = ctx.next_session.fetch_add(1, Ordering::Relaxed);
                let ctx = ctx.clone();
                tokio::spawn(async move {
                    info!(LOG, "session created [{}] {}", id, addr);
                    let reason = match Session::new(id, addr, stream, ctx).run().await {
                        Ok(()) => "CLOSED_BY_PEER".to_string(),
                        Err(e) => e,
                    };
                    info!(LOG, "Session Lost [{}]: {}", id, reason);
                });
            }
            Err(e) => {
                error!(LOG, "accept failed: {}", e);
                tokio::time::sleep(std::time::Duration::from_millis(100)).await;
            }
        }
    }
}

struct Session {
    id: u32,
    addr: SocketAddr,
    stream: TcpStream,
    ctx: Arc<ServerContext>,
    security: SecurityState,
    handshaked: bool,
    assembler: massive::Assembler,
}

fn random_seed_byte() -> u32 {
    // rand() % 255 + 1 in CServerProcessMain::OnSessionCreated
    rand::random::<u8>() as u32 % 255 + 1
}

impl Session {
    fn new(id: u32, addr: SocketAddr, stream: TcpStream, ctx: Arc<ServerContext>) -> Self {
        Session { id, addr, stream, ctx, security: SecurityState::new(Role::Accepted),
                  handshaked: false, assembler: massive::Assembler::default() }
    }

    async fn send(&mut self, pkt: &Packet) -> Result<(), String> {
        let secure = self.handshaked;
        let mut wire = Vec::new();
        if pkt.massive {
            for part in massive::split(pkt) {
                wire.extend_from_slice(&self.security.encode(&part, secure));
            }
        } else {
            wire = self.security.encode(pkt, secure);
        }
        self.stream.write_all(&wire).await.map_err(|e| format!("send failed: {}", e))
    }

    async fn read_packet(&mut self) -> Result<Option<Packet>, String> {
        let mut size = [0u8; 2];
        match self.stream.read_exact(&mut size).await {
            Ok(_) => {}
            Err(e) if e.kind() == std::io::ErrorKind::UnexpectedEof => return Ok(None),
            Err(e) => return Err(format!("NETENGINE_ERROR-{}", e)),
        }
        let size_field = u16::from_le_bytes(size);
        let rest = self.security.remaining_wire_len(size_field);
        let mut wire = vec![0u8; 2 + rest];
        wire[..2].copy_from_slice(&size);
        self.stream.read_exact(&mut wire[2..]).await
            .map_err(|e| format!("NETENGINE_ERROR-{}", e))?;
        self.security.decode(&wire).map(Some).map_err(|e| format!("NETENGINE_ERROR-{}", e))
    }

    async fn run(mut self) -> Result<(), String> {
        self.stream.set_nodelay(true).ok();
        let params = match self.ctx.security_mode {
            SecurityMode::None => HandshakeParams { options: OPT_NONE, count_seed: 0,
                                                    crc_seed: 0, blowfish_key: [0; 8] },
            SecurityMode::Basic => {
                let mut key = [0u8; 8];
                for k in key.iter_mut() {
                    *k = random_seed_byte() as u8;
                }
                HandshakeParams { options: OPT_BLOWFISH | OPT_COUNT_CRC,
                                  count_seed: random_seed_byte(), crc_seed: random_seed_byte(),
                                  blowfish_key: key }
            }
        };
        self.security.apply(&params, self.ctx.crc_table.clone(), None)
            .map_err(|e| e.to_string())?;
        let mut hello = Packet::new(opcode::HANDSHAKE);
        hello.payload = params.encode();
        self.send(&hello).await?;

        while let Some(pkt) = self.read_packet().await? {
            if !self.handshaked {
                if pkt.opcode != opcode::HANDSHAKE_ACCEPT {
                    return Err(format!("handshake: unexpected message 0x{:04X}", pkt.opcode));
                }
                self.handshaked = true;
                debug!(LOG, "session handshaked [{}]", self.id);
                continue;
            }
            let pkt = if pkt.opcode == opcode::MASSIVE {
                match self.assembler.push(&pkt) {
                    Ok(Some(m)) => m,
                    Ok(None) => continue,
                    Err(e) => return Err(format!("bad massive message: {}", e)),
                }
            } else {
                pkt
            };
            let replies = self.handle(&pkt).await?;
            for r in &replies {
                self.send(r).await?;
            }
        }
        Ok(())
    }

    async fn handle(&mut self, pkt: &Packet) -> Result<Vec<Packet>, String> {
        let short = |e: crate::packet::ReadError| format!("0x{:04X}: {}", pkt.opcode, e);
        match pkt.opcode {
            opcode::MODULE_IDENTIFICATION => {
                let mut r = pkt.reader();
                let name = r.string().map_err(short)?;
                let flag = r.u8().map_err(short)?;
                let topo = self.ctx.topo();
                if topo.module_by_name(&name).is_none() {
                    return Err(format!("Unknown module identification: {} [{}]", name, flag));
                }
                info!(LOG, "module identification [{}]: {} ({})", self.id, name, self.addr);
                let mut reply = Packet::new(opcode::MODULE_IDENTIFICATION);
                let own = topo.cert_module().map(|m| m.name.clone())
                    .unwrap_or_else(|| topo.cert_module_name.clone());
                reply.writer().string(&own).u8(flag);
                Ok(vec![reply])
            }
            opcode::CERTIFICATION_REQ => {
                let mut r = pkt.reader();
                let module = r.string().map_err(short)?;
                let address = r.string().map_err(short)?;
                info!(LOG, "Certification request from : {}({})", module, address);
                let topo = self.ctx.topo();
                let body = topo.find_certifiable_body(&module, &address).map(|b| b.id);
                let mut reply = Packet::massive(opcode::CERTIFICATION_ACK);
                reply.payload = topo.certification_answer(body);
                match body {
                    Some(id) => info!(LOG, "certified {} [{}] as ServerBody#{}", module, address,
                                      id),
                    None => error!(LOG, "Can not certify {} [{}]", module, address),
                }
                Ok(vec![reply])
            }
            opcode::SERVER_STATUS => {
                let lines = self.ctx.topo().apply_status(&pkt.payload).map_err(short)?;
                for l in lines {
                    info!(LOG, "{}", l);
                }
                Ok(Vec::new())
            }
            opcode::SERVER_STATUS_REQ => {
                let mut reply = self.ctx.topo().status_answer(&pkt.payload).map_err(short)?;
                reply.massive = true;
                Ok(vec![reply])
            }
            opcode::RELAY_REQ => self.handle_relay(pkt).await,
            opcode::KEEP_ALIVE | opcode::HANDSHAKE | opcode::HANDSHAKE_ACCEPT => {
                trace!(LOG, "[{}] 0x{:04X} ignored", self.id, pkt.opcode);
                Ok(Vec::new())
            }
            _ => {
                debug!(LOG, "[{}][{:04X}][{} bytes]{}{}\n{}", self.id, pkt.opcode,
                       pkt.payload.len(), if pkt.encrypted { "[Encrypted]" } else { "" },
                       if pkt.massive { "[Massive]" } else { "" }, hex_dump(&pkt.payload));
                Ok(Vec::new())
            }
        }
    }

    async fn handle_relay(&mut self, pkt: &Packet) -> Result<Vec<Packet>, String> {
        let short = |e: crate::packet::ReadError| format!("0x6008: {}", e);
        let mut r = PacketReader::new(&pkt.payload);
        let relay_id = r.u32().map_err(short)?;
        let target = r.u16().map_err(short)?;
        let op = r.u16().map_err(short)?;
        let data = r.rest().to_vec();
        let cert_id = self.ctx.topo().cert_body().map(|b| b.id);
        let mut reply = Packet::new(opcode::RELAY_ACK);
        reply.massive = pkt.massive;
        reply.encrypted = pkt.encrypted;
        if Some(target) == cert_id {
            match op {
                opcode::SHARD_UPDATE_REQ => {
                    reply.writer().u8(1).u32(relay_id).u16(opcode::SHARD_UPDATE_ACK);
                    let body = self.shard_update(&data).await.map_err(short)?;
                    reply.writer().bytes(&body);
                    return Ok(vec![reply]);
                }
                opcode::RELAY_NO_REPLY => return Ok(Vec::new()),
                _ => warn!(LOG, "Unknown forwardedOpcode [{:04X}]: {} bytes", op, data.len()),
            }
        }
        reply.writer().u8(2).u32(relay_id).u16(op);
        Ok(vec![reply])
    }

    /// 0x6310 {short shard, BYTE type, string name (type 0) | short max user (type 1)};
    /// answer 0xA310 {BYTE 1 ok / 2 failed, short shard, BYTE type, the value}.
    async fn shard_update(&mut self, data: &[u8]) -> Result<Vec<u8>, crate::packet::ReadError> {
        let mut r = PacketReader::new(data);
        let shard = r.u16()?;
        let kind = r.u8()?;
        let mut name = String::new();
        let mut max_user: i16 = 0;
        let mut ok = false;
        let exists = self.ctx.topo().shards.iter().any(|s| s.id == shard);
        if kind == 0 {
            name = r.string()?;
            if exists && !name.trim().is_empty() && name.chars().count() <= 32 {
                ok = self.store_shard(shard, Some(&name), None).await;
            }
        } else if kind == 1 {
            max_user = r.u16()? as i16;
            if exists && max_user > 0 {
                ok = self.store_shard(shard, None, Some(max_user)).await;
            }
        }
        let mut out = Packet::new(0);
        let mut w = out.writer();
        w.u8(if ok { 1 } else { 2 }).u16(shard).u8(kind);
        if kind == 0 {
            w.string(&name);
        } else if kind == 1 {
            w.u16(max_user as u16);
        }
        Ok(out.payload)
    }

    async fn store_shard(&mut self, shard: u16, name: Option<&str>, max_user: Option<i16>) -> bool {
        if let Some(dbh) = &self.ctx.shard_db {
            match dbh.update(shard, name, max_user).await {
                Ok(n) if n > 0 => {}
                Ok(_) => {
                    error!("CertificationManager", "shard {} not updated (no row)", shard);
                    return false;
                }
                Err(e) => {
                    error!("CertificationManager", "shard {} update failed: {}", shard, e);
                    return false;
                }
            }
        }
        let mut topo = self.ctx.topo();
        if let Some(s) = topo.shards.iter_mut().find(|s| s.id == shard) {
            if let Some(n) = name {
                info!("CertificationManager", "shard [{}] name changed : {} -> {}", shard,
                      s.name, n);
                s.name = n.to_string();
            }
            if let Some(m) = max_user {
                info!("CertificationManager", "shard [{}] max user changed : {} -> {}", s.name,
                      s.max_user, m);
                s.max_user = m as u16;
            }
        }
        true
    }
}
