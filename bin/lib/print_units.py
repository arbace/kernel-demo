"""Alpine's kernel printed back from Arbace's forms, unit by unit (bin/print-units).

  list            WORK/units.tsv: every C unit, its kind (vmlinux or module), source (@out/ when the build made it), object, compile command and
                  the command that follows it (objtool). vmlinux's from Kbuild's .cmd files; the modules', which tree a has not built but for
                  three, from Kbuild itself: `make -n modules`
  sizes           WORK/sizes.tsv: the bytes of each unit's gcc -E text (`run` begins with the smallest). A unit that reads a file which the build
                  makes, and tree a has not, is given to Kbuild first
  sample [N] [B]  WORK/sample: of each kind N units (60), every K-th of the list sorted by source, K = units div N, from the first; and the B (10)
                  with the largest texts among all
  run [--list FILE] [--only REGEX] [--max-kb N] [--min-kb N] [--again] [--keep]
                  each unit without a row in WORK/results.tsv: gcc -E by its own command, read and printed, the :lines print (the forms' own C)
                  compiled as preprocessed C by the same command and its objtool step, the object compared. Stopped, it goes on where it was
  source [as run] the second column, WORK/source.tsv: the source file itself with its directives read under the unit's options and printed
                  back: the text, byte for byte. No compiler
  control         of one unit: its print's object passes; with one token of the print changed it must differ, and so must another unit's object
  faults          WORK/results.tsv's and source.tsv's rows that are not equal, by cause
  record DIR      DIR/print-units.tsv and, when there are rows, DIR/print-source.tsv: a row a unit, counts first

Nothing is written into tree a, and nothing is mounted. `list` and `sizes` let Kbuild work in a plain copy of it without the kernel's objects
(WORK/tree/copy, gone afterwards); what it made for the units that need it stays in WORK/tree/up, their names in WORK/tree/needs, and those units
are compiled in WORK/tree/links, a tree of links to tree a's files with these laid in as plain files. All others are compiled in tree a itself, each
output in the worker's own directory: a command whose output cannot be sent there is refused, and `run` compares tree a's listing before and after.
The original object is tree a's; a module's that tree a has not is made here, by its own command from its own source, and compared with Kbuild's
where there is one (`control`). Verdicts:
  equal           byte for byte, debugging sections included
  equal-code      byte for byte without the debugging sections (strip -g on both). The forms' own C is spelled over other lines and columns than
                  the source, and those sections hold them. Cause `lines`: print and gcc -E's text, each with its line markers out and its
                  lines joined to one between pragmas, compiled alike give one object byte for byte, debugging sections included (without
                  columns and gcc's marks of where a statement begins, which the print's braces move). Else the sections that differ then
  differs         the cause names the sections, and `text:` before them when gcc -E's own text gives that object too (then not the print's fault)
  refused, too-slow, no-text, read-error, cc-error   the cause is the tool's own message, without its quotations of the source
Python's standard library alone; run with -I."""
import collections
import concurrent.futures as cf
import hashlib
import os
import queue
import re
import select
import signal
import shlex
import shutil
import subprocess
import sys
import threading
import time

REPO = sys.argv[1]
sys.path.insert(0, REPO + '/bin/lib')
sys.dont_write_bytecode = True
from tree_copy import listing, walk
W = os.path.abspath(os.environ['PU_WORK'])
COPY, MADE, LINKS, NEEDS = W + '/tree/copy', W + '/tree/up', None, set()
A = os.environ['KERNEL_DEMO_WORK'] + '/alp/a/out'
SRC, CC, ARBACE = os.environ['KERNEL_DEMO_TREE'], os.environ['KERNEL_DEMO_CC'], os.environ['ARBACE']
STAMP = '2026-12-23 12:06:21'       # bin/ref-alp's
ENV = dict(os.environ, KBUILD_BUILD_TIMESTAMP=STAMP, KBUILD_BUILD_USER='kd', KBUILD_BUILD_HOST='kd', KBUILD_BUILD_VERSION='1-Alpine', LC_ALL='C')
COLS = ['kind', 'unit', 'verdict', 'cause', 'text_bytes', 'full', 'read_s', 'peak_mib', 'cc_s', 'text_sha', 'print_sha']
U = collections.namedtuple('U', 'kind src obj cmd post')
OVER_AE = '%s/over-%d.ae' % (W, os.getpid())
FLAT = ' -gno-column-info -gno-statement-frontiers -gno-variable-location-views'
E_ = {'no-text', 'read-error', 'refused', 'too-slow', 'cc-error', 'differs'}


