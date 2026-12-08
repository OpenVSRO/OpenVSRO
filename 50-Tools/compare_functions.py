"""Compare the ported functions of a rebuilt module with the original exe and list suspects.

    py 50-Tools\\compare_functions.py <original exe> <rebuilt exe> [module] [report.md]

The module is the first column of docs/address-map.tsv (default: the rebuilt exe's file name
without .exe). The PDB is taken from the rebuilt exe's folder. Needs capstone (pip install
capstone) and Windows (dbghelp.dll reads the PDB).

SOURCE_ROOT=<folder> takes the sources from another checkout (default: this repository).

Three checks, each a list of leads to verify against the disassembly, not of confirmed bugs.

Source check. For every mapped function, each mapped function that the original calls directly
must be named in the ported body, or in a helper that body calls (two levels; .cpp and .h
bodies, macros expanded, qualified calls followed). The callee counts as named under its
address-map name or under the name the port declares next to its address ("Name(...);
// 0x5107C0", or "// sub_5107C0" above a definition). Constructors, destructors, structure copies
and accessors of 16 bytes or less are not required (the compiler calls them implicitly, or the
port reads the field). Inlining plays no part. Checked on the master of 2026-11-29: it lists the
left-out AddPetData call of CGItemCOSSummoner::RefreshEngagedCOS, the party member count of
CGObjNPC::GiveExpToPC and the teleport point (GetReturnPointA) of GamePoint_GetTarget; all
three go away with the fixes. 47 leads remain for SR_GameServer, reviewed: calls through
function pointer tables (guild and siege NPC requests), functors (skill areas), inlined
accessors, misnamed map entries.

Container check. A VS2005 std::map / std::set node is _Left, _Parent, _Right, the value, _Color,
_Isnil, and every tree loop tests _Isnil: its offset, 0xC + sizeof(value) + 1, gives the element
size. The offsets the original function and its small callees test (two levels) must still be
tested by the rebuilt function (three levels, larger callees, for what LTCG inlined or ICF
merged); one that is gone while another appears means a container of another element type.
Checked with the old Map20_HasLowerBound: it lists it and FindInteractionNPC (original +0x11, the
set of pointers; rebuilt +0x15, a map DWORD -> pointer), and nothing of that kind with the fix.
A flag byte tested twice gives the odd false lead (SkillEngage_ApplyCharParams +0x65).

Binary check. Each address-map entry is paired with the PDB function of the same name (also
CFoo::Bar for a map name Foo_Bar). The original function is decoded by following its branches up to
the next mapped function; the rebuilt one over its PDB size. Per pair: direct calls of the original
with no trace in the rebuild (neither the call nor the callee's own calls), a clearly smaller stack
frame, virtual slot offsets, Windows API calls and immediate constants of the original that the
rebuild lacks. LTCG inlining makes this noisy; it ranked the AddPetData bug 189th (by its stack
frame).

None of them sees a buffer too small behind an untyped pointer (the WORD[4] that GetPosInfo, then
taking a void*, overran in OnTeleportRequest: the frame size did not change); typed signatures
catch those at compile time. An inverted condition or a wrong field of the right size needs review.
"""
import bisect
import collections
import ctypes
import ctypes.wintypes as W
import os
import re
import struct
import sys

import capstone
from capstone import x86

IMAGE_LIMIT = 0x1000000


# ---------------------------------------------------------------------------------------------
# PE images

