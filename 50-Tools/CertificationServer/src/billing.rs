//! The billing web pages the game servers call (ServerCommon/CgiCallForMuiltiFarmMgr.cpp,
//! based on florian0/MiniBillingServer like Replace.Certification's billing part):
//!
//! * `GET /billing_serverstate.asp` -> `1`;
//! * `GET /billing_silkdatacall.asp?JID=<n>` -> `1:<silk own>,<silk gift>,<mileage>,<md5>`
//!   where md5 is the lower-case hex MD5 of `<JID>.<own>.<gift>.<mileage>.<key>`, or an error
//!   code the game server knows: -1 DB connection failed, -2 JID missing, -3 query failed,
//!   -4 user not found, -5 MD5 hashing error (no key configured).
//!
//! Requests from addresses outside the white lists get 403, unknown pages 500 (both with the
//! HTML bodies of the original).

use std::future::Future;
use std::net::{IpAddr, SocketAddr};
use std::pin::Pin;
use std::sync::Arc;

use md5::{Digest, Md5};
use tokio::io::{AsyncReadExt, AsyncWriteExt};
use tokio::net::{TcpListener, TcpStream};

use crate::db;

const LOG: &str = "BillingManager";

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SilkData {
    pub silk_own: i32,
    pub silk_gift: i32,
    pub mileage: i32,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum SilkError {
    Connection(String),
    Query(String),
    UserNotFound(i32),
}

pub type SilkFuture<'a> = Pin<Box<dyn Future<Output = Result<SilkData, SilkError>> + Send + 'a>>;

/// Where silk data comes from: the account database, or a fixed table in tests.
pub trait SilkSource: Send + Sync {
    fn get_silk(&self, jid: i32) -> SilkFuture<'_>;
}

/// `_GetSilkDataForGameServer` of the account database; one connection, reopened after a
/// failure.
pub struct SqlSilkSource {
    connection_string: String,
    client: tokio::sync::Mutex<Option<db::SqlClient>>,
}

impl SqlSilkSource {
    pub fn new(connection_string: String) -> Self {
        SqlSilkSource { connection_string, client: tokio::sync::Mutex::new(None) }
    }

    async fn query(&self, jid: i32) -> Result<SilkData, SilkError> {
        let mut guard = self.client.lock().await;
        if guard.is_none() {
            *guard = Some(db::connect(&self.connection_string).await
                .map_err(|e| SilkError::Connection(e.to_string()))?);
        }
        let r = db::get_silk_data(guard.as_mut().unwrap(), jid).await;
        match r {
            Ok([ret, own, gift, mileage]) => {
                trace!(LOG, "_GetSilkDataForGameServer ({}): {} {} {} {}", jid, ret, own, gift,
                       mileage);
                if ret != 0 {
                    return Err(SilkError::UserNotFound(jid));
                }
                Ok(SilkData { silk_own: own, silk_gift: gift, mileage })
            }
            Err(e) => {
                *guard = None;
                Err(SilkError::Query(e))
            }
        }
    }
}

impl SilkSource for SqlSilkSource {
    fn get_silk(&self, jid: i32) -> SilkFuture<'_> {
        Box::pin(self.query(jid))
    }
}

pub struct BillingContext {
    pub whitelist_hosts: Vec<String>,
    pub whitelist_ips: Vec<IpAddr>,
    pub silk_hash_key: Option<String>,
    pub source: Box<dyn SilkSource>,
}

pub fn md5_hex(text: &str) -> String {
    Md5::digest(text.as_bytes()).iter().map(|b| format!("{:02x}", b)).collect()
}

/// Body of the silk data answer.
pub fn silk_answer(jid: i32, d: &SilkData, key: &str) -> String {
    let hash = md5_hex(&format!("{}.{}.{}.{}.{}", jid, d.silk_own, d.silk_gift, d.mileage, key));
    format!("1:{},{},{},{}", d.silk_own, d.silk_gift, d.mileage, hash)
}

pub struct Response {
    pub status: u16,
    pub reason: &'static str,
    pub body: String,
}

impl Response {
    fn ok(body: impl Into<String>) -> Self {
        Response { status: 200, reason: "OK", body: body.into() }
    }
}

fn query_param(query: &str, name: &str) -> Option<String> {
    for pair in query.split('&') {
        let (k, v) = pair.split_once('=').unwrap_or((pair, ""));
        if k.eq_ignore_ascii_case(name) {
            return Some(percent_decode(v));
        }
    }
    None
}

