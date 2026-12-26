# check_reinvention.py -> mechanical guard against reinventing already-ported/library types.
# Run on the files a port/cleanup fork touched, BEFORE commit. Nonzero exit = fix before committing.
#   python -I tools/check_reinvention.py SilkroadOnline/Client/client/Foo.cpp [more files...]
# It does NOT need a growing per-class rulebook: it computes the repo's own ported-class set and the
# PoolStl/engine real-type set, then flags any new file that shadows or re-externs one of them, plus a
# few fixed decompiler-smell patterns. The rule is general; this is its enforcement.
import os, re, sys, subprocess

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# --- the real types that must never be reinvented (fixed engine set) ---
REAL_TYPES = {
    'LString', 'LWString', 'LVector', 'LList', 'LMap', 'LHashMap',
    'CMemPool', 'CAllocPool', 'CInstPool', 'CAllocPoolAlign16', 'CMemPoolManager',
    'CJArchiveFm', 'IFileManager', 'CJArchiveMem',
}

def ported_class_set():
    # The REAL engine/shared types: classes DEFINED in JMX_Library *headers* (the ported engine &
    # shared libraries), plus the fixed REAL_TYPES. We deliberately do NOT include structs defined
    # only in SilkroadOnline\Client\client\*.cpp — those are the ALLOWED typed-struct fallback a
    # porter writes for an UNPORTED foreign subobject, not a reinvention of something that exists.
    # So the gate flags re-externing/shadowing a REAL engine type (CJArchiveFm, CAllocPool, ...),
    # never a local placeholder for an unported class. Keeps the gate precise, not bureaucratic.
    out = set()
    try:
        r = subprocess.run(
            ['grep', '-rhoE', '--include=*.h', r'^(class|struct)[ \t]+[A-Za-z_][A-Za-z0-9_]*[ \t]*(:|\{|$)',
             os.path.join(REPO, 'JMX_Library')],
            capture_output=True, text=True)
        for ln in r.stdout.splitlines():
            m = re.match(r'(class|struct)[ \t]+([A-Za-z_][A-Za-z0-9_]*)', ln)
            if m:
                out.add(m.group(2))
    except Exception as e:
        print('WARN: grep failed:', e)
    out |= REAL_TYPES
    return out

def check(path, ported):
    try:
        text = open(path, encoding='utf-8', errors='replace').read()
    except FileNotFoundError:
        return []
    findings = []
    base = os.path.splitext(os.path.basename(path))[0]
    # strip // and /* */ comments so comments describing the original are NOT flagged
    code = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    code = re.sub(r'//[^\n]*', '', code)
    lines = code.splitlines()
    for i, line in enumerate(lines, 1):
        s = line.strip()
        # 1) a LOCAL struct/class shadowing a type that is already defined elsewhere (reinvention).
        # A bare forward declaration ("class X;" / "struct X;") is NOT a definition -> never a shadow;
        # neither is an explicit specialisation ("template <>" + "struct X<T>") of a ported template.
        m = re.match(r'(?:struct|class)\s+([A-Za-z_][A-Za-z0-9_]*)\b', s)
        explicit_spec = (re.match(r'(?:struct|class)\s+[A-Za-z_]\w*\s*<', s) and i >= 2
                         and re.match(r'template\s*<\s*>', lines[i - 2].strip()))
        if m and not explicit_spec and not re.match(r'(?:struct|class)\s+[A-Za-z_][A-Za-z0-9_]*\s*;', s):
            name = m.group(1)
            if name in REAL_TYPES:
                findings.append((i, 'SHADOW-REAL', f'local {name} shadows the engine type -> delete it, use the real header'))
            elif name in ported and name != base and '::' not in s:
                findings.append((i, 'SHADOW-PORTED', f'redefines ported class {name} -> include its header instead'))
        # 2) extern re-declaring a ported class's method as <Class>_<Method> or <Class>::<Method>
        me = re.search(r'\bextern\b.*?\b([A-Z][A-Za-z0-9_]*)(?:_|::)([A-Za-z0-9_]+)\s*\(', s)
        if me and me.group(1) in ported and me.group(1) in REAL_TYPES | ported:
            # only flag when the owner is a type we actually have in the repo
            if me.group(1) in ported:
                findings.append((i, 'EXTERN-PORTED', f'externs {me.group(1)}::{me.group(2)} -> {me.group(1)} is ported, call the real method'))
        # 3) reinvented SSO string field triple
        if re.search(r'\binlineBuf\b', s) or re.search(r'\bheap(Ptr)?\b.*\bcapacity\b', s):
            findings.append((i, 'SSO-STRING', 'hand-rolled SSO string field -> use LString/LWString'))
        # 4) raw decompiler global
        if re.search(r'\bg_(dword|off|word|byte)_[0-9A-Fa-f]{5,}\b', s):
            findings.append((i, 'RAW-GLOBAL', 'raw g_dword_/off_ global -> name it'))
        # 5) decompiler temporaries: v<n> locals or a<n> params or bare sub_ in code
        if re.search(r'\bv\d+\s*=', s) or re.search(r'\b(int|DWORD|void\s*\*|char|float|BYTE|WORD)\s+a\d+\b', s):
            findings.append((i, 'TEMP-NAME', 'decompiler temporary (vN / aN) -> give it a semantic name'))
        # 6) re-externed CRT/compiler jump thunk (j_j__free, j_j__malloc, j___free, j_memcpy, ...): the
        #    decompiler's name for a plain CRT function reached through an import thunk. Do NOT extern the
        #    thunk -- include the header and call the real free/malloc/memcpy/etc.
        for m in re.finditer(r'\bj_j?_{0,2}[A-Za-z_]\w*\b', s):
            if m.group(0) in ('j_common_ptr', 'j_compress_ptr', 'j_decompress_ptr'):
                continue    # libjpeg C API types, not jump thunks
            findings.append((i, 'CRT-THUNK', 'j_ CRT/compiler thunk -> include the header and call the real function (free/malloc/memcpy/...)'))
            break
    return findings

def main():
    files = sys.argv[1:]
    if not files:
        print('usage: python -I tools/check_reinvention.py <file> [file...]'); return 2
    ported = ported_class_set()
    total = 0
    for f in files:
        fs = check(f, ported)
        for i, cat, msg in fs:
            print(f'{f}:{i}  {cat}  {msg}')
        total += len(fs)
    if total:
        print(f'\n{total} reinvention finding(s) -> fix before commit (see docs/PORTING_RULES.md).')
        return 1
    print('check_reinvention: clean')
    return 0

if __name__ == '__main__':
    sys.exit(main())
