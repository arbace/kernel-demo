"""The units that ask the size of an object, named without a print. bin/sized's: a line a unit, the functions left in its text that ask __builtin_object_size or
__builtin_dynamic_object_size (so many, and the first), and the checks that gcc's own object of the unit makes with such a size: only a unit with one of these can lose one.
A static function, or an inline one of a header, that nothing left in the text names is dropped, as gcc drops it; what stands under a condition gcc knows to be false is not."""
import concurrent.futures as cf, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ASKS = re.compile(r'\b__builtin_(?:dynamic_)?object_size\b')
QUOTED = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'')
WORD, MARK = re.compile(r'[A-Za-z_]\w*'), re.compile(r'[{}();]')
SPAN = b'field-spanning write'


def bare(h):
    """The declaration H without its attributes, typeofs and asm names."""
    r, i = [], 0
    for m in re.finditer(r'\b(?:__attribute__|__typeof__|typeof|__typeof_unqual__|typeof_unqual|__asm__|asm|__alignas__|_Alignas)\s*\(', h):
        if m.start() < i: continue
        r.append(h[i:m.start()]); n, j = 1, m.end()
        while n and j < len(h): n += (h[j] == '(') - (h[j] == ')'); j += 1
        i = j
    return ''.join(r + [' ', h[i:]])


def chunks(t):
    """The text's outermost declarations, [(header, body or None)]: a function's body, an object's initializer."""
    r, depth, par, start, brace = [], 0, 0, 0, None
    for m in MARK.finditer(t):
        c, i = m[0], m.start()
        if c == '{':
            if depth == 0 and par == 0 and brace is None: brace = i
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0 and par == 0 and brace is not None:
                h = t[start:brace]
                if '=' not in bare(h) and '(' in bare(h) and not re.match(r'\s*(typedef|struct|union|enum)\b[^()]*$', bare(h)):
                    r.append((h, t[brace:i + 1])); start, brace = i + 1, None
        elif depth == 0:
            if c == '(': par += 1
            elif c == ')': par -= 1
            elif par == 0: r.append((t[start:i], None)); start, brace = i + 1, None
    if depth or par: raise ValueError('braces that do not close')
    return r


def asked(t):
    """(the functions and objects of the text T that are left, those of them that ask a size)."""
    t = QUOTED.sub('""', t)
    nodes, roots = {}, set()
    for h, b in chunks(t):
        s = bare(h)
        if b is None:
            if '=' not in s: continue
            left = s.split('=', 1)[0]
            m = re.search(r'([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*$', left) or re.search(r'\(\s*\*+\s*(?:const\s+)?([A-Za-z_]\w*)', left)
            name, b, free = (m[1] if m else '?'), h.split('=', 1)[1], bool(m)
        else:
            m = re.search(r'([A-Za-z_]\w*)\s*\(', s)
            name, free = (m[1] if m else '?'), bool(m)
        kept = re.search(r'\b_*(?:used|constructor)_*\b', h) or not (re.search(r'\bstatic\b', s) or 'gnu_inline' in h)
        names, does = nodes.get(name, (set(), False))
        nodes[name] = (names | set(WORD.findall(b)), does or bool(ASKS.search(b)))
        if kept or not free: roots.add(name)
    seen, todo = set(roots), list(roots)
    while todo:
        new = {x for x in nodes[todo.pop()][0] if x in nodes} - seen
        seen |= new; todo += new
    return seen, sorted(x for x in seen if nodes[x][1])


def one(i):
    import checks, k3
    u = k3.tus()[i]
    cmd = u[3].replace(' -c -o ' + u[2], ' -E -P') + ' ' + u[1]
    p = subprocess.run(['sh', '-c', cmd], cwd=k3.REF, capture_output=True, text=True, errors='replace')
    if p.returncode: return i, None, 'no text: ' + p.stderr.strip()[-200:], ''
    try: fs = asked(p.stdout)[1]
    except (ValueError, KeyError) as e: return i, None, 'not read: %s' % e, ''
    o = '%s/%s' % (k3.REF, u[2])
    n = subprocess.run(['nm', '-u', o], capture_output=True, text=True, check=True).stdout.split()
    made = sorted({x for x in n if checks.NAMES.fullmatch(x)}) + (['span'] if SPAN in open(o, 'rb').read() else [])
    return i, len(fs), ' '.join(fs[:3]), ' '.join(made)


def main(to, width, ids):
    """The units IDS, or every C unit of the reference, into the table TO; those it has stay."""
    import k3
    have = {l.split('\t')[0] for l in open(to)} if os.path.exists(to) else set()
    todo = [i for i in (ids or sorted(k3.tus())) if i not in have]
    with cf.ProcessPoolExecutor(int(width)) as p, open(to, 'a') as f:
        for r in p.map(one, todo): f.write('\t'.join('error' if x is None else str(x) for x in r) + '\n'); f.flush()


def told(to, d):
    """The same of the texts D/UNIT.i of another build, without its objects: no third column."""
    with open(to, 'w') as f:
        for x in sorted(os.listdir(d)):
            fs = asked(open(os.path.join(d, x), errors='replace').read())[1]
            f.write('\t'.join([x[:-2], str(len(fs)), ' '.join(fs[:3]), '']) + '\n')


if __name__ == '__main__': told(*sys.argv[2:]) if sys.argv[1] == '--texts' else main(sys.argv[1], sys.argv[2], sys.argv[3:])
