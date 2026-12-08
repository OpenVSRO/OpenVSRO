//! Packet security of the BSNet layer (10-Library/BSNet/security/Security.cpp and
//! SockStream.cpp): the 0x5000 handshake options, Blowfish over the packet after the size word,
//! the count byte generator and the table-driven CRC byte.
//!
//! The CRC seed table is not part of this source. It is loaded at runtime from the original
//! binaries or a generated SecurityConstants.inl (see `constants.rs`) and only needed when the
//! handshake enables the count/CRC bytes.

use std::sync::Arc;

use blowfish::cipher::generic_array::GenericArray;
use blowfish::cipher::{BlockDecrypt, BlockEncrypt, KeyInit};
use blowfish::BlowfishLE;

use crate::packet::{Packet, ENCRYPTED_FLAG, HEADER_SIZE, SIZE_MASK};

pub const OPT_NONE: u8 = 0x01;
pub const OPT_BLOWFISH: u8 = 0x02;
pub const OPT_COUNT_CRC: u8 = 0x04;
pub const OPT_KEY_EXCHANGE: u8 = 0x08;
pub const OPT_CHALLENGE: u8 = 0x10;

/// Which end of the connection a security state belongs to (CSockStream::m_nRole).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Role {
    /// Accepted socket (server side): checks count/CRC of received packets, sends zeros.
    Accepted,
    /// Connected socket (client side): signs its packets with count/CRC.
    Connected,
}

/// SECURITY_HANDSHAKE_PARAM as carried by the first 0x5000 message.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct HandshakeParams {
    pub options: u8,
    pub count_seed: u32,
    pub crc_seed: u32,
    pub blowfish_key: [u8; 8],
}

impl HandshakeParams {
    /// Payload of the 0x5000 message (CSockStream::SendHandshakeRequest, without key exchange).
    pub fn encode(&self) -> Vec<u8> {
        let mut v = vec![self.options];
        if self.options & OPT_BLOWFISH != 0 {
            v.extend_from_slice(&self.blowfish_key);
        }
        if self.options & OPT_COUNT_CRC != 0 {
            v.extend_from_slice(&self.count_seed.to_le_bytes());
            v.extend_from_slice(&self.crc_seed.to_le_bytes());
        }
        v
    }

    /// Client side reading of the 0x5000 message (OnMsgReceivedBeforeHandshake).
    pub fn decode(payload: &[u8]) -> Result<Self, String> {
        let mut r = crate::packet::PacketReader::new(payload);
        let options = r.u8().map_err(|e| e.to_string())?;
        let mut p = HandshakeParams { options, count_seed: 0, crc_seed: 0, blowfish_key: [0; 8] };
        if options & OPT_BLOWFISH != 0 {
            p.blowfish_key.copy_from_slice(r.bytes(8).map_err(|e| e.to_string())?);
        }
        if options & OPT_COUNT_CRC != 0 {
            p.count_seed = r.u32().map_err(|e| e.to_string())?;
            p.crc_seed = r.u32().map_err(|e| e.to_string())?;
        }
        Ok(p)
    }
}

/// 256 x 256 CRC table, one row per seed polynomial (Security_BuildCrcTableFrom).
pub struct CrcTable {
    rows: Vec<u32>,
}

impl CrcTable {
    pub fn from_seeds(seeds: &[u32; 256]) -> Self {
        let mut rows = Vec::with_capacity(256 * 256);
        for &poly in seeds.iter() {
            for i in 0..256u32 {
                let mut v = i;
                for _ in 0..8 {
                    v = if v & 1 != 0 { (v >> 1) ^ poly } else { v >> 1 };
                }
                rows.push(v);
            }
        }
        CrcTable { rows }
    }

    /// Security_ComputeCrcByte: CRC from 0xFFFFFFFF over the bytes with the row of the seed,
    /// returning the sum of the four bytes of the result.
    pub fn crc_byte(&self, seed: u8, data: &[u8]) -> u8 {
        let row = &self.rows[(seed as usize) << 8..((seed as usize) << 8) + 256];
        let mut v: u32 = 0xFFFF_FFFF;
        for &b in data {
            v = row[((v ^ b as u32) & 0xFF) as usize] ^ (v >> 8);
        }
        (v as u8)
            .wrapping_add((v >> 8) as u8)
            .wrapping_add((v >> 16) as u8)
            .wrapping_add((v >> 24) as u8)
    }
}

