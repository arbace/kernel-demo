"""bin/run-kh code [-r] [-l] [-p PAIRS] [-o OBJECTS] CACHE: what is known of a function from an older kernel, does it hold in the one under test? A start of alp-8, or a run of this harness on alp-10's text,
says nothing of a function that was translated again since. Compared are both objects' instructions, their relocations by name, and the contents of what they point to without a name
(constants, tables, texts), up to the next place that anything points to; not the line a panic would name, nor the numbers in c2r's own names, nor the tables beside the code (warnings,
exceptions, alternatives). The functions: all of KH_NEW (alp-11) that no boot of it enters (KH_NEWREC/boots/NAME/entered.tsv and KH_NEWREC/build-NAME.edn, default results/k4). What is known:
  start, program  a start or a program of KH_OLD (alp-8) enters it: WORK/entered.OLD.tsv (1, 2), and the programs' tables results/k4/OLD.{net,devs,deep}.tsv
  boot            a boot of KH_LAST (alp-10) enters it
  harness         it has a row in results/kh/REF/functions.tsv, judged on the text that units.tsv names (KH_JUDGED: another folder with the two, as they stood)
  -               nothing
CACHE: the ladder's objects, CACHE/*/UNIT.o with UNIT.o.by beside it; PAIRS/OLD/UNIT.o and PAIRS/NEW/UNIT.o: the two texts compiled alike, for a unit whose older object the cache has lost;
OBJECTS: a table of NEW's linked objects, unit and path, where the cache has more than one of a text.
-r writes results/kh/REF/code.tsv; -l (without CACHE by the table as it stands) the list that the other steps read, WORK/entered.tsv: a function's name, 1 entered by a boot of NEW, 3 by a start or boot of an older kernel with the same
code, 2 by a program with the same code, 0 else. Verdicts: `same object`, one text compiled with one set of options, as both kernels' records say; `same text`, one text, but no record says with which options (none did before 2026-12-30): every
object of it that the cache has holds one code of the function (so a CACHE with other builds' objects of that text, hardened and not, says `other` where one with that kernel's alone doesn't); `same`, the function and all it calls in the unit; `same, a callee not`: the callee has a row of its own; `other`;
`no object`; `no symbol`. `code control CACHE`: one text with other options, or with unknown ones and two codes, must not be the same; a byte turned in a function's code and in a constant it names must each be told, an untouched copy must not."""
import bisect, collections, hashlib, multiprocessing, os, re, struct, subprocess, sys

K = None


def name(n): return re.sub(r'\.(isra|constprop|part|cold|rust|c2r_weak)\b.*', '', K.base(n) or n)


def plain(n):
    """A name without what changes from one translation to the next: c2r's numbers, rustc's hashes."""
    return re.sub(r'(c2r_[a-z]+)_?\d*$', r'\1', re.sub(r'\bh?[0-9a-f]{16,}\b', 'X', re.sub(r'c2r_literal_\w+', 'X', K.base(n) or n)))


