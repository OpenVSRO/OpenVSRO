//! Messages of the BSNet layer (10-Library/BSNet/Msg/Msg.h) and helpers to read and write their
//! payload the way CMsg does (little-endian values, strings as WORD length + bytes).

use std::fmt;

/// Size of the packet header: WORD size | 0x8000 encrypted, WORD opcode, BYTE count, BYTE crc.
pub const HEADER_SIZE: usize = 6;
/// CMsg buffer size (MSG_INLINE_BUF_SIZE); the header is part of it.
pub const MSG_CAPACITY: usize = 4096;
/// Largest payload of one CMsg.
pub const MAX_PAYLOAD: usize = MSG_CAPACITY - HEADER_SIZE;
pub const SIZE_MASK: u16 = 0x7FFF;
pub const ENCRYPTED_FLAG: u16 = 0x8000;

pub mod opcode {
    pub const HANDSHAKE: u16 = 0x5000;
    pub const HANDSHAKE_ACCEPT: u16 = 0x9000;
    pub const MODULE_IDENTIFICATION: u16 = 0x2001;
    pub const KEEP_ALIVE: u16 = 0x2002;
    pub const SERVER_STATUS: u16 = 0x2005;
    pub const CERTIFICATION_REQ: u16 = 0x6003;
    pub const CERTIFICATION_ACK: u16 = 0xA003;
    pub const SERVER_STATUS_REQ: u16 = 0x6005;
    pub const RELAY_REQ: u16 = 0x6008;
    pub const RELAY_ACK: u16 = 0xA008;
    pub const MASSIVE: u16 = 0x600D;
    pub const SHARD_UPDATE_REQ: u16 = 0x6310;
    pub const SHARD_UPDATE_ACK: u16 = 0xA310;
    pub const RELAY_NO_REPLY: u16 = 0x631C;
}

#[derive(Clone, PartialEq, Eq)]
pub struct Packet {
    pub opcode: u16,
    pub payload: Vec<u8>,
    /// Size field had 0x8000 (Blowfish) on the wire, or should have when sent.
    pub encrypted: bool,
    /// Reassembled from 0x600D parts (receive side) / to be sent as a massive message.
    pub massive: bool,
}

impl Packet {
    pub fn new(opcode: u16) -> Self {
        Packet { opcode, payload: Vec::new(), encrypted: false, massive: false }
    }

    pub fn massive(opcode: u16) -> Self {
        Packet { opcode, payload: Vec::new(), encrypted: false, massive: true }
    }

    pub fn writer(&mut self) -> PacketWriter<'_> {
        PacketWriter { buf: &mut self.payload }
    }

    pub fn reader(&self) -> PacketReader<'_> {
        PacketReader { data: &self.payload, pos: 0 }
    }
}

impl fmt::Debug for Packet {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "Packet[0x{:04X}, {} bytes{}{}]", self.opcode, self.payload.len(),
               if self.encrypted { ", encrypted" } else { "" },
               if self.massive { ", massive" } else { "" })
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ReadError {
    pub wanted: usize,
    pub pos: usize,
    pub len: usize,
}

impl fmt::Display for ReadError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "short read: {} bytes at {} of {}", self.wanted, self.pos, self.len)
    }
}

impl std::error::Error for ReadError {}

pub struct PacketReader<'a> {
    data: &'a [u8],
    pos: usize,
}

impl<'a> PacketReader<'a> {
    pub fn new(data: &'a [u8]) -> Self {
        PacketReader { data, pos: 0 }
    }

    pub fn remaining(&self) -> usize {
        self.data.len() - self.pos
    }

