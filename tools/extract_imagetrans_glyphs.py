r"""Writes JMX_CommonServers\ImageTrans\ImageTransGlyphs.bin from the original
ImageTrans.dll (the Gateway captcha image library, 32-bit, VC++ 2005).

The DLL draws the captcha text with a bitmap font of its own: one 184-byte glyph for every UTF-16
code unit 0..0xFFFF, a 12 MB table in its .data at 0x10034000 (sub_10003A90 / sub_10003AF0):

    +0   int   code        the glyph's own code unit
    +4   int   width       pixels drawn per row
    +8   int   advance     pen advance
    +12  int   height      rows drawn
    +16  BYTE  bits[168]   33 rows of 5 bytes, bit x % 8 of byte x / 8 (LSB first)

The output is that table compressed with zlib (level 9); ImageTrans.rc puts it into the rebuilt
DLL as RCDATA, and DllMain uncompresses it.

    python -I tools\extract_imagetrans_glyphs.py <ImageTrans.dll> [out.bin]
"""
import hashlib
import struct
import sys
import zlib

# The DLL the table was taken from (IDA database ImageTrans.dll, 32-bit, PDB
# d:\vss-2005\SilkroadOnline\Client\Image\ImageTrans\ImageTrans\Release\ImageTrans.pdb).
KNOWN_SHA256 = '8d723726f69bab09435fd61abc49663466afd25536c9571adc7e0b974c81611e'
TABLE_VA, GLYPH_SIZE, GLYPHS = 0x10034000, 184, 0x10000
TABLE_SHA1 = '0a7567343f982076eb6ff83dcdbc4b4f90799bd7'   # the 12058624 table bytes
DEFAULT_OUT = r'JMX_CommonServers\ImageTrans\ImageTransGlyphs.bin'


def table_from_pe(data):
    if data[:2] != b'MZ':
        raise SystemExit('not a PE file')
    pe = struct.unpack_from('<I', data, 0x3C)[0]
    if data[pe:pe + 4] != b'PE\0\0' or struct.unpack_from('<H', data, pe + 4)[0] != 0x14C:
        raise SystemExit('not a 32-bit (i386) PE file')
    nsect = struct.unpack_from('<H', data, pe + 6)[0]
    optsize = struct.unpack_from('<H', data, pe + 20)[0]
    opt = pe + 24
    image_base = struct.unpack_from('<I', data, opt + 28)[0]
    rva, size = TABLE_VA - image_base, GLYPH_SIZE * GLYPHS
    for i in range(nsect):
        s = opt + optsize + 40 * i
        vsize, va, rawsize, rawptr = struct.unpack_from('<4I', data, s + 8)
        if va <= rva and rva + size <= va + max(vsize, rawsize):
            if rva + size > va + rawsize:
                raise SystemExit('the glyph table is not in the file (section %s)'
                                 % data[s:s + 8].rstrip(b'\0').decode())
            off = rawptr + rva - va
            return data[off:off + size]
    raise SystemExit('no section holds 0x%08X..+0x%X' % (TABLE_VA, size))


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    data = open(sys.argv[1], 'rb').read()
    digest = hashlib.sha256(data).hexdigest()
    if digest != KNOWN_SHA256:
        print('note: %s is not the known ImageTrans.dll (sha256 %s)' % (sys.argv[1], digest))
    table = table_from_pe(data)
    for code in range(GLYPHS):
        if struct.unpack_from('<i', table, code * GLYPH_SIZE)[0] != code:
            raise SystemExit('glyph 0x%04X: field 0 is not its code; not the glyph table' % code)
    sha1 = hashlib.sha1(table).hexdigest()
    if sha1 != TABLE_SHA1:
        print('note: the table differs from the known one (sha1 %s)' % sha1)
    packed = zlib.compress(table, 9)
    out = sys.argv[2] if len(sys.argv) == 3 else DEFAULT_OUT
    open(out, 'wb').write(packed)
    print('%s: %d glyphs, %d bytes -> %d bytes (table sha1 %s)'
          % (out, GLYPHS, len(table), len(packed), sha1))


if __name__ == '__main__':
    main()