class Obj:
    def __init__(o,p):
        b=o.b=open(p,'rb').read(); sh,=struct.unpack_from('<Q',b,40); n,sx=struct.unpack_from('<HH',b,60)
        S=[struct.unpack_from('<IIQQQQIIQQ',b,sh+64*i) for i in range(n)]; z=lambda t,i: b[t+i:b.index(b'\0',t+i)].decode()
        o.S=S; o.secs=[z(S[sx][4],x[0]) for x in S]; o.sym=[]; o.rel=collections.defaultdict(dict)
        for x in S:
            if x[1]==2:
                for k in range(x[5]//24):
                    a,i,_,h,v,sz=struct.unpack_from('<IBBHQQ',b,x[4]+24*k); o.sym.append((z(S[x[6]][4],a),i&15,h,v,sz))
        for x in S:
            if x[1]==4:
                for k in range(x[5]//24):
                    r,i,a=struct.unpack_from('<QQq',b,x[4]+24*k); o.rel[x[7]][r]=(i&0xffffffff,i>>32,a)
        o.at=collections.defaultdict(list)
        for y in o.sym:
            if y[1] in (1,2) and y[2]<0xff00 and y[2] and y[4]: o.at[y[2]].append((y[3],y[3]+y[4],y[0],y[1]))
        for v in o.at.values(): v.sort()
        o.end={}; o.insns(p); o.marks=collections.defaultdict(set)
        for sec,R in o.rel.items():
            for r,(t,i,a) in R.items():
                h,v=o.to(sec,r)
                if h: o.marks[h].add(v)
        o.marks={k:sorted(v|{o.S[k][5]}|{x for y in o.at[k] for x in y[:2]}) for k,v in o.marks.items()}; o.memo={}
    def insns(o,p):
        """each function's lines, and each relocation's distance to its instruction's end"""
        o.F={}; cur=None; sec=None; last=None
        for l in subprocess.run(['objdump','-dr','-w','--no-show-raw-insn',p],capture_output=True,text=True).stdout.splitlines():
            if l.startswith('Disassembly'): sec=o.secs.index(l.split()[-1][:-1]); last=None; continue
            m=re.match(r'([0-9a-f]+) <(.+)>:$',l)
            if m: cur=o.F.setdefault(name(m[2]),[]) if not m[2].startswith('.L') else cur; continue
            m=re.match(r'\s*([0-9a-f]+):\s*(.*)',l)
            if not m or cur is None: continue
            at=int(m[1],16)
            if last:
                for r in last: o.end[sec,r]=at
            x,*rs=re.split(r'\t(?=[0-9a-f]+: R_X86)',m[2]); last=[int(r.split(':')[0],16) for r in rs]; cur.append((sec,x,last))
        if last:
            for r in last: o.end[sec,r]=r+4
    def to(o,sec,r):
        """(section, place) that a relocation points to, or (0, 0) for another object's name"""
        t,i,a=o.rel[sec][r]; n,k,h,v,z=o.sym[i]
        if not h or h>=0xff00: return 0,0
        if t in (2,4,9,41,42): a+=(o.end.get((sec,r),r+4)-r)
        return h,v+a
    def what(o,sec,r,seen,deep):
        t,i,a=o.rel[sec][r]; n,k,h,v,z=o.sym[i]; H,V=o.to(sec,r)
        if not H: return '%d %s%+d'%(t,plain(n),a)
        return '%d '%t+o.place(H,V,seen,deep)
    def place(o,H,V,seen,deep):
        L=o.at[H]; j=bisect.bisect_right(L,(V,1<<62,'',9))-1
        if j>=0 and L[j][0]<=V<L[j][1]:
            y=L[j]; s='%s+%x'%(plain(y[2]),V-y[0])
            if y[3]==2: return s+(' '+o.fun(name(y[2]),seen,deep) if deep else '')
            if not (o.S[H][2]&1 or o.S[H][1]==8): return 'here+%x '%(V-y[0])+o.content(H,y[0],y[1],seen,deep)
            return s       # a variable that is written: by its name
        if o.S[H][2]&4: return 'text %s'%o.secs[H]+'+%x'%V
        m=o.marks.get(H,[o.S[H][5]]); j=bisect.bisect_right(m,V); e=m[j] if j<len(m) else o.S[H][5]
        return 'here '+o.content(H,V,e,seen,deep)
    def content(o,H,a,e,seen,deep):
        if o.S[H][1]==8: return 'zero%d'%(e-a)
        if (H,a) in seen: return 'again'
        seen=seen|{(H,a)}; f=o.S[H][4]; d=bytearray(o.b[f+a:f+e]); R=[]
        for r in sorted(x for x in o.rel.get(H,{}) if a<=x<e):
            R.append('%x %s'%(r-a,o.what(H,r,seen,deep)))
            h,v=o.to(H,r); n=int.from_bytes(d[r-a+8:r-a+16],'little')          # a place in the Rust's text (core's Location: file, length, line, column) that a panic would name: its line is no code
            if h and 3<n<200 and r-a+24<=len(d) and o.b[o.S[h][4]+v:][:n].endswith(b'.rs'): d[r-a+16:r-a+24]=bytes(8)
        if not R:
            d=bytes_strip(d)
        return hashlib.sha256(d+b'|'+'\n'.join(R).encode()).hexdigest()
    def fun(o,f,seen,deep):
        if f in seen: return 'again'
        if f not in o.F: return 'none'
        if (f,deep) in o.memo and len(seen)<1: return o.memo[f,deep]
        out=[]
        for sec,x,rs in o.F[f]:
            x=re.sub(r'\b[0-9a-f]+ <([^>+]+)(\+0x[0-9a-f]+)?>',lambda q:'<%s%s>'%('.' if name(q[1])==f else plain(q[1])+(o.fun(name(q[1]),seen|{f},deep) if deep and not rs else ''),q[2] or ''),x)
            if re.match(r'(nop|xchg +%ax,%ax|cs nop|data16)',x) and not rs: continue
            out.append(re.sub(r'\s+#.*','',x)+''.join(' '+o.what(sec,r,seen|{f},deep) for r in rs))
        if hasattr(o,'keep'): o.keep[f,deep]=out
        h=hashlib.sha256('\n'.join(out).encode()).hexdigest()
        if len(seen)<1: o.memo[f,deep]=h
        return h
def bytes_strip(d): return bytes(d).rstrip(b'\0')      # the filling up to the next place
RANK = 'same', 'same, a callee not', 'other', 'no symbol'
TEXT = 'same text'


def unit(a):
    """The verdicts of a unit's functions. The cache may hold several objects of the older text (compiled with other options since): where one of them has the new object's code of a function,
    its text gives that code, and the function is the same."""
    key, olds, q, fs = a; r = {}; sys.setrecursionlimit(20000); Y, no = Obj(q), frozenset()
    for p in olds:
        X = Obj(p)
        for f in fs:
            if r.get(f) == 'same': continue
            v = 'no symbol' if f not in X.F or f not in Y.F else 'same' if X.fun(f, no, True) == Y.fun(f, no, True) else 'same, a callee not' if X.fun(f, no, False) == Y.fun(f, no, False) else 'other'
            if f not in r or RANK.index(v) < RANK.index(r[f]): r[f] = v
        if all(v == 'same' for v in r.values()): break
    return key, r


def one_text(a):
    """The verdicts of a unit's functions whose text is one in both kernels, where nothing says that the options are: `same text` where all objects PS of it have one code, else the worst of what any of them is to the first."""
    key, ps, fs = a; r = {}; sys.setrecursionlimit(20000); Y, no = Obj(ps[0]), frozenset(); X = [Obj(p) for p in ps[1:]]
    for f in fs:
        v = ['no symbol' if f not in x.F or f not in Y.F else 'same' if x.fun(f, no, True) == Y.fun(f, no, True) else 'same, a callee not' if x.fun(f, no, False) == Y.fun(f, no, False) else 'other' for x in X or [Y]]
        w = max(v, key=RANK.index); r[f] = TEXT if w == 'same' else w
    return key, r


def ran(a): return (one_text if len(a) == 3 else unit)(a)


def alike(u, old, new, by, text):
    """How the text a unit U had in an older kernel (OLD: its digest or a judged one's beginning, its shim or None, its options or None) stands to the new kernel's: `same object`; the objects to be
    held together, where the text is one and no record says that the options are, or aren't; None: two texts, or one with other options."""
    if not new[0].startswith(old[0]) or old[1] not in (None, new[1]): return None
    if old[2] and new[2]: return 'same object' if old[2] == new[2] else None
    return list(by.get((u,) + new[:2], ())) + [p for p in (text.get((u, old[0]), ()) if old[1] is None else ()) if p not in by.get((u,) + new[:2], ())]


def record(n, where=None): return {m[0]: (m[1], m[2], m[3] or None) for m in re.findall(r'"([-\w.]+)"\s*\{:rs "([-\w]+)" :shim "([-\w]+)"(?:[^{}]*? :options "([0-9a-f]+)")?', open('%s/build-%s.edn' % (where or K.REPO + '/results/k4', n)).read())}


def objects(cache):
    """{(unit, text, shim), and with the options too where the object's record says them: the objects compiled of them}, without those that are the same file again."""
    by, had = collections.defaultdict(list), set()
    for d in os.scandir(cache):
        for f in os.scandir(d.path) if d.is_dir() else ():
            if f.name.endswith('.o.by'):
                t = dict(l.split('\t', 1) for l in open(f.path).read().split('\n') if '\t' in l); k = f.name[:-5], t.get('rs'), t.get('shim')
                for k in (k, k + (t['options'],)) if t.get('options') else (k,):
                    if (k, t.get('object')) not in had: had.add((k, t.get('object'))); by[k].append(f.path[:-3])
    return by


def control(cache, new):
    by, B, n = objects(cache), record(new), collections.Counter(); T, no = K.WORK + '/code-control.o', frozenset()
    for u in sorted(u for u in B if (u,) + B[u][:2] in by)[3::45]:
        o = Obj(by[(u,) + B[u][:2]][0])
        def told(f, at):
            d = bytearray(o.b); d[at] ^= 1; open(T, 'wb').write(d); return Obj(T).fun(f, no, False) != o.fun(f, no, False)
        open(T, 'wb').write(o.b); q = Obj(T); n['untouched', all(q.fun(f, no, True) == o.fun(f, no, True) for f in o.F)] += 1; done = set()
        for f in sorted(o.F)[::7]:
            for sec, x, rs in o.F[f]:
                m = re.search(r'\$0x([0-9a-f]+),', x)
                if m and not rs and 'code' not in done and 0x100 <= int(m[1], 16) < 0x7f000000:
                    y = next((y for y in o.at[sec] if name(y[2]) == f), None); i = o.b.find(int(m[1], 16).to_bytes(4, 'little'), o.S[sec][4] + y[0], o.S[sec][4] + y[1]) if y else -1
                    if i > 0: n['code', told(f, i)] += 1; done.add('code')
                for r in rs:
                    H, V = o.to(sec, r)
                    if H and o.S[H][1] != 8 and not o.S[H][2] & 5 and 'const' not in done and V < o.S[H][5] and o.b[o.S[H][4] + V]: n['a constant', told(f, o.S[H][4] + V)] += 1; done.add('const')
    os.path.exists(T) and os.remove(T)
    # the rule itself: one text, with one set of options, another, or none said
    t, by1, tx = ('a' * 64, '-'), {('u', 'a' * 64, '-'): ['p', 'q']}, {('u', 'a' * 12): ['p', 'q', 'r']}
    for what, old, new, want in (('one text, one set of options', t + ('1',), t + ('1',), 'same object'), ('one text, other options', t + ('1',), t + ('2',), None), ('one text, options unsaid', t + (None,), t + ('2',), ['p', 'q']),
                                 ('a judged text', ('a' * 12, None, None), t + ('2',), ['p', 'q', 'r']), ('another shim', ('a' * 64, 'b', '1'), t + ('1',), None), ('another text', ('b' * 64, '-', '1'), t + ('1',), None)):
        if alike('u', old, new, by1, tx) != want: print('kh code control: %s: not told' % what); n['rule', False] += 1
    two = next(((u, ps) for u in sorted(B) if len(ps := by.get((u,) + B[u][:2], ())) > 1 and any(x != 'same text' for x in one_text((u, ps[:2], sorted(set(Obj(ps[0]).F))))[1].values())), None)
    if two: r = one_text((two[0], [two[1][0]] * 2, sorted(Obj(two[1][0]).F)))[1]; n['rule', set(r.values()) == {TEXT}] += 1; print('kh code control: %s: one text, two codes, told' % two[0])
    else: print('kh code control: no text with two codes in this cache: that is not asked')
    bad = sum(v for k, v in n.items() if not k[1])
    print('kh code control: %d objects untouched, equal; %d of %d bytes turned in code told, %d of %d in constants%s' % (
        n['untouched', True], n['code', True], n['code', True] + n['code', False], n['a constant', True], n['a constant', True] + n['a constant', False], ': FAIL' if bad else ''))
    return 1 if bad or not n['code', True] or not n['a constant', True] else 0


def table(p, skip=()): return [x for x in (l.rstrip('\n').split('\t') for l in open(p) if l[0] != ';') if x[0] not in skip]


def listed(names, out):
    """WORK/entered.tsv, by the verdicts."""
    good = collections.defaultdict(set); of = {x[:2] for x in out}
    if of != {(u, name(f)) for u, f, _ in names} - {(u, name(f)) for u, f, g in names if g}: raise SystemExit('kh code: the table is of another kernel')
    for (u, f, w, _), v in out.items():
        if v.startswith('same'): good[u, f].add(w)
    with open(K.WORK + '/entered.tsv.new', 'w') as f:
        for u, g, on in names: w = good[u, name(g)]; f.write('%s\t%s\t%s\n' % (u, g, '1' if on else '3' if w & {'start', 'boot'} else '2' if 'program' in w else '0'))
    os.rename(K.WORK + '/entered.tsv.new', K.WORK + '/entered.tsv')
    return 0


def main(k, args):
    global K
    K = k; e = os.environ.get; old, last, new = e('KH_OLD', 'alp-8'), e('KH_LAST', 'alp-10'), e('KH_NEW', 'alp-11'); k4 = K.REPO + '/results/k4'; rec = e('KH_NEWREC', k4); at = e('KH_JUDGED', K.RES)
    write, lists = '-r' in args, '-l' in args; args = [a for a in args if a not in ('-r', '-l')]; pairs = None
    if args[:1] == ['control']: return control(args[1], last)
    objs = None
    if args[:1] == ['-p']: pairs, args = args[1], args[2:]
    if args[:1] == ['-o']: objs, args = args[1], args[2:]
    was = '%s/entered.%s.tsv' % (K.WORK, old)
    if len(args) != 1 and (args or not lists) or not os.path.exists(was): raise SystemExit(__doc__)
    names, boot = [(x[0], x[1], 'entered' in x[4:]) for x in table('%s/boots/%s/entered.tsv' % (rec, new), ('unit',)) if x[2] == 'rust'], collections.defaultdict(bool)
    for u, f, g in names: boot[u, name(f)] |= g
    if not args: return listed(names, {tuple(x[:4]): x[4] for x in table(K.RES + '/code.tsv')})
    ask = collections.defaultdict(set)      # (unit, function) -> what is known of it
    for u, f, g in table(was):
        if g in '12': ask[u, name(f)].add('start' if g == '1' else 'program')
    for p in 'net', 'devs', 'deep':
        for x in table('%s/%s.%s.tsv' % (k4, old, p)): ask[x[0], name(x[1])].add('program')
    for x in table('%s/boots/%s/entered.tsv' % (k4, last), ('unit',)):
        if x[2] == 'rust' and 'entered' in x[4:]: ask[x[0], name(x[1])].add('boot')
    judged = {x[0]: x[-1] for x in table(at + '/units.tsv')}; on = {}
    for x in table(at + '/functions.tsv'): ask[x[0], x[1]].add('harness'); on[x[0], x[1]] = x[6] if len(x) > 6 else judged[x[0]][:12]
    A, L, B, by = record(old), record(last), record(new, rec), objects(args[0]); text, want, J, out = collections.defaultdict(list), collections.defaultdict(list), [], {}
    for k, p in by.items():
        if len(k) == 3: text[k[0], (k[1] or '')[:12]] += p
    made = lambda u, r: by.get((u,) + (r if r[2] else r[:2]), [])       # (with its options known, that object and no other)
    linked = {x[0]: x[1] for x in table(objs)} if objs else {}
    for (u, f), g in boot.items():
        if g: continue
        if not ask.get((u, f)): out[u, f, '-', '-'] = 'nothing known'
        for w in ask.get((u, f), ()): want[u, w, on[u, f] if w == 'harness' else None].append(f)
    for (u, w, dig), fs in want.items():
        if u not in B: raise SystemExit('kh code: no record of ' + u)
        r = (dig, None, None) if w == 'harness' else (L if w == 'boot' else A).get(u, ('?', None, None)); of = dig if w == 'harness' else last if w == 'boot' else old
        a = made(u, r) if r[1] else text.get((u, r[0])); b = linked.get(u) or (made(u, B[u]) or [None])[0]; two = ['%s/%s/%s.o' % (pairs, n, u) for n in (of, new)]
        one = alike(u, r, B[u], by, text)
        if one == 'same object': v = one
        elif one: J.append(((u, w, of), [b] * bool(b) + [p for p in one if p != b], fs)); continue
        elif a and b: J.append(((u, w, of), a, b, fs)); continue
        elif pairs and all(map(os.path.exists, two)): J.append(((u, w, of), two[:1], two[1], fs)); continue
        else: v = 'no object'
        for f in fs: out[u, f, w, of] = v
    with multiprocessing.get_context('fork').Pool(int(e('KH_JOBS', '6'))) as P:
        for (u, w, of), r in P.imap_unordered(ran, J): out.update({(u, f, w, of): v for f, v in r.items()})
    n = collections.Counter((w, v) for (_, _, w, _), v in out.items()); own = len({x[:2] for x in out})
    print('kh code: %d functions of %s that none of its boots enters; known of them:' % (own, new))
    for w in 'start', 'program', 'boot', 'harness', '-': print('  %s: %s' % (w, ', '.join('%d %s' % (c, v) for (x, v), c in n.most_common() if x == w) or 'none'))
    if write:
        with open(K.RES + '/code.tsv', 'w') as f:
            f.write(";; What older kernels say of %s's functions that none of its own boots enters, and whether their object code is the same there (bin/run-kh code): unit, function, what is known, of which kernel or\n;; text judged (its digest's beginning), verdict\n" % new)
            for x in sorted(out): f.write('\t'.join(x + (out[x],)) + '\n')
    return listed(names, out) if lists else 0
