//! Checks against the user's own original binaries; skipped unless the paths are given:
//!
//!   set VSRO_GATEWAY_EXE=...\GatewayServer.exe
//!   set VSRO_GAMESERVER_EXE=...\SR_GameServer.exe
//!   set VSRO_SECURITY_INL=...\JMX_Library\BSNet\security\SecurityConstantsVSRO.inl
//!   cargo test --test original_binaries -- --ignored
//!
//! Nothing read from the binaries is printed.

use std::path::PathBuf;

use certification_server::constants;

fn env_path(name: &str) -> Option<PathBuf> {
    std::env::var_os(name).map(PathBuf::from)
}

#[test]
#[ignore]
fn crc_seeds_from_gateway_match_inl() {
    let (Some(exe), Some(inl)) = (env_path("VSRO_GATEWAY_EXE"), env_path("VSRO_SECURITY_INL"))
    else {
        return;
    };
    let a = constants::load_crc_seeds(&exe).expect("GatewayServer.exe");
    let b = constants::load_crc_seeds(&inl).expect("SecurityConstants .inl");
    assert!(a[..] == b[..], "seed tables differ");
}

#[test]
#[ignore]
fn silk_key_from_game_server() {
    let Some(exe) = env_path("VSRO_GAMESERVER_EXE") else {
        return;
    };
    let key = constants::load_silk_hash_key(&exe).expect("SR_GameServer.exe");
    assert!(key.len() >= 8);
}
