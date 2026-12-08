"""Set a value in a module block of the servers' Server.cfg.

Server.cfg holds one block per module:

    SR_GameServer
    {
        Certification "192.168.1.121",15882
        ExpRatio      100
    }

Keys the framework does not know end up in the module's extra values (ServerConfig_FindExtraValue),
which is where the rewrite reads its keys from. set_block_value replaces the line of the key in
the block or adds it before the block's closing brace; everything else of the file (comments,
other blocks, line endings, code page) stays byte for byte.
"""


def set_block_value(path, block, key, value):
    """Sets 'key "value"' in the top level block named block. Returns 'replaced' or 'added'."""
    raw = open(path, 'rb').read()
    text = raw.decode('latin-1')
    newline = '\r\n' if '\r\n' in text else '\n'
    lines = text.split(newline)

    start = None
    for i, line in enumerate(lines):
        if line.strip() == block:
            j = i + 1
            while j < len(lines) and not lines[j].strip():
                j += 1
            if j < len(lines) and lines[j].strip() == '{':
                start = j
                break
    if start is None:
        raise SystemExit('no %s block in %s' % (block, path))

    depth = 0
    end = None
    found = None
    for k in range(start, len(lines)):
        code = lines[k].split('//', 1)[0]
        tokens = code.split()
        if depth == 1 and tokens and tokens[0] == key:
            found = k
        depth += code.count('{') - code.count('}')
        if depth == 0:
            end = k
            break
    if end is None:
        raise SystemExit('the %s block of %s is not closed' % (block, path))

    entry = '\t%-31s "%s"' % (key, value)
    if found is not None:
        lines[found] = entry
        result = 'replaced'
    else:
        lines.insert(end, entry)
        result = 'added'
    open(path, 'wb').write(newline.join(lines).encode('latin-1'))
    return result
