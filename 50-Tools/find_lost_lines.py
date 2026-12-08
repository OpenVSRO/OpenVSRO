"""List code lines that refactoring commits removed without putting them back anywhere.

    py 50-Tools\\find_lost_lines.py [commit message regex] [--all]

The restructure passes turned placeholder functions into members by rewriting their call sites;
a few call sites lost a line instead (the party exp bonus of CGObjNPC::GiveExpToPC, the party ID
test of Skill_IsValidTarget, both in Restructure R4a 375c825). For every commit whose message
matches (default: Restructure, Link gaps, placeholder), each removed .cpp code line is kept as
a lead when:

- no added line of the same hunk shares half of its identifiers (a renamed call keeps its
  arguments: GObjPC_GetParty(pPC) -> pPC->GetParty()),
- the hunk does not remove a whole function (moved into a class or another file),
- the file as it is today does not hold 80 % of those identifiers (restored later), and
- the hunk is a pure deletion (no added line at all), the shape of the two bugs above; --all
  also lists the hunks that replaced the line with something else (many more, mostly renames).

A lead is a line to compare with the disassembly: most are declarations or constants moved to
another file (search the repository for them), or calls renamed in a later commit.
"""
import os
import re
import subprocess
import sys

IDENT = re.compile(r'[A-Za-z_]\w*|\b0x[0-9A-Fa-f]+\b|\b\d+(?:\.\d+)?f?\b')
NOISE = {'if', 'else', 'return', 'for', 'while', 'const', 'static_cast', 'reinterpret_cast',
         'DWORD', 'WORD', 'BYTE', 'int', 'float', 'double', 'void', 'BOOL', 'TRUE', 'FALSE',
         'NULL', 'this', 'CGObjPC', 'CGObjChar', 'CGObj', 'char', 'unsigned', 'pPC', 'pChar',
         'pObj', 'p', 'GObjPC', 'GObjChar'}
FUNCTION_HEAD = re.compile(r'^(?:inline |static )?[A-Za-z_][\w:<>*& ]*\s[\w:~*&]+\s*\(')
PLACEHOLDER_PREFIX = re.compile(r'^(?:GObjPC|GObjChar|GObj|GObjNPC|GItem|GStorage)_')


def idents(line):
    return set(IDENT.findall(line)) - NOISE


def code(line):
    s = line.strip()
    if not s or s.startswith(('//', '/*', '*', '#')):
        return None
    s = s.split('//')[0].strip()
    if s in ('{', '}', '};', 'break;', 'else', 'return;') or len(s) < 6:
        return None
    if not re.search(r'\w\s*\(|=', s):
        return None  # declarations, labels
    return s


def hunks_of(repo, commit):
    diff = subprocess.run(['git', '-C', repo, 'show', '--format=', '-U0', '--no-renames', commit,
                           '--', '*.cpp'], capture_output=True, text=True,
                          encoding='latin1').stdout
    fname, cur, hunks = None, None, []
    for line in diff.splitlines():
        if line.startswith('+++ '):
            fname = line[6:]
        elif line.startswith('@@'):
            cur = [fname, line.split('@@')[1].strip(), [], []]
            hunks.append(cur)
        elif cur is not None and line.startswith('-') and not line.startswith('---'):
            cur[2].append(line[1:])
        elif cur is not None and line.startswith('+') and not line.startswith('+++'):
            cur[3].append(line[1:])
    return hunks


def main(argv):
    show_all = '--all' in argv
    args = [a for a in argv[1:] if a != '--all']
    pattern = args[0] if args else 'Restructure|Link gaps|placeholder'
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    commits = subprocess.run(['git', '-C', repo, 'log', '--format=%h', '-E', '--grep', pattern],
                             capture_output=True, text=True).stdout.split()
    for commit in commits:
        for fname, where, removed, added in hunks_of(repo, commit):
            if fname is None or fname == 'dev/null':
                continue  # a deleted file: moved elsewhere
            if added and not show_all:
                continue
            if any(FUNCTION_HEAD.match(r) and not r.rstrip().endswith(';') for r in removed):
                continue  # a whole function removed
            try:
                with open(os.path.join(repo, fname), encoding='latin1') as fh:
                    # a statement may span two lines: each line with the next one
                    lines = fh.read().splitlines()
                current_lines = [a + ' ' + b for a, b in zip(lines, lines[1:] + [''])]
            except IOError:
                continue
            added_ids = [idents(a) for a in added]
            all_added = set().union(*added_ids) if added_ids else set()
            for r in removed:
                if not r.startswith((' ', '\t')):
                    continue  # file scope: a declaration, constant or global moved elsewhere
                s = code(r)
                ids = idents(s) if s else None
                if not ids:
                    continue
                best = max((len(ids & a) / float(len(ids)) for a in added_ids), default=0)
                if best >= 0.5 or (added and len(ids - all_added) <= 1):
                    continue
                keys = set(PLACEHOLDER_PREFIX.sub('', k) for k in ids)
                if any(len(keys & set(IDENT.findall(c))) >= 0.8 * len(keys)
                       for c in current_lines):
                    continue  # still in the file (restored, or the member form of the call)
                print('%s %s %s | %s' % (commit, fname, where, s[:150]))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