fn percent_decode(s: &str) -> String {
    let b = s.as_bytes();
    let mut out = Vec::with_capacity(b.len());
    let mut i = 0;
    while i < b.len() {
        match b[i] {
            b'+' => out.push(b' '),
            b'%' if i + 2 < b.len() => {
                let hex = |c: u8| (c as char).to_digit(16);
                match (hex(b[i + 1]), hex(b[i + 2])) {
                    (Some(h), Some(l)) => {
                        out.push((h * 16 + l) as u8);
                        i += 2;
                    }
                    _ => out.push(b'%'),
                }
            }
            c => out.push(c),
        }
        i += 1;
    }
    String::from_utf8_lossy(&out).into_owned()
}

impl BillingContext {
    async fn allowed(&self, ip: IpAddr) -> bool {
        let ip = match ip {
            IpAddr::V6(v6) => v6.to_ipv4_mapped().map(IpAddr::V4).unwrap_or(IpAddr::V6(v6)),
            v4 => v4,
        };
        if self.whitelist_ips.contains(&ip) {
            return true;
        }
        for host in &self.whitelist_hosts {
            if let Ok(addrs) = tokio::net::lookup_host((host.as_str(), 0)).await {
                for a in addrs {
                    if a.ip() == ip {
                        return true;
                    }
                }
            }
        }
        false
    }

    /// Answers one request target (path and query) from `peer`.
    pub async fn respond(&self, peer: IpAddr, target: &str) -> Response {
        trace!(LOG, "REQUEST: {}", target);
        if !self.allowed(peer).await {
            error!(LOG, "Access Denied: {} from {}", target, peer);
            return Response { status: 403, reason: "Access denied",
                              body: "<HTML><BODY>Access denied</BODY></HTML>".into() };
        }
        let (path, query) = target.split_once('?').unwrap_or((target, ""));
        let path = percent_decode(path).to_ascii_lowercase();
        match path.as_str() {
            "/billing_serverstate.asp" => Response::ok("1"),
            "/billing_silkdatacall.asp" => {
                let jid = match query_param(query, "JID").and_then(|v| v.trim().parse::<i32>().ok()) {
                    Some(j) => j,
                    None => {
                        warn!(LOG, "Handle: Invalid JID format");
                        return Response::ok("-2");
                    }
                };
                let Some(key) = self.silk_hash_key.as_deref() else {
                    error!(LOG, "silk data for JID {}: no silk hash key configured", jid);
                    return Response::ok("-5");
                };
                match self.source.get_silk(jid).await {
                    Ok(d) => Response::ok(silk_answer(jid, &d, key)),
                    Err(SilkError::Connection(e)) => {
                        error!(LOG, "account DB connection failed: {}", e);
                        Response::ok("-1")
                    }
                    Err(SilkError::Query(e)) => {
                        error!(LOG, "_GetSilkDataForGameServer ({}) failed: {}", jid, e);
                        Response::ok("-3")
                    }
                    Err(SilkError::UserNotFound(j)) => {
                        warn!(LOG, "_GetSilkDataForGameServer ({}): user not found", j);
                        Response::ok("-4")
                    }
                }
            }
            _ => {
                error!(LOG, "Unhandled Request");
                Response { status: 500, reason: "Internal Server error",
                           body: "<HTML><BODY>Unhandled Request</BODY></HTML>".into() }
            }
        }
    }
}