class Image:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        d = self.data
        pe = struct.unpack_from('<I', d, 0x3C)[0]
        nsec = struct.unpack_from('<H', d, pe + 6)[0]
        opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 52)[0]
        self.sections = []
        for i in range(nsec):
            s = pe + 24 + opt + 40 * i
            name = d[s:s + 8].rstrip(b'\0').decode('latin1')
            vsize, va, rsize, raw = struct.unpack_from('<IIII', d, s + 8)
            flags = struct.unpack_from('<I', d, s + 36)[0]
            self.sections.append((name, va, max(vsize, rsize), raw, rsize, flags))
        text = [s for s in self.sections if s[5] & 0x20000000]
        self.text_lo = self.base + min(s[1] for s in text)
        self.text_hi = self.base + max(s[1] + s[2] for s in text)
        imp_rva = struct.unpack_from('<I', d, pe + 24 + 104)[0]
        self.imports = self._imports(imp_rva)

    def offset(self, va):
        rva = va - self.base
        for _, sva, size, raw, rsize, _ in self.sections:
            if sva <= rva < sva + size and rva - sva < rsize:
                return raw + rva - sva
        return None

    def read(self, va, n):
        o = self.offset(va)
        return self.data[o:o + n] if o is not None else b''

    def u32(self, va):
        b = self.read(va, 4)
        return struct.unpack('<I', b)[0] if len(b) == 4 else None

    def cstr(self, va):
        b = self.read(va, 256)
        return b.split(b'\0')[0].decode('latin1')

    def _imports(self, rva):
        names = {}
        if not rva:
            return names
        va = self.base + rva
        while True:
            desc = self.read(va, 20)
            if len(desc) < 20:
                break
            oft, _, _, name_rva, ft = struct.unpack('<IIIII', desc)
            if not name_rva:
                break
            dll = self.cstr(self.base + name_rva).lower()
            thunk = oft or ft
            i = 0
            while True:
                entry = self.u32(self.base + thunk + 4 * i)
                if not entry:
                    break
                if entry & 0x80000000:
                    fn = '#%d' % (entry & 0xFFFF)
                else:
                    fn = self.cstr(self.base + entry + 2)
                names[self.base + ft + 4 * i] = dll + '!' + fn
                i += 1
            va += 20
        return names


# ---------------------------------------------------------------------------------------------
# PDB functions (dbghelp)

class SYMBOL_INFO(ctypes.Structure):
    _fields_ = [('SizeOfStruct', W.ULONG), ('TypeIndex', W.ULONG),
                ('Reserved', ctypes.c_ulonglong * 2), ('Index', W.ULONG), ('Size', W.ULONG),
                ('ModBase', ctypes.c_ulonglong), ('Flags', W.ULONG), ('Value', ctypes.c_ulonglong),
                ('Address', ctypes.c_ulonglong), ('Register', W.ULONG), ('Scope', W.ULONG),
                ('Tag', W.ULONG), ('NameLen', W.ULONG), ('MaxNameLen', W.ULONG),
                ('Name', ctypes.c_char * 1)]


def pdb_functions(exe):
    dbg = ctypes.WinDLL('dbghelp.dll')
    hp = W.HANDLE(0x5F0)
    dbg.SymSetOptions(0x2 | 0x10)  # SYMOPT_UNDNAME | SYMOPT_LOAD_LINES
    if not dbg.SymInitialize(hp, ctypes.c_char_p(os.path.dirname(os.path.abspath(exe)).encode()),
                             False):
        raise SystemExit('SymInitialize failed')
    dbg.SymLoadModuleEx.restype = ctypes.c_ulonglong
    base = dbg.SymLoadModuleEx(hp, None, ctypes.c_char_p(os.path.abspath(exe).encode()), None,
                               ctypes.c_ulonglong(0x400000), IMAGE_LIMIT, None, 0)
    if not base:
        raise SystemExit('the PDB of %s could not be loaded' % exe)
    out = []
    callback_type = ctypes.WINFUNCTYPE(W.BOOL, ctypes.POINTER(SYMBOL_INFO), W.ULONG, ctypes.c_void_p)

    def callback(p, size, ctx):
        s = p.contents
        if s.Tag == 5:  # SymTagFunction
            name = ctypes.string_at(ctypes.addressof(s) + SYMBOL_INFO.Name.offset,
                                    s.NameLen).decode('latin1')
            out.append((int(s.Address), int(s.Size), name))
        return True

    dbg.SymEnumSymbols(hp, ctypes.c_ulonglong(base), b'*', callback_type(callback), None)
    dbg.SymCleanup(hp)
    return out


# ---------------------------------------------------------------------------------------------
# Function features

class Features:
    __slots__ = ('calls', 'vslots', 'imports', 'consts', 'frame', 'size', 'nil_hits')

    def __init__(self):
        self.calls = set()
        self.vslots = set()
        self.imports = set()
        self.consts = set()
        self.frame = 0
        self.size = 0
        self.nil_hits = collections.Counter()

    @property
    def nil(self):
        """The _Isnil offsets of the std::map / std::set nodes this function walks: a byte
        compared with 0 at [reg + d] at least twice (the tree loops test it on each node).
        VS2005 nodes are _Left, _Parent, _Right, the value, _Color, _Isnil, so d is
        0xC + sizeof(value) + 1: 0x11 for a set of pointers, 0x15 for a map DWORD -> pointer."""
        hits = set(d for d, n in self.nil_hits.items() if n >= 2)
        # the insert / erase rebalancing also tests _Color, the byte before _Isnil
        return set(d for d in hits if d + 1 not in hits)


