//! CertificationServer.exe [path\to\Certification.xml] [--check]
//!
//! Without a path the configuration is looked up as `Config\Certification.xml` and
//! `Certification.xml` next to the executable, then in the current directory. `--check` loads
//! the configuration, the certification tables and the runtime constants, prints a summary and
//! exits without listening.

use std::net::IpAddr;
use std::path::{Path, PathBuf};
use std::sync::Arc;

use certification_server::billing::{self, BillingContext, SqlSilkSource};
use certification_server::cert_server::{self, ServerContext, ShardDb};
use certification_server::config::{Config, SecurityMode};
use certification_server::security::CrcTable;
use certification_server::topology::{state, Topology};
use certification_server::{constants, crash_report, db, logging};
use certification_server::{error, fatal, info, warn};

const LOG: &str = "Program";

fn exe_dir() -> PathBuf {
    std::env::current_exe()
        .ok()
        .and_then(|p| p.parent().map(Path::to_path_buf))
        .unwrap_or_else(|| PathBuf::from("."))
}

fn find_config(arg: Option<&str>) -> Option<PathBuf> {
    if let Some(a) = arg {
        return Some(PathBuf::from(a));
    }
    let exe = exe_dir();
    let cwd = std::env::current_dir().unwrap_or_else(|_| PathBuf::from("."));
    [exe.join("Config").join("Certification.xml"), exe.join("Certification.xml"),
     cwd.join("Config").join("Certification.xml"), cwd.join("Certification.xml")]
        .into_iter()
        .find(|p| p.is_file())
}

fn summary(t: &Topology) -> String {
    format!("{} modules, {} contents, {} divisions, {} farms, {} farm contents, {} shards, \
             {} machines, {} bodies, {} cords",
            t.modules.len(), t.contents.len(), t.divisions.len(), t.farms.len(),
            t.farm_contents.len(), t.shards.len(), t.machines.len(), t.bodies.len(),
            t.cords.len())
}

#[cfg(windows)]
fn esc_pressed() -> bool {
    extern "C" {
        fn _kbhit() -> i32;
        fn _getch() -> i32;
    }
    use windows_sys::Win32::System::Console::{
        GetConsoleMode, GetStdHandle, STD_INPUT_HANDLE,
    };
    // SAFETY: CRT console functions without arguments.
    unsafe {
        let input = GetStdHandle(STD_INPUT_HANDLE);
        let mut mode = 0u32;
        if input.is_null() || GetConsoleMode(input, &mut mode) == 0 {
            return false;
        }
        while _kbhit() != 0 {
            if _getch() == 27 {
                return true;
            }
        }
    }
    false
}

#[cfg(not(windows))]
fn esc_pressed() -> bool {
    false
}

fn silk_key(cfg: &certification_server::config::BillingConfig) -> Option<String> {
    if let Some(k) = &cfg.silk_hash_key {
        return Some(k.clone());
    }
    let src = cfg.silk_hash_key_source.as_ref()?;
    match constants::load_silk_hash_key(src) {
        Ok(k) => Some(k),
        Err(e) => {
            error!("BillingManager", "silk hash key not loaded: {}", e);
            None
        }
    }
}

#[cfg(windows)]
struct StopEvent(usize);

#[cfg(windows)]
impl Drop for StopEvent {
    fn drop(&mut self) {
        use windows_sys::Win32::Foundation::CloseHandle;
        // SAFETY: this is the handle returned by OpenEventW below.
        unsafe {
            CloseHandle(self.0 as _);
        }
    }
}

#[cfg(windows)]
fn open_stop_event(name: &str) -> Result<StopEvent, String> {
    use std::os::windows::ffi::OsStrExt;
    use windows_sys::Win32::System::Threading::{OpenEventW, SYNCHRONIZE};

    let wide: Vec<u16> = std::ffi::OsStr::new(name).encode_wide().chain(Some(0)).collect();
    // SAFETY: wide is NUL-terminated and remains alive for the call.
    let handle = unsafe { OpenEventW(SYNCHRONIZE, 0, wide.as_ptr()) };
    if handle.is_null() {
        return Err(format!(
            "OpenEventW failed for SMC stop event (error {})",
            std::io::Error::last_os_error()
        ));
    }
    Ok(StopEvent(handle as usize))
}

