//! Logging in the layout of the NLog.config shipped with Replace.Certification:
//!
//! * console, every level: `HH:mm:ss   <logger, 16 chars>  <level, 5 chars>   <message>`,
//!   coloured like NLog's default ColoredConsole row rules;
//! * file, Warn and above: `<base dir>/logs/<logger>_<yyyy-MM-dd>.log`, tab separated
//!   `time, level, message` (NLog CsvLayout with automatic quoting).

use std::fs::{self, OpenOptions};
use std::io::Write;
use std::path::{Path, PathBuf};
use std::sync::{Mutex, OnceLock};

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub enum Level {
    Trace,
    Debug,
    Info,
    Warn,
    Error,
    Fatal,
}

impl Level {
    pub fn name(self) -> &'static str {
        match self {
            Level::Trace => "Trace",
            Level::Debug => "Debug",
            Level::Info => "Info",
            Level::Warn => "Warn",
            Level::Error => "Error",
            Level::Fatal => "Fatal",
        }
    }

    // NLog default row highlighting: Fatal red on white, Error yellow, Warn magenta,
    // Info white, Debug gray, Trace dark gray.
    fn color(self) -> &'static str {
        match self {
            Level::Trace => "\x1b[90m",
            Level::Debug => "\x1b[37m",
            Level::Info => "\x1b[97m",
            Level::Warn => "\x1b[95m",
            Level::Error => "\x1b[93m",
            Level::Fatal => "\x1b[91;107m",
        }
    }
}

struct Logger {
    log_dir: Option<PathBuf>,
    console_level: Level,
    file_level: Level,
    color: bool,
}

static LOGGER: OnceLock<Mutex<Logger>> = OnceLock::new();

fn logger() -> &'static Mutex<Logger> {
    LOGGER.get_or_init(|| {
        Mutex::new(Logger {
            log_dir: None,
            console_level: Level::Trace,
            file_level: Level::Warn,
            color: false,
        })
    })
}

/// Sets the directory the `logs` folder is created in (NLog `${basedir}`) and enables the
/// console colours when the console supports them. Without a call only the console is written.
pub fn init(base_dir: &Path, console_level: Level) {
    let color = enable_console_colors();
    let mut l = logger().lock().unwrap_or_else(|e| e.into_inner());
    l.log_dir = Some(base_dir.join("logs"));
    l.console_level = console_level;
    l.color = color;
}

/// Quotes a CSV column the way NLog's CsvLayout (quoting Auto) does: only when it contains the
/// delimiter, a quote or a line break.
pub fn csv_column(text: &str) -> String {
    if text.contains('\t') || text.contains('"') || text.contains('\n') || text.contains('\r') {
        format!("\"{}\"", text.replace('"', "\"\""))
    } else {
        text.to_string()
    }
}

/// Console line without colour codes.
pub fn format_console_line(time: &str, name: &str, level: Level, message: &str) -> String {
    let mut padded: String = name.chars().take(16).collect();
    while padded.chars().count() < 16 {
        padded.push(' ');
    }
    format!("{}   {}  {:<5}   {}", time, padded, level.name(), message)
}

pub fn log(name: &str, level: Level, message: &str) {
    let now = chrono::Local::now();
    let time = now.format("%H:%M:%S").to_string();
    let l = logger().lock().unwrap_or_else(|e| e.into_inner());
    if level >= l.console_level {
        let line = format_console_line(&time, name, level, message);
        let mut out = std::io::stdout().lock();
        if l.color {
            let _ = writeln!(out, "{}{}\x1b[0m", level.color(), line);
        } else {
            let _ = writeln!(out, "{}", line);
        }
    }
    if level >= l.file_level {
        if let Some(dir) = &l.log_dir {
            let _ = fs::create_dir_all(dir);
            let path = dir.join(format!("{}_{}.log", name, now.format("%Y-%m-%d")));
            if let Ok(mut f) = OpenOptions::new().create(true).append(true).open(path) {
                let _ = writeln!(f, "{}\t{}\t{}", time, level.name(), csv_column(message));
            }
        }
    }
}

#[cfg(windows)]
fn enable_console_colors() -> bool {
    use windows_sys::Win32::System::Console::{
        GetConsoleMode, GetStdHandle, SetConsoleMode, ENABLE_VIRTUAL_TERMINAL_PROCESSING,
        STD_OUTPUT_HANDLE,
    };
    // SAFETY: plain Win32 console calls on the process' own output handle.
    unsafe {
        let handle = GetStdHandle(STD_OUTPUT_HANDLE);
        let mut mode = 0u32;
        if GetConsoleMode(handle, &mut mode) == 0 {
            return false;
        }
        SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0
    }
}

#[cfg(not(windows))]
fn enable_console_colors() -> bool {
    false
}

#[macro_export]
macro_rules! log_at {
    ($level:expr, $name:expr, $($arg:tt)*) => {
        $crate::logging::log($name, $level, &format!($($arg)*))
    };
}
#[macro_export]
macro_rules! trace { ($name:expr, $($arg:tt)*) => { $crate::log_at!($crate::logging::Level::Trace, $name, $($arg)*) }; }
#[macro_export]
macro_rules! debug { ($name:expr, $($arg:tt)*) => { $crate::log_at!($crate::logging::Level::Debug, $name, $($arg)*) }; }
#[macro_export]
macro_rules! info { ($name:expr, $($arg:tt)*) => { $crate::log_at!($crate::logging::Level::Info, $name, $($arg)*) }; }
#[macro_export]
macro_rules! warn { ($name:expr, $($arg:tt)*) => { $crate::log_at!($crate::logging::Level::Warn, $name, $($arg)*) }; }
#[macro_export]
macro_rules! error { ($name:expr, $($arg:tt)*) => { $crate::log_at!($crate::logging::Level::Error, $name, $($arg)*) }; }
#[macro_export]
macro_rules! fatal { ($name:expr, $($arg:tt)*) => { $crate::log_at!($crate::logging::Level::Fatal, $name, $($arg)*) }; }

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn console_layout_matches_nlog_config() {
        let line = format_console_line("12:34:56", "ServerInterface", Level::Info, "hello");
        assert_eq!(line, "12:34:56   ServerInterface   Info    hello");
        let long = format_console_line("00:00:00", "CertificationManager", Level::Warn, "x");
        assert_eq!(long, "00:00:00   CertificationMan  Warn    x");
    }

    #[test]
    fn csv_quoting() {
        assert_eq!(csv_column("plain"), "plain");
        assert_eq!(csv_column("a\tb"), "\"a\tb\"");
        assert_eq!(csv_column("say \"hi\""), "\"say \"\"hi\"\"\"");
    }
}