class Decoder:
    def __init__(self, image):
        self.image = image
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.thunk_cache = {}

    def insns(self, va, n):
        return self.md.disasm(self.image.read(va, n), va)

    def resolve_thunk(self, va):
        """Follows jmp rel32 thunks (incremental-link style and j_ functions)."""
        seen = 0
        while seen < 4:
            if va in self.thunk_cache:
                return self.thunk_cache[va]
            first = next(self.insns(va, 8), None)
            if first is None or first.id != x86.X86_INS_JMP or first.operands[0].type != x86.X86_OP_IMM:
                break
            va = first.operands[0].imm
            seen += 1
        return va

    def features(self, start, end, bounded):
        """bounded: decode [start, end) linearly (the PDB size of a rebuilt function);
        otherwise follow branches from start, staying below end (an original function)."""
        f = Features()
        img = self.image
        visited = set()
        todo = [start]
        prologue_left = 16
        while todo:
            va = todo.pop()
            if va in visited or not (start <= va < end):
                continue
            for ins in self.insns(va, end - va):
                if ins.address in visited:
                    break
                visited.add(ins.address)
                f.size = max(f.size, ins.address + ins.size - start)
                iid = ins.id
                ops = ins.operands
                if prologue_left > 0:
                    prologue_left -= 1
                    if iid == x86.X86_INS_SUB and len(ops) == 2 and ops[0].type == x86.X86_OP_REG \
                            and ops[0].reg == x86.X86_REG_ESP and ops[1].type == x86.X86_OP_IMM:
                        f.frame = max(f.frame, ops[1].imm)
                if iid == x86.X86_INS_CALL or iid == x86.X86_INS_JMP:
                    op = ops[0]
                    if op.type == x86.X86_OP_IMM:
                        target = op.imm
                        if iid == x86.X86_INS_CALL or not (start <= target < end):
                            f.calls.add(self.resolve_thunk(target))
                        else:
                            todo.append(target)
                    elif op.type == x86.X86_OP_MEM:
                        m = op.mem
                        if m.base == 0 and m.index == 0 and m.disp in img.imports:
                            f.imports.add(img.imports[m.disp])
                        elif iid == x86.X86_INS_JMP and m.index != 0 and m.scale == 4 \
                                and img.base <= (m.disp & 0xFFFFFFFF) < img.base + IMAGE_LIMIT:
                            # switch: jmp [reg*4 + table]; the cases are the entries that point
                            # into this function
                            table = m.disp & 0xFFFFFFFF
                            for k in range(512):
                                case = img.u32(table + 4 * k)
                                if case is None or not (start <= case < end):
                                    break
                                todo.append(case)
                        elif iid == x86.X86_INS_CALL and m.base not in (0, x86.X86_REG_ESP,
                                                                        x86.X86_REG_EBP) \
                                and m.index == 0:
                            f.vslots.add(m.disp)
                    if iid == x86.X86_INS_JMP and not bounded:
                        break
                    continue
                if capstone.CS_GRP_JUMP in ins.groups:
                    if ops and ops[0].type == x86.X86_OP_IMM:
                        todo.append(ops[0].imm)
                    continue
                if iid in (x86.X86_INS_RET, x86.X86_INS_RETF, x86.X86_INS_INT3, x86.X86_INS_HLT) \
                        and not bounded:
                    break
                if iid == x86.X86_INS_CMP and len(ops) == 2 and ops[0].type == x86.X86_OP_MEM                         and ops[0].size == 1 and ops[0].mem.index == 0                         and ops[0].mem.base not in (0, x86.X86_REG_ESP, x86.X86_REG_EBP)                         and 0x0E <= ops[0].mem.disp <= 0x80                         and (ops[1].type == x86.X86_OP_REG or
                             (ops[1].type == x86.X86_OP_IMM and ops[1].imm == 0)):
                    f.nil_hits[ops[0].mem.disp] += 1
                if iid in (x86.X86_INS_CMP, x86.X86_INS_MOV, x86.X86_INS_PUSH, x86.X86_INS_TEST,
                           x86.X86_INS_AND, x86.X86_INS_OR, x86.X86_INS_XOR, x86.X86_INS_ADD,
                           x86.X86_INS_SUB, x86.X86_INS_IMUL):
                    if ops and ops[0].type == x86.X86_OP_REG and ops[0].reg in (x86.X86_REG_ESP,
                                                                               x86.X86_REG_EBP):
                        continue  # stack adjustments: the frame layout, not a constant
                    for op in ops:
                        if op.type == x86.X86_OP_IMM:
                            v = op.imm & 0xFFFFFFFF
                            if 0x10 < v < 0xFFFFFF00 and not (img.base <= v < img.base + IMAGE_LIMIT):
                                f.consts.add(v)
            # a decoded block ends here; the next branch target is taken from todo
        return f


