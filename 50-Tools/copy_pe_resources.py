"""Copy the resources of a PE file into a .res file that link.exe takes as an input.

Usage: python -I 50-Tools/copy_pe_resources.py <input.exe> <output.res>

Used by "nmake launcher LAUNCHER_RES=<Silkroad.exe>": the repository keeps no launcher .rc (no
original data is stored here), so the dialogs, bitmaps, icons and string tables come from the
user's own copy of the launcher at build time. RT_MANIFEST is left out (the build embeds its own
manifest with mt.exe).
"""
import struct
import sys

RT_MANIFEST = 24


def read_pe_resources(data):
    if data[:2] != b'MZ':
        raise SystemExit('not a PE file')
    pe = struct.unpack_from('<I', data, 0x3C)[0]
    if data[pe:pe + 4] != b'PE\0\0':
        raise SystemExit('not a PE file')
    nsect, = struct.unpack_from('<H', data, pe + 6)
    optsize, = struct.unpack_from('<H', data, pe + 20)
    opt = pe + 24
    magic, = struct.unpack_from('<H', data, opt)
    dd = opt + (96 if magic == 0x10B else 112)
    rsrc_rva, rsrc_size = struct.unpack_from('<II', data, dd + 2 * 8)
    if not rsrc_rva:
        raise SystemExit('no resource directory')
    sects = []
    so = opt + optsize
    for i in range(nsect):
        vsize, va, rawsize, rawptr = struct.unpack_from('<IIII', data, so + i * 40 + 8)
        sects.append((va, max(vsize, rawsize), rawptr))

    def rva2off(rva):
        for va, size, raw in sects:
            if va <= rva < va + size:
                return rva - va + raw
        raise SystemExit('rva 0x%X outside the sections' % rva)

    base = rva2off(rsrc_rva)

    def name_of(entry_name):
        if entry_name & 0x80000000:
            o = base + (entry_name & 0x7FFFFFFF)
            n, = struct.unpack_from('<H', data, o)
            return data[o + 2:o + 2 + 2 * n].decode('utf-16-le')
        return entry_name & 0xFFFF

    def entries(off):
        _, _, _, _, nnamed, nid = struct.unpack_from('<IIHHHH', data, off)
        for i in range(nnamed + nid):
            name, target = struct.unpack_from('<II', data, off + 16 + i * 8)
            yield name_of(name), target

    out = []
    for rtype, t1 in entries(base):
        if not t1 & 0x80000000:
            continue
        for rname, t2 in entries(base + (t1 & 0x7FFFFFFF)):
            if not t2 & 0x80000000:
                continue
            for lang, t3 in entries(base + (t2 & 0x7FFFFFFF)):
                drva, dsize, cp, _ = struct.unpack_from('<IIII', data, base + t3)
                o = rva2off(drva)
                out.append((rtype, rname, lang, data[o:o + dsize]))
    return out


def id_field(v):
    if isinstance(v, int):
        return struct.pack('<HH', 0xFFFF, v)
    return v.upper().encode('utf-16-le') + b'\0\0'


def pad4(b):
    return b + b'\0' * (-len(b) % 4)


def write_res(path, resources):
    res = bytearray()
    # The empty first entry that marks a 32-bit .res file.
    res += struct.pack('<IIHHHHIHHII', 0, 32, 0xFFFF, 0, 0xFFFF, 0, 0, 0, 0, 0, 0)
    for rtype, rname, lang, blob in resources:
        hdr = pad4(id_field(rtype) + id_field(rname))
        # DataVersion, MemoryFlags (MOVEABLE | PURE | DISCARDABLE), LanguageId, Version, Characteristics
        hdr += struct.pack('<IHHII', 0, 0x1030, lang, 0, 0)
        res += struct.pack('<II', len(blob), 8 + len(hdr)) + hdr
        res += pad4(blob)
    open(path, 'wb').write(res)


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    resources = [r for r in read_pe_resources(open(sys.argv[1], 'rb').read()) if r[0] != RT_MANIFEST]
    write_res(sys.argv[2], resources)
    print('%d resources -> %s' % (len(resources), sys.argv[2]))


if __name__ == '__main__':
    main()
