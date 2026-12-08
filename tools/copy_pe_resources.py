"""Copy the resources of a PE file into a .res file that link.exe takes as an input.

Usage: python -I tools/copy_pe_resources.py [--require-dialog ID] <input.exe> <output.res>

Legacy Makefile resource extraction helper. Normal builds pass the validated .res files prepared
by Build.ps1; the repository keeps no original launcher data or .rc file.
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


def require_dialog(resources, dialog_id, path):
    if not any(rtype == 5 and rname == dialog_id for rtype, rname, _, _ in resources):
        raise SystemExit('dialog resource %d is missing from %s; provide the original executable'
                         % (dialog_id, path))


def main():
    required_dialog = None
    if len(sys.argv) == 5 and sys.argv[1] == '--require-dialog':
        try:
            required_dialog = int(sys.argv[2], 0)
        except ValueError:
            raise SystemExit('dialog ID must be an integer')
        input_path, output_path = sys.argv[3:5]
    elif len(sys.argv) == 3:
        input_path, output_path = sys.argv[1:3]
    else:
        raise SystemExit(__doc__)
    resources = [r for r in read_pe_resources(open(input_path, 'rb').read())
                 if r[0] != RT_MANIFEST]
    if required_dialog is not None:
        require_dialog(resources, required_dialog, input_path)
    write_res(output_path, resources)
    print('%d resources -> %s' % (len(resources), output_path))
    return 0


if __name__ == '__main__':
    sys.exit(main())