/// Security_LFSR32: 32 steps of the count seed generator.
pub fn lfsr32(mut v: u32) -> u32 {
    for _ in 0..32 {
        let bit = (v ^ (v >> 1) ^ (v >> 2) ^ (v >> 3) ^ (v >> 5) ^ (v >> 7)) & 1;
        v = (v.rotate_right(1) & 0xFFFF_FFFE) | bit;
    }
    v
}

#[derive(Debug)]
pub enum SecurityError {
    BadSize,
    NotSupported,
    BadCount,
    BadCrc,
    MissingCrcTable,
}

impl std::fmt::Display for SecurityError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        let s = match self {
            SecurityError::BadSize => "INVALID_MSGSIZE",
            SecurityError::NotSupported => "encrypted packet without Blowfish",
            SecurityError::BadCount => "INVALID_SEQUENCE (count byte)",
            SecurityError::BadCrc => "INVALID_CHECKSUM (crc byte)",
            SecurityError::MissingCrcTable => "count/CRC requested without CRC seed table",
        };
        f.write_str(s)
    }
}

impl std::error::Error for SecurityError {}

/// SECURITY_STATE of one session.
pub struct SecurityState {
    pub role: Role,
    pub options: u8,
    count: u8,
    count_mul: u8,
    count_add: u8,
    crc_seed: u8,
    blowfish: Option<BlowfishLE>,
    crc_table: Option<Arc<CrcTable>>,
    /// Count seed used when the handshake carries 0; only the client side can meet it.
    default_count_seed: Option<u32>,
}

impl SecurityState {
    pub fn new(role: Role) -> Self {
        SecurityState {
            role,
            options: 0,
            count: 0,
            count_mul: 0,
            count_add: 0,
            crc_seed: 0,
            blowfish: None,
            crc_table: None,
            default_count_seed: None,
        }
    }

    /// Security_ApplyHandshakeFlags.
    pub fn apply(&mut self, p: &HandshakeParams, crc_table: Option<Arc<CrcTable>>,
                 default_count_seed: Option<u32>) -> Result<(), SecurityError> {
        self.options = p.options;
        self.default_count_seed = default_count_seed;
        if p.options & OPT_NONE != 0 {
            return Ok(());
        }
        if p.options & OPT_BLOWFISH != 0 {
            self.blowfish = Some(BlowfishLE::new_from_slice(&p.blowfish_key)
                .expect("8-byte Blowfish key"));
        }
        if p.options & OPT_COUNT_CRC != 0 {
            let table = crc_table.ok_or(SecurityError::MissingCrcTable)?;
            let mut seed = p.count_seed;
            if seed == 0 {
                seed = self.default_count_seed.ok_or(SecurityError::MissingCrcTable)?;
            }
            seed = lfsr32(seed);
            let d1 = seed;
            seed = lfsr32(seed);
            let d2 = seed;
            seed = lfsr32(seed);
            let d3 = seed;
            seed = lfsr32(seed);
            let d4 = seed;
            let mut mul = (d1 ^ d2) as u8;
            if mul == 0 {
                mul = 1;
            }
            let mut add = (d4 ^ d3) as u8;
            if add == 0 {
                add = 1;
            }
            self.count = mul ^ add;
            self.count_mul = mul;
            self.count_add = add;
            self.crc_seed = if p.crc_seed as u8 == 0 { 1 } else { p.crc_seed as u8 };
            self.crc_table = Some(table);
        }
        Ok(())
    }

    fn uses_count_crc(&self) -> bool {
        self.options & OPT_NONE == 0 && self.options & OPT_COUNT_CRC != 0
    }

    fn uses_blowfish(&self) -> bool {
        self.options & OPT_NONE == 0 && self.blowfish.is_some()
    }

    /// Security_NextCountByte.
    pub fn next_count(&mut self) -> u8 {
        let mut b = (!self.count).wrapping_add(self.count_mul).wrapping_mul(self.count_add);
        b ^= b >> 4;
        self.count = b;
        b
    }

    fn crc(&self, data: &[u8]) -> u8 {
        match &self.crc_table {
            Some(t) => t.crc_byte(self.crc_seed, data),
            None => 0,
        }
    }

    /// Bytes still needed after the 2-byte size word of a packet.
    pub fn remaining_wire_len(&self, size_field: u16) -> usize {
        let size = (size_field & SIZE_MASK) as usize;
        if size_field & ENCRYPTED_FLAG != 0 && self.uses_blowfish() {
            align8(size + 4)
        } else {
            size + 4
        }
    }

