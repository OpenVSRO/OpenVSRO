//! Massive messages (20-Framework/ClientNet/MassiveMsg.cpp): a payload larger than one CMsg is sent
//! as a 0x600D header packet {BYTE 1, WORD part count, WORD inner opcode} followed by the parts
//! {BYTE 0, data}. CMassiveMsg::Write fills each CMsg to its capacity, so the data is a byte
//! stream cut into pieces of at most 4089 bytes (4090 payload bytes minus the part byte).

use crate::packet::{opcode, Packet, MAX_PAYLOAD};

pub const PART_DATA: usize = MAX_PAYLOAD - 1;

/// Splits a massive packet into the 0x600D packets to send.
pub fn split(pkt: &Packet) -> Vec<Packet> {
    let chunks: Vec<&[u8]> = if pkt.payload.is_empty() {
        Vec::new()
    } else {
        pkt.payload.chunks(PART_DATA).collect()
    };
    let mut out = Vec::with_capacity(chunks.len() + 1);
    if chunks.is_empty() {
        // CMassiveMsg::SendTo sends nothing for an empty message.
        return out;
    }
    let mut header = Packet::new(opcode::MASSIVE);
    header.encrypted = pkt.encrypted;
    header.writer().u8(1).u16(chunks.len() as u16).u16(pkt.opcode);
    out.push(header);
    for c in chunks {
        let mut part = Packet::new(opcode::MASSIVE);
        part.encrypted = pkt.encrypted;
        part.writer().u8(0).bytes(c);
        out.push(part);
    }
    out
}

/// Receive side of one session (CServerProcessMain::OnMsg_600D).
#[derive(Default)]
pub struct Assembler {
    current: Option<(u16, u16, Vec<u8>, bool)>, // inner opcode, parts left, data, encrypted
}

impl Assembler {
    /// Feeds one 0x600D packet; returns the complete inner message after its last part.
    pub fn push(&mut self, pkt: &Packet) -> Result<Option<Packet>, String> {
        let mut r = pkt.reader();
        let kind = r.u8().map_err(|e| e.to_string())?;
        if kind != 0 {
            let count = r.u16().map_err(|e| e.to_string())?;
            let inner = r.u16().map_err(|e| e.to_string())?;
            if count == 0 {
                self.current = None;
                return Ok(Some(Packet { opcode: inner, payload: Vec::new(),
                                        encrypted: pkt.encrypted, massive: true }));
            }
            self.current = Some((inner, count, Vec::new(), pkt.encrypted));
            return Ok(None);
        }
        let Some((inner, left, data, enc)) = self.current.as_mut() else {
            // A part without header is dropped like the original does.
            return Ok(None);
        };
        data.extend_from_slice(r.rest());
        *left -= 1;
        if *left == 0 {
            let (inner, enc) = (*inner, *enc);
            let (_, _, data, _) = self.current.take().unwrap();
            return Ok(Some(Packet { opcode: inner, payload: data, encrypted: enc, massive: true }));
        }
        Ok(None)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn header_and_parts_layout() {
        let mut p = Packet::massive(0xA003);
        p.payload = (0..10000u32).map(|i| i as u8).collect();
        let parts = split(&p);
        assert_eq!(parts.len(), 4);
        // header: BYTE 1, WORD 3 parts, WORD 0xA003
        assert_eq!(parts[0].opcode, 0x600D);
        assert_eq!(parts[0].payload, [1, 3, 0, 0x03, 0xA0]);
        assert_eq!(parts[1].payload.len(), 4090);
        assert_eq!(parts[1].payload[0], 0);
        assert_eq!(parts[3].payload.len(), 1 + 10000 - 2 * 4089);
        let mut a = Assembler::default();
        let mut done = None;
        for part in &parts {
            if let Some(m) = a.push(part).unwrap() {
                done = Some(m);
            }
        }
        let m = done.unwrap();
        assert_eq!(m.opcode, 0xA003);
        assert_eq!(m.payload, p.payload);
    }

    #[test]
    fn part_without_header_is_ignored() {
        let mut a = Assembler::default();
        let mut part = Packet::new(0x600D);
        part.payload = vec![0, 1, 2];
        assert!(a.push(&part).unwrap().is_none());
    }
}