UNSENT = "the command's output cannot be sent out of tree a: not run"


def name(path): return os.path.relpath(path, SRC) if path.startswith(SRC + '/') else '@out/' + path


def ident(u): return u.obj[:-2].replace('/', '__')


def sha(b): return hashlib.sha256(b).hexdigest()[:16]


def split(obj, line):
    """A recipe's compile command and what follows it up to fixdep: (command, post), or None when it is not of a .c"""
    parts = [p.strip() for p in line.split(' ; ')]
    cmd = parts[0]
    if not cmd or not cmd.split()[-1].endswith('.c') or ' -c -o %s ' % obj not in cmd: return None
    post = [q.strip() for p in parts[1:] for q in p.split(';') if q.strip()]
    keep = []
    for p in post:
        if 'scripts/basic/fixdep' in p: break
        if not p.endswith(' ' + obj): sys.exit('print-units: %s: an unknown command follows the compiler: %s' % (obj, p[:80]))
        keep.append(p[:-len(obj)].strip())
    return re.sub(r' -Wp,-MMD,\S+', '', cmd), ' ; '.join(keep)


def saved(obj):
    d, b = os.path.split(obj)
    return next((x.split(':=', 1)[1].strip() for x in open('%s/%s/.%s.cmd' % (A, d, b)) if x.startswith('savedcmd_')), '')


def fresh(d):
    """The directory d, empty"""
    if os.path.lexists(d): shutil.rmtree(d)
    os.makedirs(d)
    return d


def copy():
    """Tree a as plain files in WORK/tree/copy, where Kbuild may write (through links it would write into tree a): without the kernel's own objects"""
    d = fresh(COPY); ds, fs = walk(A)
    for x in ds: os.makedirs(d + '/' + x, exist_ok=True)
    for f in fs:
        if not (f.startswith(('tools/', 'scripts/')) or not re.search(r'(\.o|\.a|\.ko)$|(^|/)(\.tmp_)?vmlinux[^/]*$|(^|/)bzImage$', f) or f.endswith(('.S', '.lds', '.h'))): continue
        shutil.copy2(A + '/' + f, d + '/' + f, follow_symlinks=False)


def links():
    """WORK/tree/links, made anew for this process: links to tree a's files, and what Kbuild made for the units of WORK/tree/needs as plain files"""
    global LINKS
    if not NEEDS: return
    LINKS = fresh('%s/links-%d' % (W, os.getpid())); ds, fs = walk(A)
    for x in ds: os.makedirs(LINKS + '/' + x, exist_ok=True)
    for f in fs: os.symlink(A + '/' + f, LINKS + '/' + f)
    ds, fs = walk(MADE)
    for x in ds: os.makedirs(LINKS + '/' + x, exist_ok=True)
    for f in fs:
        if os.path.lexists(LINKS + '/' + f): os.remove(LINKS + '/' + f)
        shutil.copy2(MADE + '/' + f, LINKS + '/' + f)


def tree(u):
    """The directory the unit is compiled in"""
    return LINKS if u.obj in NEEDS else A


def make(out, err, *targets):
    with open(out, 'w') as o, open(err, 'w') as e:
        return subprocess.run(['make', '-C', SRC, 'O=' + COPY, 'ARCH=x86_64', 'CC=' + CC, 'RUSTC=no-rustc', 'AWK=awk', *targets], stdout=o, stderr=e, env=ENV).returncode


