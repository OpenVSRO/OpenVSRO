//! Certification.xml, the configuration file of Replace.Certification (XmlSerializer of
//! CertificationConfig), read as it is. The optional elements marked "extension" are ignored by
//! the .NET tool, so one file serves both.
//!
//! ```xml
//! <CertificationConfig>
//!   <CertificationConnectionString>...SRO_CERTIFICATION...</CertificationConnectionString>
//!   <Billing IP="127.0.0.1" Port="15778">
//!     <ConnectionString>...SRO_VT_ACCOUNT...</ConnectionString>
//!     <WhitelistHosts><string>localhost</string></WhitelistHosts>
//!     <WhitelistIPs><string>127.0.0.1</string></WhitelistIPs>
//!     <SilkHashKeySource>..\SR_GameServer.exe</SilkHashKeySource>   (extension)
//!   </Billing>
//!   <CertificationModule>Certification</CertificationModule>        (extension)
//!   <Security Mode="None" ConstantsSource="..\GatewayServer.exe"/>  (extension)
//!   <Listen IP="" Port=""/>                                         (extension)
//!   <CrashReportDsn>https://key@host/1</CrashReportDsn>             (extension)
//! </CertificationConfig>
//! ```

use std::path::{Path, PathBuf};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum SecurityMode {
    /// Handshake option 0x01, no packet security (what Replace.Certification sends).
    None,
    /// Options 0x06: Blowfish key and count/CRC seeds, as a BSNet server without key exchange
    /// (CServerProcessMain::OnSessionCreated). Needs the CRC seed table.
    Basic,
}

#[derive(Clone, Debug)]
pub struct BillingConfig {
    pub ip: String,
    pub port: u16,
    pub connection_string: String,
    pub whitelist_hosts: Vec<String>,
    pub whitelist_ips: Vec<String>,
    /// SR_GameServer.exe to read the silk data hash key from.
    pub silk_hash_key_source: Option<PathBuf>,
    /// The key itself (alternative to the binary).
    pub silk_hash_key: Option<String>,
}

#[derive(Clone, Debug)]
pub struct Config {
    pub path: PathBuf,
    pub certification_connection_string: String,
    /// Optional local ADO.NET bridge for SQL instances without a TCP listener.
    pub local_sql_bridge: Option<PathBuf>,
    pub billing: Option<BillingConfig>,
    pub certification_module: String,
    pub security_mode: SecurityMode,
    /// GatewayServer.exe or SecurityConstants.inl with the CRC seed table.
    pub security_constants_source: Option<PathBuf>,
    pub listen_ip: Option<String>,
    pub listen_port: Option<u16>,
    /// Sentry DSN of the crash reports, `off` / `0` to turn them off (crash_report.rs).
    pub crash_report_dsn: Option<String>,
}

fn child<'a, 'i>(node: roxmltree::Node<'a, 'i>, name: &str) -> Option<roxmltree::Node<'a, 'i>> {
    node.children().find(|n| n.is_element() && n.tag_name().name().eq_ignore_ascii_case(name))
}

fn child_text(node: roxmltree::Node, name: &str) -> Option<String> {
    child(node, name).map(|n| n.text().unwrap_or("").trim().to_string())
}

fn string_list(node: roxmltree::Node, name: &str) -> Vec<String> {
    match child(node, name) {
        Some(list) => list
            .children()
            .filter(|n| n.is_element())
            .filter_map(|n| n.text().map(|t| t.trim().to_string()))
            .filter(|t| !t.is_empty())
            .collect(),
        None => Vec::new(),
    }
}

fn attr(node: roxmltree::Node, name: &str) -> Option<String> {
    node.attributes()
        .find(|a| a.name().eq_ignore_ascii_case(name))
        .map(|a| a.value().trim().to_string())
        .filter(|v| !v.is_empty())
}

fn resolve(base: &Path, p: &str) -> PathBuf {
    let pb = PathBuf::from(p);
    if pb.is_absolute() { pb } else { base.join(pb) }
}

impl Config {
    pub fn load(path: &Path) -> Result<Config, String> {
        let raw = std::fs::read(path).map_err(|e| format!("cannot read {}: {}", path.display(), e))?;
        let text = String::from_utf8_lossy(&raw);
        Self::parse(text.trim_start_matches('\u{feff}'), path)
    }

