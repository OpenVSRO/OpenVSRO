r"""Checks the packet types: the bytes to the client and between the servers have to stay the same.

    build.cmd WIRE_CHECK=1 servers gameserver smc_all launcher replacer gfxfilemanager client
    python -I tools\check_packets.py [--update] [build\wire\obj]

A WIRE_CHECK build leaves the symbol BSWireType<T, sizeof(T)>::Mark in an object for every type T
that the object writes into or reads from a message, a byte stream or a reference data row
(JMX_Library\BSLib\WireCheck.h). tests\expected\PacketTypes.txt lists them per object with their
sizes; it was made from a build whose types were the same as those of the 32-bit build. A DWORD
that became a DWORD_PTR is another type, a structure that got a pointer has another size, a
character array sent raw instead of as a string is the type char[N]. A pointer itself is always
refused.

Exit code 1 with a list when something differs. After a change that is meant (a new message, a new
source file) --update writes the file again; its diff shows what goes over the network now.
"""

import os
import re
import struct
import sys

# ?Mark@?$BSWireType@<type and size>@@SAXXZ (static void __cdecl)
MARK = re.compile(rb'\?Mark@\?\$BSWireType@(.+)@@SAXXZ$')
EXPECTED = os.path.join('tests', 'expected', 'PacketTypes.txt')
BIGOBJ = bytes.fromhex('c7a1bad1eebaa94baf20faf66aa4dcb8')


def symbols(data):
    """The names of the symbols of a COFF object (also a /bigobj one)."""
    if data[:4] == b'\x00\x00\xff\xff' and data[12:28] == BIGOBJ:
        table, count = struct.unpack_from('<II', data, 48)
        size = 20
    else:
        table, count = struct.unpack_from('<II', data, 8)
        size = 18
    if not table:
        return
    strings = table + count * size
    i = 0
    while i < count:
        at = table + i * size
        if data[at:at + 4] == b'\0\0\0\0':
            name = strings + struct.unpack_from('<I', data, at + 4)[0]
            yield data[name:data.index(b'\0', name)]
        i += 1 + data[at + size - 1]


def wire_types(path):
    """The decorated types (with their sizes) of an object."""
    with open(path, 'rb') as f:
        data = f.read()
    # A type local to a function carries the function's signature, which has pointers: cut it.
    # An unnamed namespace has a hash that every build makes anew.
    return {re.sub(r'\?A0x[0-9a-f]{8}', '?A',
                   re.sub(r'(@\?\w+@?\?\?.*?@@).*(?=\$0)', r'\1', m.group(1).decode('latin-1')))
            for m in map(MARK.match, symbols(data)) if m}


def objects(root):
    found = {}
    for folder, _, names in os.walk(root):
        for name in names:
            if name.lower().endswith('.obj'):
                path = os.path.join(folder, name)
                found[os.path.relpath(path, root)] = wire_types(path)
    return found


SIMPLE = {'C': 'signed char', 'D': 'char', 'E': 'BYTE', 'F': 'short', 'G': 'WORD', 'H': 'int',
          'I': 'UINT', 'J': 'long', 'K': 'DWORD', 'M': 'float', 'N': 'double',
          '_J': '__int64', '_K': 'unsigned __int64', '_N': 'bool',
          '_W': 'wchar_t'}


def number(code):
    """The decorated number at the end of a type ($0 ...)."""
    if re.match(r'^\d$', code):
        return int(code) + 1
    value = 0
    for c in code.rstrip('@'):
        value = value * 16 + ord(c) - 65
    return value


def readable(text):
    name, _, size = text.rpartition('$0')
    if name in SIMPLE:
        name = SIMPLE[name]
    elif re.match(r'^[UVT].*@@$', name):
        name = '::'.join(reversed([p for p in name[1:-2].split('@') if p]))
    elif re.match(r'^P', name):
        name = 'pointer ' + name
    return '%s, %d bytes' % (name, number(size))


def compare(expected, lines, update):
    """Compares lines with the committed file, or writes it. A line that starts without a blank
    names the block the blank ones below belong to. Returns the differences."""
    if update:
        with open(expected, 'w', encoding='ascii', newline='\n') as f:
            f.write('\n'.join(lines) + '\n')
        print('wrote', expected)
        return []

    def blocks(text):
        found, block = {}, None
        for line in text:
            if not line.startswith(' '):
                block = found.setdefault(line, [])
            else:
                block.append(line.strip())
        return found
    with open(expected, encoding='ascii') as f:
        old, new = blocks(f.read().splitlines()), blocks(lines)
    errors = ['%s: only in %s' % (n, expected) for n in sorted(set(old) - set(new))]
    errors += ['%s: not in %s' % (n, expected) for n in sorted(set(new) - set(old))]
    for name in sorted(set(old) & set(new)):
        errors += ['%s: gone: %s' % (name, t) for t in old[name] if t not in new[name]]
        errors += ['%s: new: %s' % (name, t) for t in new[name] if t not in old[name]]
    return errors


def main():
    args = sys.argv[1:]
    update = '--update' in args
    folders = [a for a in args if a != '--update'] or ['build\\wire\\obj']
    if len(folders) != 1:
        sys.exit(__doc__)
    found = {n: t for n, t in objects(folders[0]).items() if t}
    if not found:
        sys.exit('no packet types found: is %s a WIRE_CHECK=1 build?' % folders[0])
    errors = ['%s: a pointer in a packet: %s' % (name, readable(t))
              for name in sorted(found) for t in sorted(found[name]) if t.startswith('P')]
    lines = []
    for name in sorted(found):
        lines.append(name)
        lines += ['  ' + t for t in sorted(readable(t) for t in found[name])]
    errors += compare(EXPECTED, lines, update)
    for e in errors:
        print(e)
    print('%d objects, %d uses, %d types, %d differences'
          % (len(found), sum(map(len, found.values())), len(set().union(*found.values())),
             len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