def lst():
    us, seen = [], set()
    for o in subprocess.run(['ar', 't', A + '/vmlinux.a'], capture_output=True, text=True, check=True).stdout.split():
        o = os.path.relpath(o, A) if o.startswith('/') else o
        s = saved(o)
        c = split(o, s)
        if not c and o.endswith('.pi.o'):       # made of NAME.o by objcopy: that one is judged
            o = o.replace('.pi.o', '.o'); c = split(o, saved(o))
        if c and o not in seen: seen.add(o); us.append(U('vmlinux', name(c[0].split()[-1]), o, *c))
    n = len(us)
    copy(); make(W + '/dry.log', W + '/dry.err', '-n', '-k', '-j4', 'modules'); shutil.rmtree(COPY)      # ends at modpost, which finds no modules.order
    for l in open(W + '/dry.log'):
        m = re.search(r"echo '  CC \[M\]  (\S+)'", l)
        if not m: continue
        c = split(m.group(1), l[l.index(CC + ' '):].rstrip('\n'))
        if c and m.group(1) not in seen: seen.add(m.group(1)); us.append(U('module', name(c[0].split()[-1]), m.group(1), *c))
    made = 0                                # the modules' units that tree a has: nothing for make to do
    for dp, _, fs in os.walk(A):
        for f in fs:
            if not (f.startswith('.') and f.endswith('.o.cmd')): continue
            o = os.path.relpath(dp + '/' + f[1:-4], A)
            if o in seen: continue
            s = saved(o)
            if ' -DMODULE ' in s and split(o, s) and not o.endswith('.mod.o'):
                seen.add(o); made += 1; c = split(o, s); us.append(U('module', name(c[0].split()[-1]), o, *c))
    os.remove(W + '/dry.log'); os.remove(W + '/dry.err')
    with open(W + '/units.tsv', 'w') as f: f.writelines('\t'.join(u) + '\n' for u in us)
    print('print-units list: %d C units of vmlinux, %d of modules (%d of them built in tree a)' % (n, len(us) - n, made))


def load():
    us = [U(*l.rstrip('\n').split('\t')) for l in open(W + '/units.tsv')]
    size = {}
    if os.path.exists(W + '/sizes.tsv'):
        size = {k: int(v) for k, v, *_ in (l.rstrip('\n').split('\t') for l in open(W + '/sizes.tsv')) if v.isdigit()}
    if os.path.exists(W + '/tree/needs'): NEEDS.update(open(W + '/tree/needs').read().split())
    return us, size


def sh(cmd, cwd):
    return subprocess.run(cmd, shell=True, cwd=cwd, env=ENV, capture_output=True, text=True, errors='replace')


def message(r):
    """A tool's first error, without what it quotes of the source"""
    ls = r.stderr.splitlines()
    l = next((x for x in ls if 'error:' in x), ls[-1] if ls else 'status %d' % r.returncode)
    return clean(l)


def clean(l):
    l = re.sub(r"'[^']*'|‘[^’]*’|\"[^\"]*\"", "'..'", l).replace(SRC + '/', '').replace(W + '/', '').replace('\t', ' ')
    return l[:160]


def text(u, to):
    """gcc -E's text of the unit into the file `to`: None, or why not"""
    if u.cmd.count(' -c -o ' + u.obj + ' ') != 1: return UNSENT
    r = sh(u.cmd.replace(' -c -o ' + u.obj + ' ', ' -E -o %s ' % shlex.quote(to)), tree(u))
    return message(r) if r.returncode else None


def compile_(u, inp, out, extra=''):
    """The unit's own command (inp None: its own source), then its objtool step: None, or why not"""
    if u.cmd.count(' -c -o ' + u.obj + ' ') != 1: return UNSENT
    c = u.cmd.replace(' -c -o ' + u.obj + ' ', '%s -c -o %s ' % (extra, shlex.quote(out)))
    if inp: c = c[:c.rindex(' ')] + ' -x cpp-output ' + shlex.quote(inp)
    r = sh(c, tree(u))
    if r.returncode: return 'gcc: ' + message(r)
    for p in filter(None, u.post.split(' ; ')):
        r = sh(p + ' ' + shlex.quote(out), tree(u))
        if r.returncode: return 'objtool: ' + message(r)
    return None


def rd(p):
    with open(p, 'rb') as f: return f.read()


def flat(p, to):
    """The preprocessed text p, its line markers left out and its lines one but for the pragmas', into the file `to`"""
    o, cur = [], []
    for l in rd(p).split(b'\n'):
        if re.match(rb'# \d', l): continue
        if re.match(rb'\s*#', l): o += [b' '.join(cur), l]; cur = []
        elif l.strip(): cur.append(l)
    with open(to, 'wb') as f: f.write(b'\n'.join(o + [b' '.join(cur)]) + b'\n')


def bare(p, d):
    """The object p without its debugging sections, made in the directory d"""
    t = d + '/bare.o'
    r = subprocess.run(['strip', '-g', '-o', t, p], capture_output=True, text=True)
    if r.returncode: raise RuntimeError('strip: ' + r.stderr[-200:])
    b = rd(t); os.remove(t)
    return b