    /// Builds the wire bytes of a packet. With `secure` false nothing is applied (messages
    /// sent before the handshake completes); with `secure` true count/CRC are applied as the
    /// role does (CSockStream::EncodeOutgoingPacket; the client's SignPacket) and the packet is
    /// encrypted when it asks for it and Blowfish is on.
    pub fn encode(&mut self, pkt: &Packet, secure: bool) -> Vec<u8> {
        let size = pkt.payload.len() as u16 & SIZE_MASK;
        let encrypt = secure && pkt.encrypted && self.uses_blowfish();
        let size_field = if encrypt { size | ENCRYPTED_FLAG } else { size };
        let mut buf = Vec::with_capacity(HEADER_SIZE + pkt.payload.len() + 8);
        buf.extend_from_slice(&size_field.to_le_bytes());
        buf.extend_from_slice(&pkt.opcode.to_le_bytes());
        buf.push(0);
        buf.push(0);
        buf.extend_from_slice(&pkt.payload);
        if secure && self.uses_count_crc() && self.role == Role::Connected {
            buf[4] = self.next_count();
            buf[5] = 0;
            buf[5] = self.crc(&buf);
        }
        if encrypt {
            let plain = buf.len() - 2;
            buf.resize(2 + align8(plain), 0);
            let bf = self.blowfish.as_ref().unwrap();
            for block in buf[2..].chunks_exact_mut(8) {
                bf.encrypt_block(GenericArray::from_mut_slice(block));
            }
        }
        buf
    }

    /// Decodes a complete packet read from the wire (size word plus `remaining_wire_len`
    /// bytes): Blowfish, then the count/CRC check of the accepted side or the zero check of the
    /// connected side (CSockStream::DecodeRecvPacket).
    pub fn decode(&mut self, wire: &[u8]) -> Result<Packet, SecurityError> {
        if wire.len() < HEADER_SIZE {
            return Err(SecurityError::BadSize);
        }
        let size_field = u16::from_le_bytes([wire[0], wire[1]]);
        let size = (size_field & SIZE_MASK) as usize;
        let encrypted = size_field & ENCRYPTED_FLAG != 0;
        let mut buf = wire.to_vec();
        if encrypted {
            if !self.uses_blowfish() {
                return Err(SecurityError::NotSupported);
            }
            let padded = align8(size + 4);
            if padded + 2 > 0x1000 || buf.len() < padded + 2 {
                return Err(SecurityError::BadSize);
            }
            let bf = self.blowfish.as_ref().unwrap();
            for block in buf[2..2 + padded].chunks_exact_mut(8) {
                bf.decrypt_block(GenericArray::from_mut_slice(block));
            }
        }
        if buf.len() < HEADER_SIZE + size {
            return Err(SecurityError::BadSize);
        }
        buf.truncate(HEADER_SIZE + size);
        if self.uses_count_crc() {
            match self.role {
                Role::Accepted => {
                    let count = buf[4];
                    if count != self.next_count() {
                        return Err(SecurityError::BadCount);
                    }
                    let crc = buf[5];
                    buf[5] = 0;
                    if crc != self.crc(&buf) {
                        return Err(SecurityError::BadCrc);
                    }
                }
                Role::Connected => {
                    if buf[4] != 0 {
                        return Err(SecurityError::BadCount);
                    }
                    if buf[5] != 0 {
                        return Err(SecurityError::BadCrc);
                    }
                }
            }
        }
        let opcode = u16::from_le_bytes([buf[2], buf[3]]);
        Ok(Packet { opcode, payload: buf[HEADER_SIZE..].to_vec(), encrypted, massive: false })
    }
}

