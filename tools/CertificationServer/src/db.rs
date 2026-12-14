//! SQL Server access (tiberius). The connection strings are the ADO.NET strings of
//! Certification.xml; they are normalised the way System.Data.SqlClient reads them:
//! `.` / `(local)` mean the local host, a named instance is resolved through the SQL Server
//! Browser, and without an `Encrypt` / `TrustServerCertificate` setting only the login is
//! encrypted and the server certificate is not validated.
//!
//! Queries (the same text as Replace.Certification):
//! * SRO_CERTIFICATION, read at start-up: `SELECT ... FROM Module / Content / Division / Farm /
//!   FarmContent / Shard / ServerMachine / ServerBody / ServerCord`;
//! * SRO_CERTIFICATION, on a shard update relayed by the GlobalManager (0x6310):
//!   `UPDATE Shard SET Name = @P1 WHERE ID = @P2`, `UPDATE Shard SET MaxUser = @P1 ...`;
//! * account DB (billing): `EXEC @ReturnValue = _GetSilkDataForGameServer <JID>, @SilkOwn
//!   OUTPUT, @SilkGift OUTPUT, @Mileage OUTPUT` and the four values selected.

use tiberius::{Client, ColumnData, Config, Row, SqlBrowser};
use tokio::net::TcpStream;
use tokio_util::compat::{Compat, TokioAsyncWriteCompatExt};

use crate::topology::*;

pub type SqlClient = Client<Compat<TcpStream>>;

/// Rewrites an ADO.NET connection string for tiberius (see the module comment).
pub fn normalize_connection_string(cs: &str) -> String {
    let mut parts: Vec<(String, String)> = Vec::new();
    for item in cs.split(';') {
        let item = item.trim();
        if item.is_empty() {
            continue;
        }
        let (k, v) = match item.split_once('=') {
            Some((k, v)) => (k.trim().to_string(), v.trim().to_string()),
            None => (item.to_string(), String::new()),
        };
        parts.push((k, v));
    }
    let key_is = |k: &str, names: &[&str]| names.iter().any(|n| k.eq_ignore_ascii_case(n));
    let server_keys = ["data source", "server", "address", "addr", "network address"];
    for (k, v) in parts.iter_mut() {
        if key_is(k, &server_keys) {
            let (prefix, rest) = match v.strip_prefix("tcp:") {
                Some(r) => ("tcp:", r.to_string()),
                None => ("", v.clone()),
            };
            let (host, tail) = match rest.find(|c| c == '\\' || c == ',') {
                Some(i) => (rest[..i].to_string(), rest[i..].to_string()),
                None => (rest.clone(), String::new()),
            };
            let host = match host.as_str() {
                "." | "(local)" | "" => "localhost".to_string(),
                _ => host,
            };
            *v = format!("{}{}{}", prefix, host, tail);
        }
    }
    let has = |names: &[&str]| parts.iter().any(|(k, _)| key_is(k, names));
    if !has(&["trustservercertificate", "trust server certificate"]) {
        parts.push(("TrustServerCertificate".into(), "true".into()));
    }
    parts.iter().map(|(k, v)| format!("{}={}", k, v)).collect::<Vec<_>>().join(";")
}

pub async fn connect(connection_string: &str) -> Result<SqlClient, String> {
    let config = Config::from_ado_string(&normalize_connection_string(connection_string))
        .map_err(|e| e.to_string())?;
    let attempt = async move {
        let tcp = TcpStream::connect_named(&config).await?;
        tcp.set_nodelay(true).ok();
        Client::connect(config, tcp.compat_write()).await
    };
    match tokio::time::timeout(std::time::Duration::from_secs(15), attempt).await {
        Ok(r) => r.map_err(|e| e.to_string()),
        Err(_) => Err("timed out after 15 s".into()),
    }
}

/// Database name of a connection string (for log lines; never the password).
pub fn database_name(cs: &str) -> String {
    for item in cs.split(';') {
        if let Some((k, v)) = item.split_once('=') {
            let k = k.trim();
            if k.eq_ignore_ascii_case("initial catalog") || k.eq_ignore_ascii_case("database") {
                return v.trim().to_string();
            }
        }
    }
    "?".into()
}

fn int_of(c: &ColumnData<'static>) -> Option<i64> {
    match c {
        ColumnData::U8(v) => v.map(i64::from),
        ColumnData::I16(v) => v.map(i64::from),
        ColumnData::I32(v) => v.map(i64::from),
        ColumnData::I64(v) => *v,
        ColumnData::Bit(v) => v.map(i64::from),
        ColumnData::Numeric(v) => v.map(|n| n.int_part() as i64),
        ColumnData::String(Some(s)) => s.trim().parse().ok(),
        _ => None,
    }
}

fn str_of(c: &ColumnData<'static>) -> String {
    match c {
        ColumnData::String(Some(s)) => s.trim_end().to_string(),
        ColumnData::String(None) => String::new(),
        other => int_of(other).map(|v| v.to_string()).unwrap_or_default(),
    }
}