def sections(p):
    """{section name, #k for its k-th of the name: its bytes' digest}; relocations are read out by name, not by the symbol's index"""
    r, n = {}, collections.Counter()
    out = subprocess.run(['readelf', '-SW', p], capture_output=True, text=True, check=True).stdout
    b = rd(p)
    for m in re.finditer(r'(?m)^  \[ *\d+\] (\S+) +(\S+) +[0-9a-f]+ ([0-9a-f]+) ([0-9a-f]+)', out):
        nm, ty, off, sz = m.group(1), m.group(2), int(m.group(3), 16), int(m.group(4), 16)
        n[nm] += 1
        r[nm if n[nm] == 1 else '%s#%d' % (nm, n[nm])] = str(sz) if ty == 'NOBITS' else sha(b[off:off + sz])
    return r


def unlike(a, b):
    x, y = sections(a), sections(b)
    d = [k for k in dict.fromkeys(list(x) + list(y)) if x.get(k) != y.get(k)]
    g = list(dict.fromkeys(re.sub(r'#\d+$', '', k) for k in d))
    return ' '.join(g[:8]) + (' and %d more' % (len(g) - 8) if len(g) > 8 else '') or 'order alone'


def original(u, d):
    """The original object's path: tree a's, or made in the directory d by the unit's own command"""
    p = A + '/' + u.obj
    if os.path.exists(p): return p, None
    p = d + '/orig.o'
    return p, compile_(u, None, p)


def judge(u, i, lines, d, orig=None):
    """(verdict, cause) of the print `lines` of the unit whose gcc -E text is `i`; `orig` another object to hold it to (a control)"""
    p, q = d + '/print.o', d + '/text.o'
    why = compile_(u, lines, p)
    if why: return 'cc-error', why
    if not orig:
        orig, why = original(u, d)
        if why: return 'no-text', 'the original: ' + why
    if rd(p) == rd(orig): return 'equal', '-'
    bo = bare(orig, d)
    if bare(p, d) == bo:
        a, b, f = d + '/a.o', d + '/b.o', d + '/flat.i'
        why = flat(lines, f) or compile_(u, f, a, FLAT) or flat(i, f) or compile_(u, f, b, FLAT)
        return 'equal-code', why or ('lines' if rd(a) == rd(b) else 'debug: ' + unlike(a, b))
    why = compile_(u, i, q)
    if why: return 'differs', 'text: ' + why
    return 'differs', ('text: ' if bare(q, d) == bare(p, d) else 'text too: ' if bare(q, d) != bo else '') + unlike(p, orig)


HOSTS = []


class Host:
    """A process of bin/repr-c reprint --units, which lives from unit to unit"""

    def __init__(self, k):
        self.k, self.p = '%d-%d' % (os.getpid(), k), None
        self.dir = '%s/w%s' % (W, self.k); HOSTS.append(self)
        os.makedirs(self.dir, exist_ok=True)

    def start(self):
        opts = ['--units', '--std', 'gnu11', '-o', self.dir]
        env = dict(os.environ, GOMEMLIMIT=os.environ.get('PU_GOMEMLIMIT', '1800MiB'), GOMAXPROCS=os.environ.get('PU_GOMAXPROCS', '2'))
        cmd = [ARBACE + '/bin/repr-c', 'reprint'] + opts
        if os.environ.get('PU_HOST_EXE'):
            env.pop('ARBACE_PATH', None)
            cmd = [os.environ['PU_HOST_EXE'], '-e', '(do (load-file "%s") nil)' % OVER_AE, '-m', 'arbace.repr.c.rtcheck', 'reprint', 'test/c/host'] + opts
        self.p = subprocess.Popen(cmd, cwd=ARBACE, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=open(self.dir + '.err', 'w'), start_new_session=True)

    def pid(self):
        """The reading process itself: the one of the session with the most memory"""
        best = (0, self.p.pid)
        for d in os.listdir('/proc'):
            if not d.isdigit(): continue
            try:
                if os.getsid(int(d)) != self.p.pid: continue
                m = re.search(r'VmRSS:\s+(\d+)', open('/proc/%s/status' % d).read())
                best = max(best, (int(m.group(1)) if m else 0, int(d)))
            except (OSError, ProcessLookupError): pass
        return best[1]

    def ask(self, line, secs):
        """(row, peak MiB), or (None, why)"""
        if self.p is None or self.p.poll() is not None: self.start()
        try:
            open('/proc/%d/clear_refs' % self.pid(), 'w').write('5')
        except OSError: pass
        try:
            self.p.stdin.write((line + '\n').encode()); self.p.stdin.flush()
        except OSError: pass
        want, end, buf = line.split('\t')[0], time.time() + secs, b''
        while True:
            left = end - time.time()
            if left <= 0: self.stop(); return None, 'too-slow'
            if not select.select([self.p.stdout], [], [], left)[0]: continue
            b = os.read(self.p.stdout.fileno(), 65536)
            if not b:
                st = self.p.wait(); self.p = None
                return None, 'the reading process ended with status %d' % st
            buf += b
            for l in buf.decode('utf-8', 'replace').split('\n')[:-1]:
                if l.startswith(want + '\t'):
                    m = re.search(r'VmHWM:\s+(\d+)', open('/proc/%d/status' % self.pid()).read())
                    return l.split('\t'), int(m.group(1)) // 1024 if m else 0

    def stop(self):
        if self.p and self.p.poll() is None:
            try: os.killpg(self.p.pid, 9)       # its own session, started above
            except ProcessLookupError: pass
            self.p.wait()
        self.p = None

    def close(self):
        self.stop()
        for f in os.listdir(self.dir): os.remove(self.dir + '/' + f)
        os.rmdir(self.dir)
        if os.path.exists(self.dir + '.err'): os.remove(self.dir + '.err')


