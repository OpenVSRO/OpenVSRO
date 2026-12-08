//! The certification architecture: the rows of the SRO_CERTIFICATION tables and their packed
//! wire records (20-Framework/ServerFramework/ServerBody.h, CERT_* / SERVER_BODY /
//! SERVER_CORD), plus the answers built from them (0xA003, 0x2005).

use crate::packet::{ansi_bytes, Packet, PacketReader, ReadError};

/// Fixed-size ANSI text field as the marshalled ByValTStr: at most size-1 characters, then
/// zeros.
fn put_str(out: &mut Vec<u8>, s: &str, size: usize) {
    let b = ansi_bytes(s);
    let n = b.len().min(size - 1);
    out.extend_from_slice(&b[..n]);
    out.resize(out.len() + (size - n), 0);
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Module {
    pub id: u8,
    pub name: String,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Content {
    pub id: u8,
    pub name: String,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Division {
    pub id: u8,
    pub name: String,
    pub db_config: String,
    /// Body of the division's GlobalManager (set after loading).
    pub global_manager_id: u16,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Farm {
    pub id: u8,
    pub division_id: u8,
    pub name: String,
    pub db_config: String,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct FarmContent {
    pub farm_id: u8,
    pub content_id: u8,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Shard {
    pub id: u16,
    pub farm_id: u8,
    pub content_id: u8,
    pub name: String,
    pub db_config: String,
    pub log_db_config: String,
    pub max_user: u16,
    pub shard_manager_id: u16,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ServerMachine {
    pub id: u32,
    pub division_id: u8,
    pub name: String,
    pub public_ip: String,
    pub private_ip: String,
    /// Body of the machine's MachineManager (set after loading).
    pub machine_manager_id: u16,
}

impl ServerMachine {
    /// ServerMachine.GetIP(BindType): 0 public, otherwise private.
    pub fn ip(&self, bind_type: u8) -> &str {
        if bind_type != 0 { &self.private_ip } else { &self.public_ip }
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ServerBody {
    pub id: u16,
    pub division_id: u8,
    pub farm_id: u8,
    pub shard_id: u16,
    pub machine_id: u32,
    pub module_id: u8,
    pub module_type: u8,
    pub certifier_id: u16,
    pub bind_port: u16,
    pub state: u32,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ServerCord {
    pub id: u32,
    /// The body that connects (SERVER_CORD::wFromID).
    pub child_id: u16,
    /// The body that listens (SERVER_CORD::wToID).
    pub parent_id: u16,
    /// 0 public, 1 private addresses.
    pub bind_type: u8,
    pub state: u32,
}

/// Server body states (Replace.Common ServerBodyState).
pub mod state {
    pub const BLUE: u32 = 5;
    pub const EXIT: u32 = 7;
    pub fn name(s: u32) -> &'static str {
        match s {
            0 => "None",
            1 => "Wait",
            2 => "Busy",
            3 => "Cert",
            4 => "Gray",
            5 => "Blue",
            6 => "Red",
            7 => "Exit",
            8 => "Hide",
            _ => "?",
        }
    }
    pub fn cord_name(s: u32) -> &'static str {
        match s {
            0 => "Blind",
            2 => "Established",
            _ => "?",
        }
    }
}

pub const MODULE_SIZE: usize = 65;
pub const CONTENT_SIZE: usize = 65;
pub const DIVISION_SIZE: usize = 291;
pub const FARM_SIZE: usize = 290;
pub const FARM_CONTENT_SIZE: usize = 6;
pub const SHARD_SIZE: usize = 559;
pub const MACHINE_SIZE: usize = 71;
pub const BODY_SIZE: usize = 40;
pub const CORD_SIZE: usize = 17;

impl Module {
    /// CERT_MODULE: BYTE id, char name[64].
    pub fn record(&self) -> Vec<u8> {
        let mut v = vec![self.id];
        put_str(&mut v, &self.name, 64);
        v
    }
}

impl Content {
    /// CERT_CONTENT: BYTE id, char name[64].
    pub fn record(&self) -> Vec<u8> {
        let mut v = vec![self.id];
        put_str(&mut v, &self.name, 64);
        v
    }
}

impl Division {
    /// CERT_DIVISION: BYTE id, char name[32], char dbconfig[256], WORD GlobalManager body.
    pub fn record(&self) -> Vec<u8> {
        let mut v = vec![self.id];
        put_str(&mut v, &self.name, 32);
        put_str(&mut v, &self.db_config, 256);
        v.extend_from_slice(&self.global_manager_id.to_le_bytes());
        v
    }
}

impl Farm {
    /// CERT_FARM: BYTE id, BYTE division, char name[32], char dbconfig[256].
    pub fn record(&self) -> Vec<u8> {
        let mut v = vec![self.id, self.division_id];
        put_str(&mut v, &self.name, 32);
        put_str(&mut v, &self.db_config, 256);
        v
    }
}

impl FarmContent {
    /// CERT_FARM_CONTENT: BYTE farm, BYTE content, 4 bytes pointer slot (zero).
    pub fn record(&self) -> Vec<u8> {
        vec![self.farm_id, self.content_id, 0, 0, 0, 0]
    }
}

impl Shard {
    /// CERT_SHARD: WORD id, BYTE farm, BYTE content, char name[32], char dbconfig[256],
    /// char logdbconfig[256], WORD max user (+548), WORD shard manager body (+550), 7 bytes of
    /// local data (zero).
    pub fn record(&self) -> Vec<u8> {
        let mut v = Vec::with_capacity(SHARD_SIZE);
        v.extend_from_slice(&self.id.to_le_bytes());
        v.push(self.farm_id);
        v.push(self.content_id);
        put_str(&mut v, &self.name, 32);
        put_str(&mut v, &self.db_config, 256);
        put_str(&mut v, &self.log_db_config, 256);
        v.extend_from_slice(&self.max_user.to_le_bytes());
        v.extend_from_slice(&self.shard_manager_id.to_le_bytes());
        v.extend_from_slice(&[0; 7]);
        v
    }
}

impl ServerMachine {
    /// CERT_MACHINE: DWORD id, BYTE division, char name[32], char public ip[16],
    /// char private ip[16], WORD MachineManager body.
    pub fn record(&self) -> Vec<u8> {
        let mut v = Vec::with_capacity(MACHINE_SIZE);
        v.extend_from_slice(&self.id.to_le_bytes());
        v.push(self.division_id);
        put_str(&mut v, &self.name, 32);
        put_str(&mut v, &self.public_ip, 16);
        put_str(&mut v, &self.private_ip, 16);
        v.extend_from_slice(&self.machine_manager_id.to_le_bytes());
        v
    }
}

impl ServerBody {
    /// SERVER_BODY: WORD id, BYTE division, BYTE farm, WORD shard, DWORD machine, BYTE module,
    /// BYTE module type, WORD certifier (parent), WORD port, int state, 5 pointer slots (zero).
    pub fn record(&self) -> Vec<u8> {
        let mut v = Vec::with_capacity(BODY_SIZE);
        v.extend_from_slice(&self.id.to_le_bytes());
        v.push(self.division_id);
        v.push(self.farm_id);
        v.extend_from_slice(&self.shard_id.to_le_bytes());
        v.extend_from_slice(&self.machine_id.to_le_bytes());
        v.push(self.module_id);
        v.push(self.module_type);
        v.extend_from_slice(&self.certifier_id.to_le_bytes());
        v.extend_from_slice(&self.bind_port.to_le_bytes());
        v.extend_from_slice(&self.state.to_le_bytes());
        v.extend_from_slice(&[0; 20]);
        v
    }
}

impl ServerCord {
    /// SERVER_CORD: DWORD id, WORD from (child), WORD to (parent), BYTE private, DWORD status,
    /// DWORD session (zero).
    pub fn record(&self) -> Vec<u8> {
        let mut v = Vec::with_capacity(CORD_SIZE);
        v.extend_from_slice(&self.id.to_le_bytes());
        v.extend_from_slice(&self.child_id.to_le_bytes());
        v.extend_from_slice(&self.parent_id.to_le_bytes());
        v.push(self.bind_type);
        v.extend_from_slice(&self.state.to_le_bytes());
        v.extend_from_slice(&0u32.to_le_bytes());
        v
    }
}

#[derive(Clone, Debug, Default)]
pub struct Topology {
    pub modules: Vec<Module>,
    pub contents: Vec<Content>,
    pub divisions: Vec<Division>,
    pub farms: Vec<Farm>,
    pub farm_contents: Vec<FarmContent>,
    pub shards: Vec<Shard>,
    pub machines: Vec<ServerMachine>,
    pub bodies: Vec<ServerBody>,
    pub cords: Vec<ServerCord>,
    /// Name of this server's module ("Certification").
    pub cert_module_name: String,
}

#[derive(Debug)]
pub struct TopologyError(pub String);

impl std::fmt::Display for TopologyError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.write_str(&self.0)
    }
}

impl std::error::Error for TopologyError {}

/// Writes one list: BYTE 0, then (BYTE 1, record) per row, then BYTE 2.
fn write_list<I: IntoIterator<Item = Vec<u8>>>(out: &mut Vec<u8>, records: I) {
    out.push(0);
    for r in records {
        out.push(1);
        out.extend_from_slice(&r);
    }
    out.push(2);
}

impl Topology {
    fn eq_ci(a: &str, b: &str) -> bool {
        a.eq_ignore_ascii_case(b)
    }

    pub fn module_by_name(&self, name: &str) -> Option<&Module> {
        self.modules.iter().find(|m| Self::eq_ci(&m.name, name))
    }

    pub fn module_name(&self, id: u8) -> &str {
        self.modules.iter().find(|m| m.id == id).map(|m| m.name.as_str()).unwrap_or("?")
    }

    pub fn cert_module(&self) -> Option<&Module> {
        self.module_by_name(&self.cert_module_name)
    }

    pub fn cert_body(&self) -> Option<&ServerBody> {
        let m = self.cert_module()?;
        self.bodies.iter().find(|b| b.module_id == m.id)
    }

    pub fn cert_machine(&self) -> Option<&ServerMachine> {
        let b = self.cert_body()?;
        self.machines.iter().find(|m| m.id == b.machine_id)
    }

    /// Checks the tables and links them like CertificationManager.Load: GlobalManager bodies
    /// set their division's GlobalManagerID, MachineManager bodies their machine's
    /// MachineManagerID, the certification body is moved to the end of the body list and set to
    /// state Blue. Returns warnings for empty tables.
    pub fn finish_load(&mut self) -> Result<Vec<String>, TopologyError> {
        let mut warnings = Vec::new();
        let counts = [
            ("_moduleList", self.modules.len()),
            ("_contentList", self.contents.len()),
            ("_divisionList", self.divisions.len()),
            ("_farmList", self.farms.len()),
            ("_farmContentList", self.farm_contents.len()),
            ("_shardList", self.shards.len()),
            ("_serverMachineList", self.machines.len()),
            ("_serverBodyList", self.bodies.len()),
            ("_serverCordList", self.cords.len()),
        ];
        for (name, n) in counts {
            if n == 0 {
                warnings.push(format!("ValidateList: {} is empty.", name));
            }
        }
        if let Some(gm) = self.module_by_name("GlobalManager").map(|m| m.id) {
            let pairs: Vec<(u8, u16)> = self.bodies.iter().filter(|b| b.module_id == gm)
                .map(|b| (b.division_id, b.id)).collect();
            for (div, body) in pairs {
                match self.divisions.iter_mut().find(|d| d.id == div) {
                    Some(d) => d.global_manager_id = body,
                    None => warnings.push(format!(
                        "GlobalManager body {} names unknown division {}", body, div)),
                }
            }
        }
        if let Some(mm) = self.module_by_name("MachineManager").map(|m| m.id) {
            let pairs: Vec<(u32, u16)> = self.bodies.iter().filter(|b| b.module_id == mm)
                .map(|b| (b.machine_id, b.id)).collect();
            for (machine, body) in pairs {
                match self.machines.iter_mut().find(|m| m.id == machine) {
                    Some(m) => m.machine_manager_id = body,
                    None => warnings.push(format!(
                        "MachineManager body {} names unknown machine {}", body, machine)),
                }
            }
        }
        let cert_id = self.cert_module().map(|m| m.id).ok_or_else(|| TopologyError(format!(
            "module '{}' not found in table Module", self.cert_module_name)))?;
        let pos = self.bodies.iter().position(|b| b.module_id == cert_id).ok_or_else(|| {
            TopologyError(format!("no ServerBody of module '{}'", self.cert_module_name))
        })?;
        let mut body = self.bodies.remove(pos);
        body.state = state::BLUE;
        self.bodies.push(body);
        if self.cert_machine().is_none() {
            return Err(TopologyError("the certification body names an unknown machine".into()));
        }
        Ok(warnings)
    }

    /// The body a 0x6003 request certifies (ServerInterface.OnCertificationRequest): a cord to
    /// the certification body whose child runs the named module, is certified by the
    /// certification body and whose machine has the given address for the cord's bind type.
    pub fn find_certifiable_body(&self, module_name: &str, address: &str) -> Option<&ServerBody> {
        let module = self.module_by_name(module_name)?;
        let cert = self.cert_body()?;
        for cord in self.cords.iter().filter(|c| c.parent_id == cert.id) {
            let Some(body) = self.bodies.iter().find(|b| b.id == cord.child_id) else {
                continue;
            };
            if body.module_id != module.id || body.certifier_id != cert.id {
                continue;
            }
            let Some(machine) = self.machines.iter().find(|m| m.id == body.machine_id) else {
                continue;
            };
            if machine.ip(cord.bind_type) == address {
                return Some(body);
            }
        }
        None
    }

    /// Payload of the 0xA003 answer: BYTE 1 and the nine lists then BYTE 0 (no certification
    /// data), or BYTE 2 alone when the body is unknown. Every table is sent in full like
    /// Replace.Certification does; the requesting body goes first because the module takes the
    /// first body of the list as its own (CertArch_BuildServerNotifyTargets).
    pub fn certification_answer(&self, requester: Option<u16>) -> Vec<u8> {
        let mut out = Vec::new();
        let Some(requester) = requester else {
            out.push(2);
            return out;
        };
        out.push(1);
        write_list(&mut out, self.modules.iter().map(Module::record));
        write_list(&mut out, self.contents.iter().map(Content::record));
        write_list(&mut out, self.divisions.iter().map(Division::record));
        write_list(&mut out, self.farms.iter().map(Farm::record));
        write_list(&mut out, self.farm_contents.iter().map(FarmContent::record));
        write_list(&mut out, self.shards.iter().map(Shard::record));
        write_list(&mut out, self.machines.iter().map(ServerMachine::record));
        let first = self.bodies.iter().filter(|b| b.id == requester);
        let rest = self.bodies.iter().filter(|b| b.id != requester);
        write_list(&mut out, first.chain(rest).map(ServerBody::record));
        write_list(&mut out, self.cords.iter().map(ServerCord::record));
        out.push(0);
        out
    }

    /// 0x2005 (massive) received: BYTE flags; flag 1: body states {BYTE 0, (BYTE 1, WORD id,
    /// DWORD state)..., BYTE 2}; flag 2: cord states {BYTE 0, (BYTE 1, DWORD id,
    /// DWORD status)..., BYTE 2}. Returns log lines.
    pub fn apply_status(&mut self, payload: &[u8]) -> Result<Vec<String>, ReadError> {
        let mut log = Vec::new();
        let mut r = PacketReader::new(payload);
        let flags = r.u8()?;
        if flags & 1 != 0 {
            r.u8()?;
            while r.u8()? != 2 {
                let id = r.u16()?;
                let st = r.u32()?;
                let module = self.bodies.iter().find(|b| b.id == id).map(|b| b.module_id);
                match module {
                    Some(m) => {
                        let name = self.module_name(m).to_string();
                        if let Some(b) = self.bodies.iter_mut().find(|b| b.id == id) {
                            b.state = st;
                        }
                        log.push(format!("ServerBody#{} [{}] changed to {}", id, name,
                                         state::name(st)));
                    }
                    None => log.push(format!("ServerBody#{} (unknown) changed to {}", id,
                                             state::name(st))),
                }
            }
        }
        if flags & 2 != 0 {
            r.u8()?;
            while r.u8()? != 2 {
                let id = r.u32()?;
                let st = r.u32()?;
                match self.cords.iter_mut().find(|c| c.id == id) {
                    Some(c) => {
                        c.state = st;
                        log.push(format!("ServerCord#{} ({} -> {}) changed to {}", id,
                                         c.child_id, c.parent_id, state::cord_name(st)));
                    }
                    None => log.push(format!("ServerCord#{} (unknown) changed to {}", id,
                                             state::cord_name(st))),
                }
            }
        }
        Ok(log)
    }

    /// Answer to a 0x6005 query (CServerProcessMain::OnMsg_6005): 0x2005 with the flags
    /// echoed and the state of each asked body / cord (0 when unknown).
    pub fn status_answer(&self, query: &[u8]) -> Result<Packet, ReadError> {
        let mut r = PacketReader::new(query);
        let mut p = Packet::massive(crate::packet::opcode::SERVER_STATUS);
        let flags = r.u8()?;
        let mut w = p.writer();
        w.u8(flags);
        if flags & 1 != 0 {
            r.u8()?;
            w.u8(0);
            while r.u8()? != 2 {
                let id = r.u16()?;
                let st = self.bodies.iter().find(|b| b.id == id).map(|b| b.state).unwrap_or(0);
                w.u8(1).u16(id).u32(st);
            }
            w.u8(2);
        }
        if flags & 2 != 0 {
            r.u8()?;
            w.u8(0);
            while r.u8()? != 2 {
                let id = r.u32()?;
                let st = self.cords.iter().find(|c| c.id == id).map(|c| c.state).unwrap_or(0);
                w.u8(1).u32(id).u32(st);
            }
            w.u8(2);
        }
        Ok(p)
    }
}

#[cfg(test)]
pub mod tests {
    use super::*;

    /// A small architecture: Certification (body 1), GlobalManager (2), MachineManager (3),
    /// GatewayServer (4), FarmManager (5), certification body first in the table.
    pub fn sample() -> Topology {
        let m = |id: u8, n: &str| Module { id, name: n.into() };
        let mut t = Topology {
            modules: vec![m(1, "Certification"), m(2, "GlobalManager"), m(3, "MachineManager"),
                          m(4, "GatewayServer"), m(5, "FarmManager")],
            contents: vec![Content { id: 1, name: "SR".into() }],
            divisions: vec![Division { id: 1, name: "DIV".into(), db_config: "DB=acc".into(),
                                       global_manager_id: 0 }],
            farms: vec![Farm { id: 1, division_id: 1, name: "FARM".into(),
                               db_config: "DB=farm".into() }],
            farm_contents: vec![FarmContent { farm_id: 1, content_id: 1 }],
            shards: vec![Shard { id: 64, farm_id: 1, content_id: 1, name: "Shard".into(),
                                 db_config: "DB=shard".into(), log_db_config: "DB=log".into(),
                                 max_user: 1000, shard_manager_id: 9 }],
            machines: vec![ServerMachine { id: 1, division_id: 1, name: "PC".into(),
                                           public_ip: "10.0.0.1".into(),
                                           private_ip: "127.0.0.1".into(),
                                           machine_manager_id: 0 }],
            bodies: Vec::new(),
            cords: Vec::new(),
            cert_module_name: "Certification".into(),
        };
        let b = |id: u16, module: u8, certifier: u16, port: u16| ServerBody {
            id, division_id: if module == 1 { 0 } else { 1 }, farm_id: 0, shard_id: 0,
            machine_id: 1, module_id: module, module_type: 0, certifier_id: certifier,
            bind_port: port, state: 0 };
        t.bodies = vec![b(1, 1, 0, 32000), b(2, 2, 1, 15880), b(3, 3, 1, 0), b(4, 4, 2, 15779),
                        b(5, 5, 2, 15882)];
        t.cords = vec![
            ServerCord { id: 1, child_id: 2, parent_id: 1, bind_type: 1, state: 0 },
            ServerCord { id: 2, child_id: 3, parent_id: 1, bind_type: 0, state: 0 },
            ServerCord { id: 3, child_id: 4, parent_id: 2, bind_type: 1, state: 0 },
            ServerCord { id: 4, child_id: 5, parent_id: 2, bind_type: 1, state: 0 },
        ];
        t
    }

    #[test]
    fn record_sizes_match_cpp_structs() {
        let t = sample();
        assert_eq!(t.modules[0].record().len(), MODULE_SIZE);
        assert_eq!(t.contents[0].record().len(), CONTENT_SIZE);
        assert_eq!(t.divisions[0].record().len(), DIVISION_SIZE);
        assert_eq!(t.farms[0].record().len(), FARM_SIZE);
        assert_eq!(t.farm_contents[0].record().len(), FARM_CONTENT_SIZE);
        assert_eq!(t.shards[0].record().len(), SHARD_SIZE);
        assert_eq!(t.machines[0].record().len(), MACHINE_SIZE);
        assert_eq!(t.bodies[0].record().len(), BODY_SIZE);
        assert_eq!(t.cords[0].record().len(), CORD_SIZE);
    }

    #[test]
    fn field_offsets_match_cpp_structs() {
        let t = sample();
        // CERT_SHARD: name at +4 (GameServer reads ab3 + 1), w548 max user, wManagerID +550.
        let s = t.shards[0].record();
        assert_eq!(&s[0..2], &64u16.to_le_bytes());
        assert_eq!(&s[4..9], b"Shard");
        assert_eq!(&s[548..550], &1000u16.to_le_bytes());
        assert_eq!(&s[550..552], &9u16.to_le_bytes());
        // CERT_MACHINE: public ip +37, private ip +53, MachineManager +69.
        let m = t.machines[0].record();
        assert_eq!(&m[37..45], b"10.0.0.1");
        assert_eq!(&m[53..62], b"127.0.0.1");
        // SERVER_BODY: parent +12, port +14, state +16.
        let b = t.bodies[1].record();
        assert_eq!(&b[12..14], &1u16.to_le_bytes());
        assert_eq!(&b[14..16], &15880u16.to_le_bytes());
        // SERVER_CORD: from +4, to +6, private +8, status +9.
        let c = t.cords[0].record();
        assert_eq!(&c[4..6], &2u16.to_le_bytes());
        assert_eq!(&c[6..8], &1u16.to_le_bytes());
        assert_eq!(c[8], 1);
        // CERT_DIVISION: GlobalManager body +289.
        let mut t2 = sample();
        t2.finish_load().unwrap();
        assert_eq!(&t2.divisions[0].record()[289..291], &2u16.to_le_bytes());
        assert_eq!(&t2.machines[0].record()[69..71], &3u16.to_le_bytes());
    }

    #[test]
    fn strings_are_truncated_like_byvaltstr() {
        let long = "x".repeat(40);
        let f = Farm { id: 1, division_id: 1, name: long, db_config: String::new() };
        let r = f.record();
        assert_eq!(&r[2..33], "x".repeat(31).as_bytes());
        assert_eq!(r[33], 0);
    }

    #[test]
    fn finish_load_moves_cert_body_last() {
        let mut t = sample();
        t.finish_load().unwrap();
        assert_eq!(t.bodies.last().unwrap().id, 1);
        assert_eq!(t.bodies.last().unwrap().state, state::BLUE);
        assert_eq!(t.cert_machine().unwrap().private_ip, "127.0.0.1");
    }

    #[test]
    fn certify_matches_cord_bind_address() {
        let mut t = sample();
        t.finish_load().unwrap();
        // GlobalManager cord is private (127.0.0.1); MachineManager public (10.0.0.1).
        assert_eq!(t.find_certifiable_body("GlobalManager", "127.0.0.1").unwrap().id, 2);
        assert!(t.find_certifiable_body("GlobalManager", "10.0.0.1").is_none());
        assert_eq!(t.find_certifiable_body("MachineManager", "10.0.0.1").unwrap().id, 3);
        // GatewayServer is certified by the GlobalManager, not by us.
        assert!(t.find_certifiable_body("GatewayServer", "127.0.0.1").is_none());
    }

    #[test]
    fn rejected_answer_is_single_byte() {
        assert_eq!(sample().certification_answer(None), [2]);
    }

    #[test]
    fn status_round_trip() {
        let mut t = sample();
        t.finish_load().unwrap();
        // 0x2005 as CServerProcessMain::OnMsg_2001 builds it: 1, 0, 1, WORD id, DWORD state, 2
        let mut p = vec![1, 0, 1];
        p.extend_from_slice(&2u16.to_le_bytes());
        p.extend_from_slice(&5u32.to_le_bytes());
        p.push(2);
        let log = t.apply_status(&p).unwrap();
        assert_eq!(log, ["ServerBody#2 [GlobalManager] changed to Blue"]);
        // 0x6005 query: 3, 0, 1 WORD 2, 1 WORD 99, 2, 0, 1 DWORD 1, 2
        let mut q = vec![3, 0, 1, 2, 0, 1, 99, 0, 2, 0, 1];
        q.extend_from_slice(&1u32.to_le_bytes());
        q.push(2);
        let a = t.status_answer(&q).unwrap();
        let mut want = vec![3, 0, 1, 2, 0, 5, 0, 0, 0, 1, 99, 0, 0, 0, 0, 0, 2, 0, 1];
        want.extend_from_slice(&1u32.to_le_bytes());
        want.extend_from_slice(&0u32.to_le_bytes());
        want.push(2);
        assert_eq!(a.payload, want);
        assert_eq!(a.opcode, 0x2005);
    }
}
