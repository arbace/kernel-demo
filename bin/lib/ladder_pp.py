"""bin/ladder's texts: a unit preprocessed by Arbace's own preprocessor (its bin/repr-c pp-units) instead of gcc -E, a token a line, and
held to gcc -E's tokens before anything is printed from it. Python's standard library alone."""
import functools, os, re, shlex

# a preprocessing token of C as gcc -E's text shows it, white space before it told apart
TOK = re.compile(r'''[ \t\f\v]+|(?P<t>(?:u8|[uUL])?"(?:[^"\\]|\\.)*"|(?:u8|[uUL])?'(?:[^'\\]|\\.)*'|\.?[0-9](?:[eEpP][+-]|[0-9A-Za-z_.$])*|[A-Za-z_$\x80-\xff][A-Za-z0-9_$\x80-\xff]*'''
                 r'''|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\*=|/=|%=|\+=|-=|&=|\^=|\|=|\#\#|.)''')


@functools.lru_cache(1 << 20)
def of_line(l):
    """The tokens of one line; the units' headers give the same lines again and again."""
    if l.startswith('# '): return ()
    if l.startswith('#pragma'): return ('#pragma ' + ' '.join(l[7:].split()),)
    return tuple(m['t'] for m in TOK.finditer(l) if m['t'])


def tokens(text):
    """The tokens of a preprocessed text, a pragma's line one of them; line markers and white space no part of it."""
    r = []
    for l in text.split('\n'): r += of_line(l)
    return r


def differs(own, gcc):
    """None, or where the two texts' tokens first part."""
    a, b = tokens(own), tokens(gcc)
    if a == b: return None
    k = next((k for k, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
    return 'token %d of %d is %r, gcc\'s %r' % (k, len(b), a[k][:40] if k < len(a) else 'none', b[k][:40] if k < len(b) else 'none')


def line(to, cwd, src, cmd):
    """The unit's line for pp-units: the output, the compiler's directory, the source, the options of the build's command CMD."""
    t, o, k = shlex.split(cmd)[1:], [], 0
    while k < len(t):
        a = t[k]; k += 1
        if a == '-o': k += 1; continue
        if a == '-c' or a.startswith(('-Wp,', '-Werror')): continue
        if a == '-include' and os.path.isabs(t[k]): t[k] = os.path.relpath(t[k], cwd)      # an #include of an absolute path is not there yet
        o.append(a)
    return '\t'.join([to, cwd, src] + o) + '\n'


def read_opts(cmd):
    """The options of the build's command CMD that say what the source's text is, for c2r-objects reading the source itself."""
    t, o, k = shlex.split(cmd)[1:], [], 0
    while k < len(t):
        a = t[k]; k += 1
        if a in ('-I', '-D', '-U', '-include', '-isystem', '-iquote', '-idirafter'): o += [a, t[k]]; k += 1
        elif a in ('-nostdinc', '-fPIC') or re.match(r'-(?:[IDUO].|include.|isystem.|fmacro-prefix-map=)', a): o.append(a)
    if any(re.search(r'\s', x) for x in o): raise SystemExit('ladder: an option with a space in it: ' + ' '.join(x for x in o if re.search(r'\s', x)))
    return o