def claim(u, what):
    """Whether this process takes the unit: two runs over one WORK share the units; the claim of a process that is gone is nobody's"""
    p = '%s/claims/%s.%s' % (W, sha(u.obj.encode()), what)
    try:
        with open(p) as f: q = f.read()
        if q != str(os.getpid()) and os.path.exists('/proc/' + q) and b'print_units' in rd('/proc/%s/cmdline' % q): return False
    except (OSError, ValueError): pass
    with open(p, 'w') as f: f.write(str(os.getpid()))
    return True


OVER = {'whole': {'c/target', 'repr/c/pp'},
        'order': ['c/target', 'repr/c/lex', 'repr/c/host', 'repr/c/pp', 'repr/c/tree', 'repr/c/parse', 'repr/c/convert', 'repr/c/print', 'repr/c/layout',
                  'repr/c', 'repr/c/results', 'repr/c/rtcheck']}


def forms(t):
    """Top-level forms, each from a line that begins with a parenthesis to the comments before the next"""
    r, cur = [], None
    for l in t.split('\n'):
        if l.startswith('('):
            if cur: r.append(cur)
            cur = [l]
        elif cur: cur.append(l)
    if cur: r.append(cur)
    for f in r:
        while len(f) > 1 and (f[-1].startswith(';') or not f[-1].strip()): f.pop()
    return ['\n'.join(f) for f in r]


def over():
    """WORK/over-PID.ae: what the checkout's repr/c changed since PU_BASE, the commit compiled into PU_HOST_EXE"""
    if not os.environ.get('PU_HOST_EXE'): return
    base = os.environ['PU_BASE']
    with open(OVER_AE, 'w') as o:
        for p in OVER['order']:
            path, ns = 'arbace/%s.ae' % p, 'arbace.' + p.replace('/', '.')
            new = open(ARBACE + '/' + path).read()
            old = subprocess.run(['git', '-C', ARBACE, 'show', base + ':' + path], capture_output=True, text=True).stdout
            if new == old: continue
            if p in OVER['whole'] or not old: o.write('(load-file "%s/%s")\n' % (ARBACE, path)); continue
            have = set(forms(old))
            o.write("(require '%s)\n(in-ns '%s)\n%s\n" % (ns, ns, '\n\n'.join(f for f in forms(new) if f not in have)))
        o.write("(in-ns 'user)\n")


def options(u, every=False):
    """The options the reader is given: for gcc -E's text those of C alone, for the source (every) the preprocessor's too"""
    t, o, i = shlex.split(u.cmd)[1:-1], [], 0
    while i < len(t):
        a = t[i]; i += 1
        if a == '-o': i += 1; continue
        if a == '-c' or a.startswith(('-Wp,', '-Werror', '-std=')): continue
        if every or a in ('-funsigned-char', '-fsigned-char'): o.append(a)
    return o


def rows_of(f):
    r = {}
    if os.path.exists(f):
        for l in open(f):
            if not l.startswith('#') and l.endswith('\n'): c = l[:-1].split('\t'); r[c[0], c[1]] = c
    return r


def sweep():
    """What a run that was killed left in WORK, away"""
    for f in os.listdir(W):
        m = re.fullmatch(r'w(\d+)-\d+(\.err)?|(?:over|links)-(\d+)(\.ae)?', f)
        if m and not os.path.exists('/proc/' + (m.group(1) or m.group(3))): subprocess.run(['rm', '-rf', W + '/' + f], check=True)