struct Cells(Vec<ColumnData<'static>>, &'static str);

impl Cells {
    fn of(row: Row, table: &'static str) -> Self {
        Cells(row.into_iter().collect(), table)
    }
    /// NULL reads as 0: the stock tables leave DivisionID, FarmID, ShardID and CertifierID NULL
    /// where they do not apply (the certification machine and body, the division-level bodies).
    fn int(&self, i: usize) -> Result<i64, String> {
        match self.0.get(i) {
            Some(ColumnData::U8(None) | ColumnData::I16(None) | ColumnData::I32(None)
                 | ColumnData::I64(None) | ColumnData::Bit(None) | ColumnData::Numeric(None)) => Ok(0),
            c => c.and_then(int_of)
                .ok_or_else(|| format!("{}: column {} is not a number", self.1, i)),
        }
    }
    fn u8(&self, i: usize) -> Result<u8, String> {
        Ok(self.int(i)? as u8)
    }
    fn u16(&self, i: usize) -> Result<u16, String> {
        Ok(self.int(i)? as u16)
    }
    fn u32(&self, i: usize) -> Result<u32, String> {
        Ok(self.int(i)? as u32)
    }
    fn str(&self, i: usize) -> String {
        self.0.get(i).map(str_of).unwrap_or_default()
    }
}

async fn rows(client: &mut SqlClient, sql: &'static str, table: &'static str)
              -> Result<Vec<Cells>, String> {
    let stream = client.simple_query(sql).await.map_err(|e| format!("{}: {}", table, e))?;
    let rows = stream.into_first_result().await.map_err(|e| format!("{}: {}", table, e))?;
    Ok(rows.into_iter().map(|r| Cells::of(r, table)).collect())
}

/// Reads the nine certification tables (read-only).
pub async fn load_topology(client: &mut SqlClient, cert_module: &str) -> Result<Topology, String> {
    let mut t = Topology { cert_module_name: cert_module.to_string(), ..Default::default() };
    for r in rows(client, "SELECT ID, Name FROM Module", "Module").await? {
        t.modules.push(Module { id: r.u8(0)?, name: r.str(1) });
    }
    for r in rows(client, "SELECT ID, Name FROM Content", "Content").await? {
        t.contents.push(Content { id: r.u8(0)?, name: r.str(1) });
    }
    for r in rows(client, "SELECT ID, Name, DBConfig FROM Division", "Division").await? {
        t.divisions.push(Division { id: r.u8(0)?, name: r.str(1), db_config: r.str(2),
                                    global_manager_id: 0 });
    }
    for r in rows(client, "SELECT ID, DivisionID, Name, DBConfig FROM Farm", "Farm").await? {
        t.farms.push(Farm { id: r.u8(0)?, division_id: r.u8(1)?, name: r.str(2),
                            db_config: r.str(3) });
    }
    for r in rows(client, "SELECT FarmID, ContentID FROM FarmContent", "FarmContent").await? {
        t.farm_contents.push(FarmContent { farm_id: r.u8(0)?, content_id: r.u8(1)? });
    }
    for r in rows(client, "SELECT ID, FarmID, ContentID, Name, DBConfig, LogDBConfig, MaxUser, \
                           ShardManagerID FROM Shard", "Shard").await? {
        t.shards.push(Shard { id: r.u16(0)?, farm_id: r.u8(1)?, content_id: r.u8(2)?,
                              name: r.str(3), db_config: r.str(4), log_db_config: r.str(5),
                              max_user: r.u16(6)?, shard_manager_id: r.u16(7)? });
    }
    for r in rows(client, "SELECT ID, DivisionID, Name, PublicIP, PrivateIP FROM ServerMachine",
                  "ServerMachine").await? {
        t.machines.push(ServerMachine { id: r.u32(0)?, division_id: r.u8(1)?, name: r.str(2),
                                        public_ip: r.str(3), private_ip: r.str(4),
                                        machine_manager_id: 0 });
    }
    for r in rows(client, "IF COL_LENGTH('dbo.ServerBody','OpenVSROEnabled') IS NULL \
        SELECT ID,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,BindPort FROM dbo.ServerBody \
        ELSE EXEC(N'SELECT ID,DivisionID,FarmID,ShardID,MachineID,ModuleID,ModuleType,CertifierID,BindPort \
        FROM dbo.ServerBody WHERE OpenVSROEnabled=1')", "ServerBody").await? {
        t.bodies.push(ServerBody { id: r.u16(0)?, division_id: r.u8(1)?, farm_id: r.u8(2)?,
                                   shard_id: r.u16(3)?, machine_id: r.u32(4)?,
                                   module_id: r.u8(5)?, module_type: r.u8(6)?,
                                   certifier_id: r.u16(7)?, bind_port: r.u16(8)?, state: 0 });
    }
    for r in rows(client, "IF COL_LENGTH('dbo.ServerBody','OpenVSROEnabled') IS NULL \
        SELECT ID,ChildID,ParentID,BindType FROM dbo.ServerCord ELSE EXEC(N'SELECT c.ID,c.ChildID,c.ParentID,c.BindType \
        FROM dbo.ServerCord c JOIN dbo.ServerBody child ON child.ID=c.ChildID JOIN dbo.ServerBody parent ON parent.ID=c.ParentID \
        WHERE child.OpenVSROEnabled=1 AND parent.OpenVSROEnabled=1')",
                  "ServerCord").await? {
        t.cords.push(ServerCord { id: r.u32(0)?, child_id: r.u16(1)?, parent_id: r.u16(2)?,
                                  bind_type: r.u8(3)?, state: 0 });
    }
    Ok(t)
}

