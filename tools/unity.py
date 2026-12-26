r"""Which neighbouring sources can share a unity file (tools\gen_ninja.py, compiler(..., unity=True)).

A unity file #includes several sources, so the names a source keeps to itself (static at file scope,
the contents of an unnamed namespace, its macros) must not repeat in one group. local_names() finds
them without a compiler; groups() starts a new unity file at a repeated name, and at the limits.
What it cannot see (a local name that is ambiguous with one of a header, for example) is a compile
error: list the source in the "alone" list of targets.py, or give the name a better one.
"""
import json
import os
import re

MAX_FILES = 12          # sources in one unity file
MAX_BYTES = 200000      # source text in one unity file
INL_FOLDERS = ('', 'SilkroadOnline\\Server', 'SilkroadOnline\\Client', 'JMX_Library')

_STRIP = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
_DIRECTIVE = re.compile(r'^[ \t]*#(?:[^\n\\]|\\.|\\\n)*', re.M)
_TOKEN = re.compile(r'[{};]|\bnamespace\s*\{|\bnamespace\s+[\w:]+\s*\{|\bextern\s+""\s*\{')
_PREFIX = re.compile(r'^(?:[A-Z][A-Z0-9_]+\s*\([^;{}]*?\)\s*?\n\s*|template\s*<[^{;]*?>\s*(?=[a-zA-Z_]))+')
_NO_NAME = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'operator', 'const', 'static',
            '__declspec', 'alignas', 'decltype', 'defined', 'enum', 'struct', 'union', 'class'}


def _declared(text):
    """The names a declaration (its text up to the { or ;) declares."""
    if text.startswith(('static_assert', 'using namespace')):
        return []
    m = (re.match(r'using\s+(\w+)\s*=', text) or
         re.match(r'(?:typedef\s+)?(?:struct|class|union|enum)(?:\s+(?:class|struct))?\s+(\w+)'
                  r'\s*(?::[^:].*)?$', text, re.S))
    if m:
        return [m[1]]
    if text.startswith('typedef'):
        m = (re.search(r'\(\s*(?:\w+\s*)?\*\s*(\w+)\s*\)', text) or
             re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$', text))
        return [m[1]] if m else []
    head = re.split(r'(?<![=!<>])=(?!=)', text)[0]
    m = None
    if not re.match(r'[^(]*\b\w+\s*\([^*]', head):      # a function pointer: (*name)
        m = re.search(r'\(\s*(?:\w+::)?\*\s*(?:const\s+)?(\w+)\s*(?:\[[^\]]*\])?\s*\)', head)
    m = (m or re.search(r'([\w:~]+)\s*(?:<[^()]*>)?\s*\(', head) or
         re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$', head))
    return [m[1]] if m and '::' not in m[1] else []


def local_names(text, read=lambda name: ''):
    """The names a source declares for itself, its macros and the .inl files it includes, with
    their names. read(name) returns the text of an .inl file."""
    names = set()
    for inl in re.findall(r'^[ \t]*#[ \t]*include[ \t]*"([^"]*\.inl)"', text, re.M):
        names |= {'#' + inl} | local_names(read(inl), read)
    text = _STRIP.sub(lambda m: '""' if m[0][0] in '"\'' else ' ', text)
    names.update(re.findall(r'^[ \t]*#[ \t]*define[ \t]+(\w+)', text, re.M))
    text = _DIRECTIVE.sub('', text)
    stack, start, enum = [], 0, None        # stack: 'anon', 'ns', 'body'
    for m in _TOKEN.finditer(text):
        token = m[0]
        if 'body' in stack:
            if token.endswith('{'):
                stack.append('body')
            elif token == '}':
                stack.pop()
            if 'body' not in stack:
                if enum is not None:
                    names.update(re.findall(r'(?:^|,)\s*(\w+)', text[enum:m.start()]))
                    enum = None
                start = m.end()
            continue
        if token[0] in 'ne' and token.endswith('{'):
            stack.append('anon' if re.match(r'namespace\s*\{', token) else 'ns')
            start = m.end()
            continue
        if token == '}':
            if stack:
                stack.pop()
            start = m.end()
            continue
        # Without macro calls that need no semicolon (BS_IMPLEMENT_DYNCREATE(...)) and template<>.
        decl = _PREFIX.sub('', text[start:m.start()].strip())
        start = m.end()
        if token == '{':
            stack.append('body')
        # An unscoped enum also declares its values, and they are visible to the sources after it
        # wherever it stands.
        if token == '{' and re.match(r'(?:typedef\s+)?enum\b(?!\s+(?:class|struct)\b)', decl):
            enum = m.end()
        if token == ';' and re.match(r'(?:struct|class|union|enum)\s+(?:class\s+)?\w+$', decl):
            continue        # a forward declaration
        if decl and ('anon' in stack or re.match(r'(?:inline\s+)?static\b|(?:typedef\s+)?'
                                                 r'(?:struct|class|union|enum)\b|typedef\b|using\b',
                                                 decl)):
            names.update(_declared(decl))
    return names - _NO_NAME


class Names:
    """local_names() of files, remembered in a file by time stamp and size."""

    def __init__(self, root, cache):
        self.root, self.cache, self.new = root, os.path.join(root, cache), {}
        with open(os.path.abspath(__file__), encoding='latin-1') as f:
            self.version = str(hash_text(f.read()))
        try:
            with open(self.cache, encoding='latin-1') as f:
                old = json.load(f)
            self.old = old['files'] if old['version'] == self.version else {}
        except (OSError, ValueError, KeyError):
            self.old = {}

    def get(self, source):
        if source not in self.new:
            path = os.path.join(self.root, source)
            st = os.stat(path)
            key = [st.st_mtime_ns, st.st_size]
            e = self.old.get(source)
            if e is None or e[0] != key:
                with open(path, encoding='latin-1') as f:
                    e = [key, sorted(local_names(f.read(), self.read_inl))]
            self.new[source] = e
        return set(self.new[source][1])

    def read_inl(self, name):
        for folder in INL_FOLDERS:
            path = os.path.join(self.root, folder, name)
            if os.path.isfile(path):
                with open(path, encoding='latin-1') as f:
                    return f.read()
        return ''

    def save(self):
        os.makedirs(os.path.dirname(self.cache), exist_ok=True)
        self.old.update(self.new)
        with open(self.cache, 'w', encoding='latin-1') as f:
            json.dump({'version': self.version, 'files': self.old}, f)


def hash_text(text):
    import hashlib
    return hashlib.sha256(text.encode('latin-1')).hexdigest()[:16]


def groups(names, root, sources, kind):
    """Splits sources into runs of neighbours. The order stays: it is the link order and the order
    of the static initializers. kind(source) is None for a source that stays alone; only sources of
    the same kind are joined."""
    out, size, last, have = [], 0, None, set()
    for src in sources:
        k = kind(src)
        n = os.path.getsize(os.path.join(root, src))
        own = names.get(src) if k is not None else set()
        if (k is not None and k == last and len(out[-1]) < MAX_FILES and size + n <= MAX_BYTES
                and not own & have):
            out[-1].append(src)
            size += n
            have |= own
        else:
            out.append([src])
            size, have = n, own
        last = k
    return out