def pick(args):
    us, size = load()
    a, only, lo, hi, names = list(args), None, 0, 1 << 60, None
    fl = {'again': False, 'keep': False}
    while a:
        x = a.pop(0)
        if x == '--only': only = re.compile(a.pop(0))
        elif x == '--list': names = set(open(a.pop(0)).read().split('\n'))
        elif x == '--max-kb': hi = int(a.pop(0)) * 1000
        elif x == '--min-kb': lo = int(a.pop(0)) * 1000
        elif x in ('--again', '--keep'): fl[x[2:]] = True
        else: sys.exit('print-units: ' + x)
    us = [u for u in us if (not only or only.search(u.obj)) and (names is None or u.obj in names) and lo <= size.get(u.obj, 0) < hi]
    return sorted(us, key=lambda u: (size.get(u.obj, 0), u.obj)), fl


def one(u, host, keep, orig=None, change=None):
    """The unit's row: COLS"""
    d, n = host.dir, ident(u)
    if len(n) > 200: n = n[:180] + sha(n.encode())
    i, lines = '%s/%s.i' % (d, n), '%s/%s.i.lines.c' % (d, n)
    row = dict.fromkeys(COLS, '-'); row.update(kind=u.kind, unit=u.src if u.src.startswith('@') or u.src[:-2] == u.obj[:-2] else u.src + ' ' + u.obj)
    try:
        why = text(u, i)
        if why: row.update(verdict='no-text', cause=why); return row
        b = rd(i); row.update(text_bytes=str(len(b)), text_sha=sha(b)); del b
        r, peak = host.ask('\t'.join([n + '.i', d, n + '.i'] + options(u)), float(os.environ.get('PU_TIMEOUT', '1800')))
        if r is None: row.update(verdict='too-slow' if peak == 'too-slow' else 'read-error', cause=peak); return row
        row.update(full=r[2], read_s=r[5], peak_mib=str(peak))
        if r[1] != 'ok': row.update(verdict='refused' if r[1].startswith('refused') else 'read-error', cause=clean(r[1] + ': ' + ' '.join(r[6:]))); return row
        if r[3] != 'written': row.update(verdict='read-error', cause=clean(r[3] + ': ' + ' '.join(r[6:]))); return row
        if change: change(lines)
        row['print_sha'] = sha(rd(lines))
        t = time.time()
        v, c = judge(u, i, lines, d, orig)
        if r[2] != 'equal': c = 'the :full print differs; ' + c; v = 'differs'
        row.update(verdict=v, cause=c, cc_s='%.1f' % (time.time() - t))
        return row
    except Exception as e:
        row.update(verdict='read-error', cause='the driver: ' + clean(' '.join(str(e).split()))); return row
    finally:
        if not keep:
            for f in os.listdir(d): os.remove(d + '/' + f)


def source(u, host, keep):
    d, n = host.dir, ident(u)[-200:]
    row = dict.fromkeys(COLS, '-'); row.update(kind=u.kind, unit=u.src if u.src.startswith('@') or u.src[:-2] == u.obj[:-2] else u.src + ' ' + u.obj)
    f = u.cmd.split()[-1]
    b = rd(f if f.startswith('/') else tree(u) + '/' + f); row.update(text_bytes=str(len(b)), text_sha=sha(b))
    r, peak = host.ask('\t'.join([n, tree(u), f] + options(u, True)), float(os.environ.get('PU_TIMEOUT', '1800')))
    if r is None: row.update(verdict='too-slow' if peak == 'too-slow' else 'read-error', cause=peak)
    else:
        row.update(full=r[2], read_s=r[5], peak_mib=str(peak))
        row.update(zip(('verdict', 'cause'), ('equal', '-') if r[1:3] == ['ok', 'equal'] else ('refused' if r[1].startswith('refused') else 'read-error' if r[1] != 'ok' else 'differs',
                                                                                                 clean(r[1] + ': ' + ' '.join(r[6:])))))
    if not keep:
        for f in os.listdir(d): os.remove(d + '/' + f)
    return row