#[cfg(not(windows))]
struct StopEvent;

#[cfg(not(windows))]
fn open_stop_event(_name: &str) -> Result<StopEvent, String> {
    Err("--control-event is supported only on Windows".into())
}

async fn wait_for_exit_with_control(stop_event: Option<usize>) {
    let esc = tokio::task::spawn_blocking(move || loop {
        if esc_pressed() {
            return;
        }
        #[cfg(windows)]
        if let Some(raw_handle) = stop_event {
            use windows_sys::Win32::System::Threading::{WaitForSingleObject, WAIT_OBJECT_0};
            // SAFETY: the owner keeps the opened event handle alive until this task returns.
            if unsafe { WaitForSingleObject(raw_handle as _, 0) } == WAIT_OBJECT_0 {
                return;
            }
        }
        std::thread::sleep(std::time::Duration::from_millis(50));
    });
    tokio::select! {
        _ = tokio::signal::ctrl_c() => {}
        _ = esc => {}
    }
}

async fn run() -> i32 {
    let args: Vec<String> = std::env::args().skip(1).collect();
    if args.iter().any(|a| a == "-h" || a == "--help" || a == "/?") {
        println!("usage: CertificationServer.exe [Certification.xml] [--check] \
                 [--control-event NAME]");
        return 0;
    }
    let mut check = false;
    let mut path_arg = None;
    let mut control_event_name = None;
    let mut i = 0;
    while i < args.len() {
        match args[i].as_str() {
            "--check" => check = true,
            "--control-event" => {
                i += 1;
                if i >= args.len() || args[i].starts_with("--") {
                    eprintln!("--control-event requires an event name");
                    return 1;
                }
                control_event_name = Some(args[i].as_str());
            }
            arg if arg.starts_with("--") => {
                eprintln!("unknown option: {}", arg);
                return 1;
            }
            arg => {
                if path_arg.is_some() {
                    eprintln!("only one configuration path may be specified");
                    return 1;
                }
                path_arg = Some(arg);
            }
        }
        i += 1;
    }
    logging::init(&exe_dir(), logging::Level::Trace);

    let Some(path) = find_config(path_arg) else {
        fatal!(LOG, "Config\\Certification.xml not found (pass the path as argument)");
        return 1;
    };
    let cfg = Config::load(&path);
    // Not in Replace.Certification: panics are reported (crash_report.rs); kept until run ends.
    let _crash_report =
        crash_report::init(cfg.as_ref().ok().and_then(|c| c.crash_report_dsn.as_deref()));
    let cfg = match cfg {
        Ok(c) => c,
        Err(e) => {
            fatal!(LOG, "Failed to deserialize config {}: {}", path.display(), e);
            return 1;
        }
    };
    info!(LOG, "config: {}", path.display());

    let crc_table = match (cfg.security_mode, &cfg.security_constants_source) {
        (SecurityMode::None, _) => None,
        (SecurityMode::Basic, None) => {
            fatal!(LOG, "Security Mode=\"Basic\" needs ConstantsSource (GatewayServer.exe or \
                         SecurityConstants.inl)");
            return 1;
        }
        (SecurityMode::Basic, Some(src)) => match constants::load_crc_seeds(src) {
            Ok(seeds) => Some(Arc::new(CrcTable::from_seeds(&seeds))),
            Err(e) => {
                fatal!(LOG, "security constants: {}", e);
                return 1;
            }
        },
    };

    let cs = &cfg.certification_connection_string;
    let mut client = match db::connect(cs).await {
        Ok(c) => c,
        Err(e) => {
            fatal!("CertificationManager", "cannot connect to {}: {}", db::database_name(cs), e);
            return 1;
        }
    };
    let mut topo = match db::load_topology(&mut client, &cfg.certification_module).await {
        Ok(t) => t,
        Err(e) => {
            fatal!("CertificationManager", "loading {} failed: {}", db::database_name(cs), e);
            return 1;
        }
    };
    drop(client);
    match topo.finish_load() {
        Ok(warnings) => {
            for w in warnings {
                fatal!("CertificationManager", "{}", w);
            }
        }
        Err(e) => {
            fatal!("CertificationManager", "{}", e);
            return 1;
        }
    }
    info!("CertificationManager", "loaded {}: {}", db::database_name(cs), summary(&topo));

    let machine = topo.cert_machine().cloned().expect("checked by finish_load");
    let body = topo.cert_body().cloned().expect("checked by finish_load");
    let listen_ip = cfg.listen_ip.clone().unwrap_or_else(|| machine.private_ip.clone());
    let listen_port = cfg.listen_port.unwrap_or(body.bind_port);

    if check {
        println!("certification body #{} on {}:{} (machine {})", body.id, listen_ip, listen_port,
                 machine.name);
        println!("security mode: {:?}{}", cfg.security_mode,
                 if crc_table.is_some() { " (CRC seed table loaded)" } else { "" });
        if let Some(b) = &cfg.billing {
            let key = silk_key(b);
            println!("billing on {}:{}, account DB {}, silk hash key {}", b.ip, b.port,
                     db::database_name(&b.connection_string),
                     match &key {
                         Some(k) => format!("loaded ({} characters)", k.len()),
                         None => "missing".into(),
                     });
        }
        return 0;
    }

    let stop_event = match control_event_name {
        Some(name) => match open_stop_event(name) {
            Ok(event) => Some(event),
            Err(e) => {
                fatal!(LOG, "{}", e);
                return 1;
            }
        },
        None => None,
    };

    let shard_db = Some(ShardDb::new(cs.clone()));
    let ctx = Arc::new(ServerContext::new(topo, cfg.security_mode, crc_table, shard_db));
    let listener = match tokio::net::TcpListener::bind((listen_ip.as_str(), listen_port)).await {
        Ok(l) => l,
        Err(e) => {
            fatal!(LOG, "cannot listen on {}:{}: {}", listen_ip, listen_port, e);
            return 1;
        }
    };
    tokio::spawn(cert_server::run(listener, ctx.clone()));

    if let Some(b) = &cfg.billing {
        let mut ips: Vec<IpAddr> = Vec::new();
        for s in &b.whitelist_ips {
            match s.parse() {
                Ok(ip) => ips.push(ip),
                Err(_) => warn!("BillingManager", "WhitelistIPs: '{}' is not an address", s),
            }
        }
        let bctx = Arc::new(BillingContext {
            whitelist_hosts: b.whitelist_hosts.clone(),
            whitelist_ips: ips,
            silk_hash_key: silk_key(b),
            source: Box::new(SqlSilkSource::new(b.connection_string.clone())),
        });
        if bctx.silk_hash_key.is_none() {
            warn!("BillingManager", "no silk hash key: billing_silkdatacall.asp answers -5");
        }
        match tokio::net::TcpListener::bind((b.ip.as_str(), b.port)).await {
            Ok(l) => {
                tokio::spawn(billing::run(l, bctx));
            }
            Err(e) => error!("BillingManager", "cannot listen on {}:{}: {}", b.ip, b.port, e),
        }
    }

    info!(LOG, "Certification server started on {}:{}", listen_ip, listen_port);
    info!(LOG, "Press ESC to exit...");
    wait_for_exit_with_control(stop_event.as_ref().map(|event| event.0)).await;
    if let Ok(mut t) = ctx.topology.lock() {
        let id = t.cert_body().map(|b| b.id);
        if let Some(b) = t.bodies.iter_mut().find(|b| Some(b.id) == id) {
            b.state = state::EXIT;
        }
    }
    info!(LOG, "Certification server stopped");
    0
}

fn main() {
    let rt = tokio::runtime::Builder::new_multi_thread().enable_all().build()
        .expect("tokio runtime");
    let code = rt.block_on(run());
    rt.shutdown_timeout(std::time::Duration::from_millis(500));
    std::process::exit(code);
}
