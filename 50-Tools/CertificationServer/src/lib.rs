//! Certification and billing server for the vSRO server stack, a drop-in replacement for the
//! community tool Replace.Certification.exe. See README.md.

#[macro_use]
pub mod logging;
pub mod billing;
pub mod cert_server;
pub mod config;
pub mod constants;
pub mod db;
pub mod massive;
pub mod packet;
pub mod security;
pub mod topology;