def run(args, what, to):
    us, fl = pick(args)
    have = rows_of(to)
    key = lambda u: (u.kind, u.src if u.src.startswith('@') or u.src[:-2] == u.obj[:-2] else u.src + ' ' + u.obj)
    todo = [u for u in us if fl['again'] or key(u) not in have]
    sweep(); over(); before = listing(A)
    if any(u.obj in NEEDS for u in todo): links()
    with open(to, 'a') as f: f.write('# read by Arbace %s\n' % commit())
    q, lock, t0, done = queue.Queue(), threading.Lock(), time.time(), [0]
    for u in todo: q.put(u)

    def worker(k):
        h = Host(k)
        try:
            while True:
                if time.time() - t0 > 60 * float(os.environ.get('PU_MINUTES', '1e9')): return
                try: u = q.get_nowait()
                except queue.Empty: return
                if (key(u) in rows_of(to) and not fl['again']) or not claim(u, what.__name__): continue
                r = what(u, h, fl['keep'])
                with lock:
                    with open(to, 'a') as f: f.write('\t'.join(r[c] for c in COLS) + '\n')
                    done[0] += 1
                    print('%d/%d %s %s: %s %s (%s B, read %s s, %s MiB, cc %s s)' % (done[0], len(todo), r['kind'], r['unit'], r['verdict'], r['cause'],
                                                                                   r['text_bytes'], r['read_s'], r['peak_mib'], r['cc_s']), flush=True)
        finally: h.close()
    ts = [threading.Thread(target=worker, args=(k,)) for k in range(int(os.environ.get('PU_JOBS', '1')))]
    for t in ts: t.start()
    for t in ts: t.join()
    s = time.time() - t0
    if os.path.exists(OVER_AE): os.remove(OVER_AE)
    if LINKS: shutil.rmtree(LINKS)
    print('print-units: %d of %d units in %.0f s, %.2f a minute' % (done[0], len(todo), s, done[0] * 60 / s if s else 0))
    have = rows_of(to)
    if listing(A) != before: print('print-units: FAIL: tree a is not as it was before this run: ' + A); return 1
    return 0 if all(key(u) in have and have[key(u)][2].startswith('equal') for u in us) else 1