# ---------------------------------------------------------------------------------------------
# Pairing

def name_candidates(name):
    yield name
    if '::' not in name and '_' in name:
        prefix, rest = name.split('_', 1)
        yield 'C%s::%s' % (prefix, rest)
        yield '%s::%s' % (prefix, rest)


# The folders with the port's own sources (10-Library also holds ThirdParty, which is skipped).
SOURCE_TOPS = ('10-Library', '20-Framework', '30-CommonServers', '40-ContentsServers', '60-Client')


def walk_sources(root):
    for top in SOURCE_TOPS:
        for dirpath, dirs, files in os.walk(os.path.join(root, top)):
            dirs[:] = [d for d in dirs if d != 'ThirdParty']
            yield dirpath, files


_COMMENT_OR_STRING = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'',
                                re.S)
_DEFINITION = re.compile(r'^[\w:<>*&~, \t]*?\b((?:[A-Za-z_~]\w*::)*[A-Za-z_~]\w*)\s*\(([^;{}]*)\)'
                         r'\s*(?:const\s*)?(?::[^;{]*)?\{', re.M)
_IDENT = re.compile(r'[A-Za-z_~]\w*')
# a qualified call (CGObjCOS::Initialize(...)) also names the helper whose body to follow
_QUALIFIED = re.compile(r'\b(?:[A-Za-z_]\w*::)+[A-Za-z_~]\w*(?=\s*\()')


_MACRO = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)((?:[^\n]*\\\r?\n)*[^\n]*)', re.M)


def source_bodies(root):
    """{function name: set of identifiers in its body(ies)} for every .cpp and .h (inline and
    template helpers) under the source folders. Comments and string literals are removed first;
    braces are matched naively. A macro used in a body adds the identifiers of its definition
    (GSTORAGE_DISPATCH makes the CGStorageOP::GetByType call), two levels deep."""
    bodies = collections.defaultdict(set)
    macros = collections.defaultdict(set)
    texts = []
    for dirpath, files in walk_sources(root):
        for fn in files:
            if not fn.endswith(('.cpp', '.h', '.inl')):
                continue
            with open(os.path.join(dirpath, fn), encoding='latin1') as fh:
                text = _COMMENT_OR_STRING.sub(
                    lambda m: '""' if m.group(0).startswith('"') else ' ', fh.read())
            for m in _MACRO.finditer(text):
                macros[m.group(1)] |= set(_IDENT.findall(m.group(2)))
            texts.append(text)
    for name in list(macros):
        for _ in range(2):
            for inner in list(macros[name]):
                if inner in macros and inner != name:
                    macros[name] |= macros[inner]
    for text in texts:
        for m in _DEFINITION.finditer(text):
            name = m.group(1)
            if name in ('if', 'while', 'for', 'switch', 'return', 'catch', 'sizeof'):
                continue
            i = m.end()
            depth = 1
            while i < len(text) and depth:
                c = text[i]
                if c == '{':
                    depth += 1
                elif c == '}':
                    depth -= 1
                i += 1
            idents = set(_IDENT.findall(text[m.end():i]))
            idents |= set(_QUALIFIED.findall(text[m.end():i]))
            for ident in list(idents):
                if ident in macros:
                    idents |= macros[ident]
            bodies[name] |= idents
    return bodies