pub async fn update_shard_name(client: &mut SqlClient, shard: u16, name: &str)
                               -> Result<u64, String> {
    let r = client
        .execute("UPDATE Shard SET Name = @P1 WHERE ID = @P2", &[&name, &(shard as i16)])
        .await
        .map_err(|e| e.to_string())?;
    Ok(r.total())
}

pub async fn update_shard_max_user(client: &mut SqlClient, shard: u16, max_user: i16)
                                   -> Result<u64, String> {
    let r = client
        .execute("UPDATE Shard SET MaxUser = @P1 WHERE ID = @P2", &[&max_user, &(shard as i16)])
        .await
        .map_err(|e| e.to_string())?;
    Ok(r.total())
}

/// Result of `_GetSilkDataForGameServer`: return value, SilkOwn, SilkGift, Mileage.
pub async fn get_silk_data(client: &mut SqlClient, jid: i32) -> Result<[i32; 4], String> {
    let sql = format!(
        "DECLARE @ReturnValue int DECLARE @SilkOwn int DECLARE @SilkGift int DECLARE @Mileage int \
         EXEC @ReturnValue = _GetSilkDataForGameServer {}, @SilkOwn OUTPUT, @SilkGift OUTPUT, \
         @Mileage OUTPUT SELECT @ReturnValue, @SilkOwn, @SilkGift, @Mileage", jid);
    let stream = client.simple_query(sql).await.map_err(|e| e.to_string())?;
    let results = stream.into_results().await.map_err(|e| e.to_string())?;
    // The last result set is the SELECT of the four values (the procedure may add its own).
    let row = results.into_iter().rev().find_map(|set| set.into_iter().last())
        .ok_or("no result row")?;
    let cells: Vec<ColumnData<'static>> = row.into_iter().collect();
    if cells.len() < 4 {
        return Err("result row has fewer than 4 columns".into());
    }
    let mut out = [0i32; 4];
    for i in 0..4 {
        out[i] = int_of(&cells[i]).unwrap_or(0) as i32;
    }
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn normalizes_local_named_instance() {
        let s = normalize_connection_string(
            "Data Source=.\\INST;Initial Catalog=DB;User ID=u;Password=p");
        assert_eq!(s, "Data Source=localhost\\INST;Initial Catalog=DB;User ID=u;Password=p;\
                       TrustServerCertificate=true");
        let s = normalize_connection_string("Server=tcp:(local),1433;TrustServerCertificate=false");
        assert_eq!(s, "Server=tcp:localhost,1433;TrustServerCertificate=false");
        assert!(Config::from_ado_string(&normalize_connection_string(
            "Data Source=.\\INST;Initial Catalog=DB;User ID=u;Password=p")).is_ok());
    }

    #[test]
    fn database_name_only() {
        assert_eq!(database_name("Data Source=x;Initial Catalog=SRO_X;Password=secret"), "SRO_X");
    }
}

/// Execute the local, operator-configured ADO.NET adapter without placing credentials
/// on the command line. Its JSON output is consumed internally, never logged.
pub fn local_ado_call(config: &std::path::Path, bridge: &std::path::Path, args: &[String]) -> Result<Vec<u8>, String> {
    let mut command = std::process::Command::new("powershell.exe");
    command.args(["-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File"])
        .arg(bridge).arg("-ConfigPath").arg(config).args(args);
    #[cfg(windows)]
    {
        use std::os::windows::process::CommandExt;
        command.creation_flags(0x08000000);
    }
    let output = command.output().map_err(|e| format!("local SQL adapter could not start: {}", e))?;
    if !output.status.success() { return Err("local SQL adapter failed; verify its configuration and SQL access".into()); }
    Ok(output.stdout)
}

pub fn load_topology_ado(config: &std::path::Path, bridge: &std::path::Path) -> Result<Topology, String> {
    let output = local_ado_call(config, bridge, &["-Operation".into(), "Export".into()])?;
    let text = String::from_utf8_lossy(&output);
    serde_json::from_str(text.trim_start_matches('\u{feff}').trim())
        .map_err(|e| format!("local SQL adapter returned an invalid topology: {}", e))
}
