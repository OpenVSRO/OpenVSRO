"""Read-only helpers of the gen_*_constants.py scripts: a PE32 image and byte pattern search.

The generators locate their values by structure (a string, the instruction that pushes it, a
code signature) instead of a fixed address, so they work on any build of the original
executable whose code has the same shape, and refuse with a clear message when it does not.
"""
import re
import struct


class PeImage(object):
    """A PE32 file read into memory, with virtual address <-> file offset mapping."""

    def __init__(self, path):
        self.data = open(path, 'rb').read()
        d = self.data
        if d[:2] != b'MZ':
            raise ValueError('%s is not a PE file' % path)
        pe = struct.unpack_from('<I', d, 0x3C)[0]
        if d[pe:pe + 4] != b'PE\0\0':
            raise ValueError('%s is not a PE file' % path)
        nsec = struct.unpack_from('<H', d, pe + 6)[0]
        opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 52)[0]
        self.sections = []
        for i in range(nsec):
            sec = pe + 24 + opt + 40 * i
            name = d[sec:sec + 8].rstrip(b'\0').decode('ascii', 'replace')
            vsize, vaddr, rsize, raddr = struct.unpack_from('<IIII', d, sec + 8)
            self.sections.append((name, self.base + vaddr, vsize, raddr, rsize))

    def section(self, name):
        for sec in self.sections:
            if sec[0] == name:
                return sec
        raise ValueError('no %s section' % name)

    def offset(self, va):
        """File offset of a virtual address, or None outside the file-backed sections."""
        for name, sva, vsize, raddr, rsize in self.sections:
            if sva <= va < sva + min(max(vsize, rsize), rsize):
                return raddr + va - sva
        return None

    def va(self, offset):
        for name, sva, vsize, raddr, rsize in self.sections:
            if raddr <= offset < raddr + rsize:
                return sva + offset - raddr
        return None

    def in_section(self, va, name):
        sname, sva, vsize, raddr, rsize = self.section(name)
        return sva <= va < sva + max(vsize, rsize)

    def dword(self, va):
        return struct.unpack_from('<I', self.data, self.offset(va))[0]

    def c_string(self, va, limit=512):
        """The zero-terminated byte string at va, or None."""
        off = self.offset(va)
        if off is None:
            return None
        end = self.data.find(b'\0', off, off + limit)
        if end < 0:
            return None
        return self.data[off:end]

    def find_strings(self, text, section='.rdata'):
        """Virtual addresses of every zero-terminated occurrence of text in a section."""
        name, sva, vsize, raddr, rsize = self.section(section)
        found = []
        pos = self.data.find(text + b'\0', raddr, raddr + rsize)
        while pos >= 0:
            if pos == raddr or self.data[pos - 1] == 0:
                found.append(self.va(pos))
            pos = self.data.find(text + b'\0', pos + 1, raddr + rsize)
        return found

    def find_code(self, pattern, section='.text'):
        """Virtual addresses of every match of a hex byte pattern ('8B 45 04 ?? ...') in a
        section."""
        regex = b''.join(b'.' if tok == '??' else re.escape(bytes([int(tok, 16)]))
                         for tok in pattern.split())
        name, sva, vsize, raddr, rsize = self.section(section)
        return [sva + m.start() for m in
                re.finditer(regex, self.data[raddr:raddr + rsize], re.DOTALL)]

    def pushes_of(self, va, section='.text'):
        """Virtual addresses of every 'push imm32' (68 xx xx xx xx) of va."""
        return self.find_code('68 ' + ' '.join('%02X' % b for b in struct.pack('<I', va)),
                              section)


def is_key_text(text):
    """A key fit for a C string literal: printable ASCII without quote and backslash."""
    return bool(text) and all(0x21 <= c < 0x7F and c not in b'"\\' for c in text)


def one_value(values, what):
    """The single distinct value of a search; exits with a message on none or several."""
    distinct = sorted(set(values))
    if not distinct:
        raise SystemExit('%s was not found: the executable does not have the expected code'
                         % what)
    if len(distinct) > 1:
        raise SystemExit('%s is ambiguous: %d different candidates' % (what, len(distinct)))
    return distinct[0]