# the original address the port writes next to a declaration ("Name(...);  // 0x5107C0") or as
# the first word of the comment line right above a definition ("// sub_5107C0 ...")
_DECL_ADDR = re.compile(r'\b([A-Za-z_]\w*)\s*\([^;{}]*\)[^;{}\n]*;[ \t]*//[ \t]*(?:sub_|0x)'
                        r'([0-9A-Fa-f]{6,8})\b')
_ABOVE_ADDR = re.compile(r'^[ \t]*//[ \t]*(?:sub_|0x)([0-9A-Fa-f]{6,8})\b[^\n]*\n'
                         r'(?:[ \t]*//[^\n]*\n)*'
                         r'[\w:<>*&~, \t]*?\b(?:[A-Za-z_~]\w*::)*([A-Za-z_~]\w*)\s*\(', re.M)


def address_aliases(root):
    """{original address: names the port gives that function}. The address map keeps the
    names of the IDA database; the port often renamed (TerminateMenu -> TerminateMenuReq)."""
    aliases = collections.defaultdict(set)
    for dirpath, files in walk_sources(root):
        for fn in files:
            if not fn.endswith(('.cpp', '.h', '.inl')):
                continue
            with open(os.path.join(dirpath, fn), encoding='latin1') as fh:
                text = fh.read()
            for m in _DECL_ADDR.finditer(text):
                aliases[int(m.group(2), 16)].add(m.group(1))
            for m in _ABOVE_ADDR.finditer(text):
                aliases[int(m.group(1), 16)].add(m.group(2))
    return aliases


def callee_tokens(name):
    """The identifiers that a call to the mapped function `name` shows in the source."""
    tokens = set()
    plain = name.split('(')[0]
    while '<' in plain:          # CInstPool<CRTNavMeshTerrain>::Free -> CInstPool::Free
        stripped = re.sub(r'<[^<>]*>', '', plain)
        if stripped == plain:
            break
        plain = stripped
    for cand in name_candidates(plain.strip()):
        tokens.add(cand.split('::')[-1])
    return tokens


def implicit_callee(name):
    """Calls the compiler makes without the name in the source: constructors (base, member,
    temporary objects), destructors and the copy of a structure."""
    plain = name.split('(')[0]
    while '<' in plain:          # AI::CInstancePool<T>::CInstancePool, a template's constructor
        stripped = re.sub(r'<[^<>]*>', '', plain)
        if stripped == plain:
            break
        plain = stripped
    parts = plain.strip().split('::')
    if len(parts) >= 2 and parts[-1] == parts[-2]:
        return True
    return '~' in plain or 'Copy' in parts[-1] and 'Place' in parts[-1]


SKIP_CALLEES = ('BSAssert', 'GetSingleton', 'operator', 'sub_', 'j_', 'nullsub', '`',
                'LogPrintf', '_security', '__')