pub fn align8(n: usize) -> usize {
    (n + 7) & !7
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A test seed table (the reflected CRC-32 table), not the vSRO one.
    pub fn test_table() -> Arc<CrcTable> {
        let mut seeds = [0u32; 256];
        for (i, s) in seeds.iter_mut().enumerate() {
            let mut c = i as u32;
            for _ in 0..8 {
                c = if c & 1 != 0 { 0xEDB8_8320 ^ (c >> 1) } else { c >> 1 };
            }
            *s = c;
        }
        seeds[0] = 0x1234_5678;
        Arc::new(CrcTable::from_seeds(&seeds))
    }

    #[test]
    fn lfsr_reference_values() {
        // Hand-computed with the C++ Security_LFSR32 loop.
        fn reference(mut v: u32) -> u32 {
            for _ in 0..32 {
                let bit = (v ^ (v >> 1) ^ (v >> 2) ^ (v >> 3) ^ (v >> 5) ^ (v >> 7)) & 1;
                v = ((v >> 1) | (v << 31)) & 0xFFFF_FFFE | bit;
            }
            v
        }
        for seed in [1u32, 0x42, 0xDEAD_BEEF, 0xFFFF_FFFF] {
            assert_eq!(lfsr32(seed), reference(seed));
        }
    }

    #[test]
    fn count_byte_formula() {
        // Security_NextCountByte: (BYTE)((BYTE)(~count + mul) * add), then b ^= b >> 4.
        let mut s = SecurityState::new(Role::Accepted);
        s.count = 0x10;
        s.count_mul = 0x33;
        s.count_add = 0x07;
        let step1 = ((!0x10u8).wrapping_add(0x33)).wrapping_mul(0x07);
        let step1 = step1 ^ (step1 >> 4);
        assert_eq!(s.next_count(), step1);
    }

    #[test]
    fn handshake_payload_layout() {
        // SendHandshakeRequest: options, [key 8], [count seed 4, crc seed 4].
        let p = HandshakeParams { options: 6, count_seed: 0x11, crc_seed: 0x22,
                                  blowfish_key: [1, 2, 3, 4, 5, 6, 7, 8] };
        let b = p.encode();
        assert_eq!(b, [6, 1, 2, 3, 4, 5, 6, 7, 8, 0x11, 0, 0, 0, 0x22, 0, 0, 0]);
        assert_eq!(HandshakeParams::decode(&b).unwrap(), p);
        let none = HandshakeParams { options: OPT_NONE, count_seed: 0, crc_seed: 0,
                                     blowfish_key: [0; 8] };
        assert_eq!(none.encode(), [1]);
    }

    #[test]
    fn blowfish_is_standard_with_little_endian_blocks() {
        // Standard test vector: key 00..00, plaintext 00..00 -> 4EF997456198DD78 (big endian
        // halves). With native DWORD halves the bytes of each half are reversed.
        let bf = BlowfishLE::new_from_slice(&[0u8; 8]).unwrap();
        let mut block = [0u8; 8];
        bf.encrypt_block(GenericArray::from_mut_slice(&mut block));
        assert_eq!(block, [0x45, 0x97, 0xF9, 0x4E, 0x78, 0xDD, 0x98, 0x61]);
    }

    #[test]
    fn client_signed_packets_pass_server_check() {
        let table = test_table();
        let params = HandshakeParams { options: OPT_BLOWFISH | OPT_COUNT_CRC, count_seed: 77,
                                       crc_seed: 12, blowfish_key: [9, 8, 7, 6, 5, 4, 3, 2] };
        let mut server = SecurityState::new(Role::Accepted);
        let mut client = SecurityState::new(Role::Connected);
        server.apply(&params, Some(table.clone()), None).unwrap();
        client.apply(&params, Some(table), None).unwrap();
        for i in 0..20u8 {
            let mut p = Packet::new(0x6003);
            p.payload = (0..i).collect();
            p.encrypted = i % 2 == 0;
            let wire = client.encode(&p, true);
            let size_field = u16::from_le_bytes([wire[0], wire[1]]);
            assert_eq!(wire.len(), 2 + server.remaining_wire_len(size_field));
            let back = server.decode(&wire).unwrap();
            assert_eq!(back.opcode, 0x6003);
            assert_eq!(back.payload, p.payload);
            // server -> client: zeros in count/crc
            let reply = server.encode(&p, true);
            if !p.encrypted {
                assert_eq!(&reply[4..6], &[0, 0][..]);
            }
            assert_eq!(client.decode(&reply).unwrap().payload, p.payload);
        }
        // A replayed packet fails the count check.
        let p = Packet::new(0x2001);
        let wire = client.encode(&p, true);
        server.decode(&wire).unwrap();
        assert!(server.decode(&wire).is_err());
    }

    #[test]
    fn none_option_leaves_packets_plain() {
        let mut s = SecurityState::new(Role::Accepted);
        s.apply(&HandshakeParams { options: OPT_NONE, count_seed: 0, crc_seed: 0,
                                   blowfish_key: [0; 8] }, None, None).unwrap();
        let mut p = Packet::new(0x2001);
        p.payload = vec![1, 2, 3];
        let wire = s.encode(&p, true);
        assert_eq!(wire, [3, 0, 0x01, 0x20, 0, 0, 1, 2, 3]);
        assert_eq!(s.decode(&wire).unwrap(), p);
    }
}