async fn serve_connection(mut stream: TcpStream, peer: SocketAddr, ctx: Arc<BillingContext>) {
    let mut buf = Vec::new();
    let mut chunk = [0u8; 1024];
    // Request head only (the pages are GET requests without a body).
    loop {
        match tokio::time::timeout(std::time::Duration::from_secs(10),
                                   stream.read(&mut chunk)).await {
            Ok(Ok(0)) | Err(_) | Ok(Err(_)) => return,
            Ok(Ok(n)) => buf.extend_from_slice(&chunk[..n]),
        }
        if buf.windows(4).any(|w| w == b"\r\n\r\n") || buf.windows(2).any(|w| w == b"\n\n") {
            break;
        }
        if buf.len() > 16 * 1024 {
            return;
        }
    }
    let head = String::from_utf8_lossy(&buf);
    let line = head.lines().next().unwrap_or("");
    let mut parts = line.split_whitespace();
    let method = parts.next().unwrap_or("");
    let target = parts.next().unwrap_or("/");
    let target = match target.find("://") {
        // absolute form: drop scheme and authority
        Some(i) => target[i + 3..].find('/').map(|j| &target[i + 3 + j..]).unwrap_or("/"),
        None => target,
    };
    let resp = if method.eq_ignore_ascii_case("GET") || method.eq_ignore_ascii_case("POST")
        || method.eq_ignore_ascii_case("HEAD") {
        ctx.respond(peer.ip(), target).await
    } else {
        Response { status: 405, reason: "Method Not Allowed", body: String::new() }
    };
    let body = if method.eq_ignore_ascii_case("HEAD") { "" } else { resp.body.as_str() };
    let out = format!("HTTP/1.1 {} {}\r\nContent-Type: text/html; charset=utf-8\r\n\
                       Content-Length: {}\r\nConnection: close\r\n\r\n{}",
                      resp.status, resp.reason, resp.body.len(), body);
    let _ = stream.write_all(out.as_bytes()).await;
    let _ = stream.shutdown().await;
}

pub async fn run(listener: TcpListener, ctx: Arc<BillingContext>) {
    if let Ok(a) = listener.local_addr() {
        info!(LOG, "Listening on http://{}/", a);
    }
    loop {
        match listener.accept().await {
            Ok((stream, peer)) => {
                let ctx = ctx.clone();
                tokio::spawn(serve_connection(stream, peer, ctx));
            }
            Err(e) => {
                error!(LOG, "accept failed: {}", e);
                tokio::time::sleep(std::time::Duration::from_millis(100)).await;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    struct Fixed;
    impl SilkSource for Fixed {
        fn get_silk(&self, jid: i32) -> SilkFuture<'_> {
            Box::pin(async move {
                match jid {
                    5 => Ok(SilkData { silk_own: 100, silk_gift: 20, mileage: 3 }),
                    6 => Err(SilkError::Query("boom".into())),
                    _ => Err(SilkError::UserNotFound(jid)),
                }
            })
        }
    }

    fn ctx(key: Option<&str>) -> BillingContext {
        BillingContext { whitelist_hosts: vec![], whitelist_ips: vec!["127.0.0.1".parse().unwrap()],
                         silk_hash_key: key.map(str::to_string), source: Box::new(Fixed) }
    }

    #[test]
    fn answer_matches_game_server_parser() {
        // GetSilkData: "%d.%d.%d.%d.%s" (JID, silk, gift, point, key), MD5 hex compared with
        // the text after the third value.
        let a = silk_answer(5, &SilkData { silk_own: 100, silk_gift: 20, mileage: 3 }, "KEY");
        assert_eq!(a, format!("1:100,20,3,{}", md5_hex("5.100.20.3.KEY")));
        assert_eq!(md5_hex("abc"), "900150983cd24fb0d6963f7d28e17f72");
    }

    #[tokio::test]
    async fn pages() {
        let c = ctx(Some("KEY"));
        let lo: IpAddr = "127.0.0.1".parse().unwrap();
        assert_eq!(c.respond(lo, "/billing_serverstate.asp").await.body, "1");
        assert_eq!(c.respond(lo, "/Billing_ServerState.asp").await.body, "1");
        let r = c.respond(lo, "/billing_silkdatacall.asp?JID=5").await;
        assert!(r.body.starts_with("1:100,20,3,"));
        assert_eq!(c.respond(lo, "/billing_silkdatacall.asp").await.body, "-2");
        assert_eq!(c.respond(lo, "/billing_silkdatacall.asp?JID=x").await.body, "-2");
        assert_eq!(c.respond(lo, "/billing_silkdatacall.asp?JID=6").await.body, "-3");
        assert_eq!(c.respond(lo, "/billing_silkdatacall.asp?JID=7").await.body, "-4");
        assert_eq!(c.respond(lo, "/other.asp").await.status, 500);
        let r = c.respond("10.1.2.3".parse().unwrap(), "/billing_serverstate.asp").await;
        assert_eq!(r.status, 403);
        assert_eq!(r.body, "<HTML><BODY>Access denied</BODY></HTML>");
        assert_eq!(ctx(None).respond(lo, "/billing_silkdatacall.asp?JID=5").await.body, "-5");
    }

    #[test]
    fn percent_decoding() {
        assert_eq!(percent_decode("a%20b+c"), "a b c");
        assert_eq!(percent_decode("100%"), "100%");
    }
}