def sizes():
    us, have = load()
    if os.path.exists(W + '/sizes.tsv'): open(W + '/sizes.tsv', 'w').writelines('%s\t%d\n' % x for x in have.items())
    with open(W + '/sizes.tsv', 'a') as f, cf.ThreadPoolExecutor(int(os.environ.get('PU_JOBS', '2'))) as p:
        def go(u):
            t = '%s/size-%s.i' % (W, sha(u.obj.encode()))
            why = text(u, t)
            n = why or str(os.path.getsize(t))
            if os.path.exists(t): os.remove(t)
            return u.obj, n
        for o, n in p.map(go, [u for u in us if u.obj not in have]): f.write('%s\t%s\n' % (o, n)); f.flush()
    us, have = load()
    lost = [u.obj for u in us if u.obj not in have]
    if lost:
        copy(); fresh(MADE); old = set(walk(COPY)[1])
        if make(W + '/make.log', W + '/make.err', '-j4', *lost): print('print-units sizes: Kbuild could not make all of %d units (WORK/make.err)' % len(lost))
        for f in walk(COPY)[1]:
            if f in old or f.endswith(('.o', '.cmd', '.d')) or os.path.lexists(A + '/' + f): continue
            os.makedirs(os.path.dirname(MADE + '/' + f), exist_ok=True); shutil.copy2(COPY + '/' + f, MADE + '/' + f)
        shutil.rmtree(COPY)
        open(W + '/tree/needs', 'w').writelines(o + '\n' for o in lost)
        us, have = load(); links()
        with open(W + '/sizes.tsv', 'a') as f:
            for u in us:
                if u.obj in lost and not text(u, W + '/size.i'): f.write('%s\t%d\n' % (u.obj, os.path.getsize(W + '/size.i')))
        shutil.rmtree(LINKS)
    if os.path.exists(W + '/size.i'): os.remove(W + '/size.i')
    us, have = load()
    v = sorted(have.values())
    print('print-units sizes: %d units, %d without a text; %d MB, a median of %.1f MB, the largest %.1f' % (len(us), len(us) - len(v), sum(v) // 10**6, v[len(v) // 2] / 1e6, v[-1] / 1e6))


def sample(n=60, big=10):
    us, size = load()
    r = []
    for k in 'vmlinux', 'module':
        s = sorted((u for u in us if u.kind == k), key=lambda u: (u.src, u.obj)); r += s[::len(s) // n][:n]
    rest = [u for u in sorted(us, key=lambda u: -size.get(u.obj, 0))[:big] if u not in r]
    open(W + '/sample', 'w').writelines(u.obj + '\n' for u in r + rest)
    print('print-units sample: %d and %d, %d MB of text' % (len(r), len(rest), sum(size.get(u.obj, 0) for u in r + rest) // 10**6))


def control():
    us, size = load()
    by = {u.obj: u for u in us}
    over()
    h, bad = Host(0), 0
    u, other = by['lib/bcd.o'], by['lib/list_sort.o']

    def change(p):
        t = open(p, encoding='latin-1').read()
        i = t.index(' * 10;')                   # K1's own change: one token, another number, in an exported function
        open(p, 'w', encoding='latin-1').write(t[:i] + ' * 11;' + t[i + 6:])
    for what, want, kw in (('its own print', 'equal', {}), ('one token of the print changed', 'differs', {'change': change}),
                           ("another unit's object", 'differs', {'orig': A + '/' + other.obj})):
        r = one(u, h, False, **kw)
        ok = r['verdict'].startswith('equal') if want == 'equal' else r['verdict'] == 'differs'
        bad += not ok
        print('print-units control: %s, %s: %s %s: %s' % (u.src, what, r['verdict'], r['cause'], 'as it must' if ok else 'FAIL'))
    n = m = 0                                   # the originals made here are Kbuild's own
    for u in us:
        if u.kind == 'module' and os.path.exists(A + '/' + u.obj):
            p = h.dir + '/made.o'; n += 1
            m += compile_(u, None, p) is None and rd(p) == rd(A + '/' + u.obj)
    h.close()
    print("print-units control: %d of the %d modules' units that Kbuild built, made here by the same command: equal byte for byte%s" % (m, n, '' if m == n and n else ': FAIL'))
    return 1 if bad or m != n or not n else 0


def faults():
    for f in 'results', 'source':
        g = collections.defaultdict(list)
        for r in rows_of('%s/%s.tsv' % (W, f)).values():
            if r[2] in E_ or (r[2] == 'equal-code' and r[3] != 'lines'): g[r[2], re.sub(r'\S*:\d+(:\d+)?:|\d+', '', r[3])].append(r)
        for (v, c), rs in sorted(g.items(), key=lambda x: -len(x[1])):
            print('%s\t%d\t%s\t%s\t%s' % (f, len(rs), v, c.strip(), ', '.join(r[1] for r in rs[:4]) + (' ...' if len(rs) > 4 else '')))


def commit():
    g = lambda *a: subprocess.run(['git', '-C', ARBACE, *a], capture_output=True, text=True, check=True).stdout.strip()
    return g('rev-parse', '--short=10', 'HEAD') + (' and changes not committed' if g('status', '--porcelain', 'arbace') else '')


def record(to):
    total = len(load()[0])
    for f, t in ('results', 'print-units'), ('source', 'print-source'):
        rs = rows_of('%s/%s.tsv' % (W, f)).values()
        if not rs: continue
        by = list(dict.fromkeys(l.split(' Arbace ')[1].strip() for l in open('%s/%s.tsv' % (W, f)) if l.startswith('# read by Arbace ')))
        n = collections.Counter((r[0], r[2]) for r in rs)
        with open('%s/%s.tsv' % (to, t), 'w') as o:
            o.write('# %d of the %d units, Arbace %s (bin/print-units %s): %s\n# %s\n' % (len(rs), total, ', '.join(by), 'run' if f == 'results' else 'source',
                    ', '.join('%s %s %d' % (*k, v) for k, v in sorted(n.items())), '\t'.join(COLS)))
            o.writelines('\t'.join(r) + '\n' for r in sorted(rs))
        print(open('%s/%s.tsv' % (to, t)).readline()[2:-1])


if __name__ == '__main__':
    os.makedirs(W + '/claims', exist_ok=True)
    signal.signal(signal.SIGTERM, lambda *_: (HOSTS and [h.stop() for h in HOSTS], os._exit(143)))
    c, a = (sys.argv[2:3] or [''])[0], sys.argv[3:]
    st = {'list': lst, 'sizes': sizes, 'sample': lambda *x: sample(*map(int, x)), 'run': lambda *x: run(x, one, W + '/results.tsv'),
          'source': lambda *x: run(x, source, W + '/source.tsv'), 'control': control, 'faults': faults, 'record': record}
    if c not in st: print(__doc__, file=sys.stderr); sys.exit(2)
    sys.exit(st[c](*a) or 0)