    pub fn bytes(&mut self, n: usize) -> Result<&'a [u8], ReadError> {
        if self.remaining() < n {
            return Err(ReadError { wanted: n, pos: self.pos, len: self.data.len() });
        }
        let s = &self.data[self.pos..self.pos + n];
        self.pos += n;
        Ok(s)
    }

    pub fn u8(&mut self) -> Result<u8, ReadError> {
        Ok(self.bytes(1)?[0])
    }

    pub fn u16(&mut self) -> Result<u16, ReadError> {
        let b = self.bytes(2)?;
        Ok(u16::from_le_bytes([b[0], b[1]]))
    }

    pub fn u32(&mut self) -> Result<u32, ReadError> {
        let b = self.bytes(4)?;
        Ok(u32::from_le_bytes([b[0], b[1], b[2], b[3]]))
    }

    pub fn u64(&mut self) -> Result<u64, ReadError> {
        let b = self.bytes(8)?;
        let mut a = [0u8; 8];
        a.copy_from_slice(b);
        Ok(u64::from_le_bytes(a))
    }

    /// CMsg::operator>>(std::string&): WORD length, then the characters (no terminator).
    pub fn string(&mut self) -> Result<String, ReadError> {
        let n = self.u16()? as usize;
        let b = self.bytes(n)?;
        Ok(b.iter().map(|&c| c as char).collect())
    }

    pub fn rest(&mut self) -> &'a [u8] {
        let s = &self.data[self.pos..];
        self.pos = self.data.len();
        s
    }
}

pub struct PacketWriter<'a> {
    buf: &'a mut Vec<u8>,
}

impl<'a> PacketWriter<'a> {
    pub fn u8(&mut self, v: u8) -> &mut Self {
        self.buf.push(v);
        self
    }

    pub fn u16(&mut self, v: u16) -> &mut Self {
        self.buf.extend_from_slice(&v.to_le_bytes());
        self
    }

    pub fn u32(&mut self, v: u32) -> &mut Self {
        self.buf.extend_from_slice(&v.to_le_bytes());
        self
    }

    pub fn u64(&mut self, v: u64) -> &mut Self {
        self.buf.extend_from_slice(&v.to_le_bytes());
        self
    }

    pub fn bytes(&mut self, b: &[u8]) -> &mut Self {
        self.buf.extend_from_slice(b);
        self
    }

    /// CMsg::operator<<(const std::string&): WORD length, then the characters. Characters
    /// outside Latin-1 become '?'.
    pub fn string(&mut self, s: &str) -> &mut Self {
        let bytes = ansi_bytes(s);
        self.u16(bytes.len() as u16);
        self.buf.extend_from_slice(&bytes);
        self
    }
}

/// The single-byte form of a string as the original modules use it (ANSI). Characters above
/// U+00FF become '?'.
pub fn ansi_bytes(s: &str) -> Vec<u8> {
    s.chars().map(|c| if (c as u32) < 0x100 { c as u32 as u8 } else { b'?' }).collect()
}

/// Hex dump in 16-byte rows (offset, hex, ASCII), used for unknown packets like the
/// original's HexDump.
pub fn hex_dump(data: &[u8]) -> String {
    let mut out = String::new();
    for (row, chunk) in data.chunks(16).enumerate() {
        if row > 0 {
            out.push('\n');
        }
        out.push_str(&format!("{:08X}  ", row * 16));
        for i in 0..16 {
            if i < chunk.len() {
                out.push_str(&format!("{:02X} ", chunk[i]));
            } else {
                out.push_str("   ");
            }
        }
        out.push(' ');
        for &b in chunk {
            out.push(if (0x20..0x7F).contains(&b) { b as char } else { '.' });
        }
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn string_layout_is_word_length_then_bytes() {
        // CMsg << std::string("GlobalManager") (Msg.cpp): WORD 13, 13 bytes.
        let mut p = Packet::new(opcode::MODULE_IDENTIFICATION);
        p.writer().string("GlobalManager").u8(1);
        let mut expected = vec![13u8, 0];
        expected.extend_from_slice(b"GlobalManager");
        expected.push(1);
        assert_eq!(p.payload, expected);
        let mut r = p.reader();
        assert_eq!(r.string().unwrap(), "GlobalManager");
        assert_eq!(r.u8().unwrap(), 1);
        assert!(r.u8().is_err());
    }

    #[test]
    fn little_endian_values() {
        let mut p = Packet::new(0);
        p.writer().u16(0x1234).u32(0xA1B2C3D4);
        assert_eq!(p.payload, [0x34, 0x12, 0xD4, 0xC3, 0xB2, 0xA1]);
    }

    #[test]
    fn hex_dump_rows() {
        let d = hex_dump(b"ABC");
        assert!(d.starts_with("00000000  41 42 43"));
        assert!(d.ends_with("ABC"));
    }
}