def load_map(path, module):
    rows = []
    with open(path, encoding='utf-8', errors='replace') as fh:
        next(fh)
        for line in fh:
            parts = line.rstrip('\n').split('\t')
            if len(parts) >= 4 and parts[0] == module:
                rows.append((int(parts[1], 16), parts[3]))
    return sorted(set(rows))


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    orig_path, new_path = argv[1], argv[2]
    module = argv[3] if len(argv) > 3 else os.path.splitext(os.path.basename(new_path))[0]
    report_path = argv[4] if len(argv) > 4 else None
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

    orig = Image(orig_path)
    new = Image(new_path)
    rows = load_map(os.path.join(root, 'docs', 'address-map.tsv'), module)
    if not rows:
        raise SystemExit('no address-map entries for module %s' % module)

    by_name = collections.defaultdict(list)
    sizes = {}
    for addr, size, name in pdb_functions(new_path):
        by_name[name].append(addr)
        sizes[addr] = max(sizes.get(addr, 0), size)

    starts = sorted(set(a for a, _ in rows))
    next_start = {a: (starts[i + 1] if i + 1 < len(starts) else orig.text_hi)
                  for i, a in enumerate(starts)}

    # original address -> rebuilt address (unique names only)
    pairs = {}
    names = {}
    for addr, name in rows:
        names.setdefault(addr, name)
        for cand in name_candidates(name):
            hits = by_name.get(cand)
            if hits and len(set(hits)) == 1:
                pairs[addr] = hits[0]
                break
    rebuilt_of = pairs

    # function bodies of the sources (SOURCE_ROOT overrides the repository of this script)
    bodies = source_bodies(os.environ.get('SOURCE_ROOT', root))
    aliases = address_aliases(os.environ.get('SOURCE_ROOT', root))
    absent = set()
    for addr, name in rows:
        if addr not in pairs and any(c in bodies for c in name_candidates(name)):
            absent.add(addr)
    print('%s: %d map entries, %d paired with a PDB function' % (module, len(rows), len(pairs)),
          file=sys.stderr)

    od = Decoder(orig)
    nd = Decoder(new)
    mapped_orig = set(starts)
    mapped_new = set(pairs.values())
    orig_cache = {}
    new_cache = {}

    def orig_features(addr):
        if addr not in orig_cache:
            end = next_start.get(addr)
            if end is None:  # an unmapped original function: up to the next mapped one
                i = bisect.bisect_right(starts, addr)
                end = starts[i] if i < len(starts) else orig.text_hi
            orig_cache[addr] = od.features(addr, min(end, addr + 0x8000), bounded=False)
        return orig_cache[addr]

    def new_features(addr):
        if addr not in new_cache:
            size = sizes.get(addr, 0)
            new_cache[addr] = nd.features(addr, addr + size, bounded=True) if size else Features()
        return new_cache[addr]

    def closure(f, features_of, expected, depth):
        """The calls of f plus those of its callees outside `expected` (helpers the port split
        off, or functions the other image inlined at this place), up to depth levels."""
        calls = set(f.calls)
        slots, imports, consts = set(f.vslots), set(f.imports), set(f.consts)
        mapped = expected
        frontier = [c for c in f.calls if c not in mapped]
        seen = set(frontier)
        for _ in range(depth):
            nxt = []
            for c in frontier:
                cf = features_of(c)
                calls |= cf.calls
                slots |= cf.vslots
                imports |= cf.imports
                consts |= cf.consts
                for cc in cf.calls:
                    if cc not in mapped and cc not in seen:
                        seen.add(cc)
                        nxt.append(cc)
            frontier = nxt
        return calls, slots, imports, consts

    # how often each function is called directly, in both images: a callee called much less
    # often in the rebuild is mostly inlined there
    orig_callers = collections.Counter()
    new_callers = collections.Counter()
    for oaddr, naddr in pairs.items():
        for c in orig_features(oaddr).calls:
            orig_callers[c] += 1
        for c in new_features(naddr).calls:
            new_callers[c] += 1

    def nil_closure(f, features_of, depth=2, max_size=0x400):
        """The tree node layouts f and its small callees (the STL tree helpers) walk."""
        nil = set(f.nil)
        frontier, seen = list(f.calls), set(f.calls)
        for _ in range(depth):
            nxt = []
            for c in frontier:
                cf = features_of(c)
                if not cf.size or cf.size > max_size:
                    continue
                nil |= cf.nil
                for cc in cf.calls:
                    if cc not in seen:
                        seen.add(cc)
                        nxt.append(cc)
            frontier = nxt
        return nil

    findings = []
    restructured = []
    layout_findings = []
    for n, (oaddr, naddr) in enumerate(sorted(pairs.items())):
        if n % 1000 == 0:
            print('  %d / %d' % (n, len(pairs)), file=sys.stderr)
        if not sizes.get(naddr):
            continue
        of = orig_features(oaddr)
        nf = new_features(naddr)
        name = names[oaddr]
        items = []
        score = 0
        # the original side keeps only its own calls; the rebuilt side may have moved code into
        # unmapped helpers, whose calls count as made
        # descend into every rebuilt callee that is not the counterpart of a call the original
        # makes here: either a port-only helper or a function the original inlined
        expected = set(nd.resolve_thunk(rebuilt_of[c]) for c in of.calls if c in rebuilt_of)
        rebuilt_calls, rebuilt_slots, rebuilt_imports, rebuilt_consts = closure(
            nf, new_features, expected, 3)

        # container check: a std::set / std::map read through the wrong type walks its nodes
        # with another _Isnil offset (the storage NPC check: a set of pointers, 0x11, searched
        # as a map, 0x15, never met the head node). Inlining does not change the offset.
        onil = nil_closure(of, orig_features)
        # the rebuilt side looks deeper and into larger callees: what LTCG inlined or ICF
        # merged there is still found, so only a layout the rebuild really lacks is reported
        nnil = nil_closure(nf, new_features, 3, 0x2000)
        if onil - nnil and nil_closure(nf, new_features) - onil:
            layout_findings.append((oaddr, naddr, name, sorted(onil), sorted(nnil)))

        ratio = float(nf.size) / of.size if of.size else 1.0
        if ratio < 0.4 or ratio > 2.5:
            restructured.append((oaddr, naddr, name, of.size, nf.size))
            continue
        for target in sorted(of.calls):
            counterpart = rebuilt_of.get(target)
            if counterpart is None and target in absent:
                # ported in the source but not in the rebuilt exe: /OPT:REF drops a function that
                # nothing calls, so a left-out call can remove its callee entirely (the missing
                # AddPetData call). A function inlined everywhere disappears the same way.
                score += 2
                items.append('call to %s (orig 0x%X) not in the binary: the callee is absent from '
                             'the rebuilt exe (inlined everywhere, or never called; see the '
                             'source check)' % (names.get(target, '?'), target))
                continue
            if counterpart is None or counterpart == naddr:
                continue
            counterpart = nd.resolve_thunk(counterpart)
            if counterpart in rebuilt_calls:
                continue
            # inlined rather than left out: what the callee itself does (its calls, constants,
            # virtual slots, API calls) shows up in the rebuilt caller
            cf = orig_features(target)
            callee_calls = set(rebuilt_of[c] for c in cf.calls if c in rebuilt_of)
            if (callee_calls & rebuilt_calls) or (cf.consts & rebuilt_consts) \
                    or (cf.vslots & rebuilt_slots) or (cf.imports & rebuilt_imports):
                continue
            csize = sizes.get(counterpart, 0)
            label = '%s (orig 0x%X, rebuilt 0x%X, %d bytes' % (names.get(target, '?'), target,
                                                                counterpart, csize)
            inlined_rate = 1.0 - float(new_callers[counterpart]) / max(orig_callers[target], 1)
            if '::~' in names.get(target, ''):
                # a constructor's base / member destructor is called from its exception
                # cleanup, which the rebuild keeps in a funclet outside the function
                score += 2
                items.append('missing call to %s): a destructor, usually exception cleanup'
                             % label)
            elif callee_calls or cf.imports:
                # the callee's own calls are known in the rebuild and none is made here
                score += 40
                items.append('missing call to %s): none of its calls is in the rebuilt function'
                             % label)
            elif inlined_rate > 0.5 or not (cf.consts or cf.vslots):
                score += 2
                items.append('missing call to %s, inlined at %d%% of its call sites: probably '
                             'inlined here too)' % (label, int(100 * max(inlined_rate, 0))))
            else:
                score += 20
                items.append('missing call to %s): its constants / virtual calls are not in the '
                             'rebuilt function' % label)

        if of.frame and nf.frame + 8 <= of.frame:
            delta = of.frame - nf.frame
            score += 30 if delta >= 16 else 15
            items.append('stack frame 0x%X in the original, 0x%X rebuilt (-0x%X)'
                         % (of.frame, nf.frame, delta))

        missing_slots = sorted(of.vslots - rebuilt_slots)
        if missing_slots:
            score += 6 * len(missing_slots)
            items.append('virtual slot offsets not called: %s'
                         % ', '.join('+0x%X' % s for s in missing_slots))

        missing_imports = sorted(of.imports - rebuilt_imports)
        if missing_imports:
            score += 20 * len(missing_imports)
            items.append('API calls missing: %s' % ', '.join(missing_imports))

        missing_consts = sorted(of.consts - rebuilt_consts)
        if missing_consts:
            score += 3 * min(len(missing_consts), 10)
            items.append('constants missing: %s' % ', '.join('0x%X' % c for c in missing_consts[:12]))

        if items:
            findings.append((score, oaddr, naddr, name, of.size, nf.size, items))

    # source check: every mapped function the original calls directly must be named in the body
    # of the ported function (or of a helper it calls, two levels). Inlining plays no part here.
    # a helper called as Method() inside its class is found by its last name component; only
    # names defined at most 3 times (a common name such as Release would hide real misses)
    by_last = collections.defaultdict(list)
    for full in bodies:
        by_last[full.split('::')[-1]].append(full)

    def helper_body(token):
        b = bodies.get(token)
        if b is not None and '::' in token:
            return b
        fulls = by_last.get(token, ())
        if 0 < len(fulls) <= 3:
            merged = set()
            for full in fulls:
                merged |= bodies[full]
            return merged
        return b

    def body_closure(fname, depth=2):
        tokens = set()
        for cand in name_candidates(fname):
            tokens |= bodies.get(cand, set())
        frontier = set(tokens)
        for _ in range(depth):
            nxt = set()
            for t in frontier:
                b = helper_body(t)
                if b:
                    nxt |= b - tokens
            tokens |= nxt
            frontier = nxt
        return tokens

    source_findings = []
    for oaddr, fname in rows:
        if not any(c in bodies for c in name_candidates(fname)):
            continue
        toks = body_closure(fname)
        missing = []
        for target in sorted(orig_features(oaddr).calls):
            cname = names.get(target)
            if not cname or cname == fname or any(cname.startswith(s) or s in cname
                                                  for s in SKIP_CALLEES):
                continue
            if implicit_callee(cname):
                continue
            cf = orig_features(target)
            if cf.size <= 16 and not cf.calls:
                continue  # an accessor: the port often reads the field directly
            if not ((callee_tokens(cname) | aliases.get(target, set())) & toks):
                missing.append('%s (orig 0x%X)' % (cname, target))
        if missing:
            source_findings.append((len(missing), oaddr, fname, missing))
    source_findings.sort(key=lambda f: (-f[0], f[1]))

    findings.sort(key=lambda f: (-f[0], f[1]))
    lines = ['# %s: functions that differ from the original' % module, '',
             '%d map entries, %d paired, %d with differences. Highest score first; each line is '
             'a lead to check against the disassembly, not a confirmed bug.'
             % (len(rows), len(pairs), len(findings)), '']
    for score, oaddr, naddr, name, osize, nsize, items in findings:
        lines.append('## %s  (score %d)' % (name, score))
        lines.append('orig 0x%X (%d bytes decoded) / rebuilt 0x%X (%d bytes)' % (oaddr, osize, naddr, nsize))
        lines.extend('- ' + i for i in items)
        lines.append('')
    lines.append('# Container check: tree nodes walked with another layout')
    lines.append('')
    lines.append('%d functions. The _Isnil offsets (0xC + sizeof(element) + 1) of the std::map / '
                 'std::set nodes the function and its STL helpers test: an offset of the original '
                 'replaced by another one means a container of another element type, as in the '
                 'storage NPC endless loop (set of pointers 0x11 read as a map 0x15). A flag byte '
                 'compared twice can also show up here.' % len(layout_findings))
    lines.append('')
    for oaddr, naddr, name, onil, nnil in layout_findings:
        lines.append('- %s (orig 0x%X / rebuilt 0x%X): original %s, rebuilt %s'
                     % (name, oaddr, naddr, ' '.join('+0x%X' % d for d in onil),
                        ' '.join('+0x%X' % d for d in nnil)))
    lines.append('')
    lines.append('# Source check: calls of the original not named in the ported source')
    lines.append('')
    lines.append('%d functions. The callee may also be reached under another name (a wrapper, a '
                 'macro, a virtual call); check against the disassembly.' % len(source_findings))
    lines.append('')
    for count, oaddr, fname, missing in source_findings:
        lines.append('- %s (orig 0x%X): %s' % (fname, oaddr, ', '.join(missing)))
    lines.append('')
    lines.append('# Restructured (size ratio below 0.4 or above 2.5): not scored, compare by hand')
    lines.append('')
    for oaddr, naddr, name, osize, nsize in sorted(restructured, key=lambda r: -r[3]):
        lines.append('- %s: orig 0x%X %d bytes / rebuilt 0x%X %d bytes' % (name, oaddr, osize, naddr, nsize))
    text = '\n'.join(lines)
    if report_path:
        with open(report_path, 'w', encoding='utf-8') as fh:
            fh.write(text)
        print('report: %s' % report_path, file=sys.stderr)
    else:
        print(text)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