    /// Parses the file text; relative paths are resolved against the file's directory.
    pub fn parse(text: &str, path: &Path) -> Result<Config, String> {
        let doc = roxmltree::Document::parse(text).map_err(|e| format!("invalid XML: {}", e))?;
        let root = doc.root_element();
        if !root.tag_name().name().eq_ignore_ascii_case("CertificationConfig") {
            return Err(format!("root element is <{}>, expected <CertificationConfig>",
                               root.tag_name().name()));
        }
        let base = path.parent().map(Path::to_path_buf).unwrap_or_default();
        let cs = child_text(root, "CertificationConnectionString")
            .filter(|s| !s.is_empty())
            .ok_or("CertificationConnectionString is missing")?;
        let billing = match child(root, "Billing") {
            Some(b) => {
                let port = attr(b, "Port").unwrap_or_else(|| "15778".into());
                Some(BillingConfig {
                    ip: attr(b, "IP").unwrap_or_else(|| "127.0.0.1".into()),
                    port: port.parse().map_err(|_| format!("Billing Port '{}' is invalid", port))?,
                    connection_string: child_text(b, "ConnectionString").unwrap_or_default(),
                    whitelist_hosts: string_list(b, "WhitelistHosts"),
                    whitelist_ips: string_list(b, "WhitelistIPs"),
                    silk_hash_key_source: child_text(b, "SilkHashKeySource")
                        .filter(|s| !s.is_empty())
                        .map(|s| resolve(&base, &s)),
                    silk_hash_key: child_text(b, "SilkHashKey").filter(|s| !s.is_empty()),
                })
            }
            None => None,
        };
        let (mode, constants) = match child(root, "Security") {
            Some(s) => {
                let mode = match attr(s, "Mode").as_deref().map(str::to_ascii_lowercase).as_deref() {
                    None | Some("none") => SecurityMode::None,
                    Some("basic") => SecurityMode::Basic,
                    Some(other) => return Err(format!("unknown Security Mode '{}'", other)),
                };
                (mode, attr(s, "ConstantsSource").map(|p| resolve(&base, &p)))
            }
            None => (SecurityMode::None, None),
        };
        let (listen_ip, listen_port) = match child(root, "Listen") {
            Some(l) => {
                let port = match attr(l, "Port") {
                    Some(p) => Some(p.parse::<u16>().map_err(|_| format!("Listen Port '{}'", p))?),
                    None => None,
                };
                (attr(l, "IP"), port)
            }
            None => (None, None),
        };
        Ok(Config {
            path: path.to_path_buf(),
            certification_connection_string: cs,
            local_sql_bridge: child_text(root, "LocalSqlBridge").filter(|s| !s.is_empty()).map(|s| resolve(&base, &s)),
            billing,
            certification_module: child_text(root, "CertificationModule")
                .filter(|s| !s.is_empty())
                .unwrap_or_else(|| "Certification".into()),
            security_mode: mode,
            security_constants_source: constants,
            listen_ip,
            listen_port,
            crash_report_dsn: child_text(root, "CrashReportDsn").filter(|s| !s.is_empty()),
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const SAMPLE: &str = r#"<?xml version="1.0"?>
<CertificationConfig xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xmlns:xsd="http://www.w3.org/2001/XMLSchema">
  <!-- CERTIFICATION DATABASE -->
  <CertificationConnectionString>Data Source=.\SQLEXPRESS;Initial Catalog=SRO_CERTIFICATION;User ID=USER;Password=PASSWORD</CertificationConnectionString>
  <Billing IP="192.0.2.10" Port="15778">
    <ConnectionString>Data Source=.\SQLEXPRESS;Initial Catalog=SRO_VT_ACCOUNT;User ID=USER;Password=PASSWORD</ConnectionString>
    <WhitelistHosts>
      <string>localhost</string>
    </WhitelistHosts>
    <WhitelistIPs>
      <string>127.0.0.1</string>
      <string>192.0.2.10</string>
    </WhitelistIPs>
  </Billing>
</CertificationConfig>"#;

    #[test]
    fn parses_replace_certification_format() {
        let c = Config::parse(SAMPLE, Path::new("C:/srv/Config/Certification.xml")).unwrap();
        assert!(c.certification_connection_string.contains("SRO_CERTIFICATION"));
        let b = c.billing.unwrap();
        assert_eq!(b.ip, "192.0.2.10");
        assert_eq!(b.port, 15778);
        assert!(b.connection_string.contains("SRO_VT_ACCOUNT"));
        assert_eq!(b.whitelist_hosts, ["localhost"]);
        assert_eq!(b.whitelist_ips, ["127.0.0.1", "192.0.2.10"]);
        assert_eq!(c.certification_module, "Certification");
        assert_eq!(c.security_mode, SecurityMode::None);
        assert!(c.listen_port.is_none());
        assert!(c.crash_report_dsn.is_none());
    }

    #[test]
    fn parses_extensions() {
        let text = SAMPLE.replace("</Billing>",
            "<SilkHashKeySource>..\\SR_GameServer.exe</SilkHashKeySource></Billing>\
             <Security Mode=\"Basic\" ConstantsSource=\"gw.exe\"/><Listen IP=\"0.0.0.0\" Port=\"32001\"/>\
             <CrashReportDsn> off </CrashReportDsn>");
        let c = Config::parse(&text, Path::new("C:/srv/Config/Certification.xml")).unwrap();
        assert_eq!(c.security_mode, SecurityMode::Basic);
        assert_eq!(c.security_constants_source.unwrap(), Path::new("C:/srv/Config").join("gw.exe"));
        assert_eq!(c.listen_port, Some(32001));
        assert_eq!(c.listen_ip.as_deref(), Some("0.0.0.0"));
        assert!(c.billing.unwrap().silk_hash_key_source.is_some());
        assert_eq!(c.crash_report_dsn.as_deref(), Some("off"));
    }
}
