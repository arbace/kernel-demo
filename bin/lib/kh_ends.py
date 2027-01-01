"""bin/run-kh ends [-r]: each function of a kernel's Rust that no start of it enters, and its end: held by the harness, entered by a program, c2r's own, or neither, and then why, and
what would enter it. Read from committed tables alone: results/kh/REF/functions.tsv (what `never -r` wrote), results/k4/BATCH.{net,devs,deep}.tsv (what each program enters; KH_BATCH,
alp-8), plan's places (harness/gen/places.tsv) and the list of the functions itself, KH_REF's WORK/entered.tsv or, without a scratch, the first two columns of ends.tsv as it stands.
-r writes results/kh/REF/ends.tsv. A function is in one row only; every one must be in one, or it fails."""
import collections, os, re
import kh_never

PROGRAMS = 'net', 'devs', 'deep'
ASM = re.compile(r'(fred_|noist_|xenpv_|xen_pv_|kernel_|user_)?exc_|sysvec_|__raw_callee_save_|spurious_interrupt')


def rows_of(p): return [l.rstrip('\n').split('\t') for l in open(p) if l[0] not in ';#' and l.strip()] if os.path.exists(p) else []


READ = {}         # harness/gen/read.tsv


def cause(state, judged, u, f, why, raw, here):
    """Why a function has no verdict that counts, in the words of the table's fifth column."""
    if state == 'void': return 'void: ' + ('a fault and a full memory' if 'arena full' in why and 'SIG' in why else 'the memory is full' if 'arena full' in why else 'a fault' if 'SIGSEGV' in why or 'SIGBUS' in why else 'no word kept')
    if state == 'DIFFERS': return 'differs, read by hand: ' + READ[u, f] if (u, f) in READ else 'differs'
    if state: return state
    if not judged: return 'its unit is not judged yet'
    if re.match(r'__raw_callee_save_|paravirt_ret0$|pv_native_|__static_call_return$', f): return 'no entry: assembler text in the C file, copied by the translator as it stands'
    if ASM.match(f): return 'no entry: called by assembler only, with its own registers'
    if raw.startswith('_R'): return 'no entry: a clean-up that the translator made'
    if here is None: return 'no entry'
    return "no entry: gcc's object has the function, the harness did not find it" if f in here else "no entry: no function in gcc's object, which has it in its callers"


def ends(never, since, state, by, judged, places, name, there):
    """[(unit, function, end, how, entered by, cause, class)], one for each of `never` and `since`."""
    out = []
    for u, raw in sorted(never | since):
        f = name(raw); s, r, b, why = state.get((u, f), ('', 0, 0, '')); e = by.get((u, f), []) or (['before'] if (u, raw) in since else [])
        held = s.startswith('held'); how = ('whole' if r >= b else 'thin' if 2 * r < b else 'half') if held or s == 'on lent memory' else '-'
        end = "c2r's own" if kh_never.OURS.match(f) else 'held and entered' if held and e else 'held' if held else 'entered' if e else 'held on lent memory' if s == 'on lent memory' else 'neither'
        c = cause(s, u in judged, u, f, why, raw, there(u)) if end == 'neither' else '-'
        p = next((x[0] for x in places if (x[1] == '-' or re.search(x[1], u)) and (x[2] == '-' or re.search(x[2], f))), 'program') if end == 'neither' else '-'
        out.append((u, f, end, how, ' '.join(e) or '-', c, p))
    return out


OLD = 'entered by a start, same code'
INLINED = "no entry: no function in gcc's object, which has it in its callers"


def users(R, text, name):
    """R with a word at each function that gcc's object has in its callers: whether every function of the unit that names it, through others of that kind too, is held or entered."""
    end, out, body = {x[:2]: x for x in R}, [], {}
    for x in R:
        u, f = x[:2]
        if x[5] == INLINED and text(u):
            if u not in body: body[u] = [(name(re.sub('^c2r_ra_', '', m[1])), m[0][m[0].index('{'):]) for m in re.finditer(r'^(?:pub )?(?:unsafe )?(?:extern "C" )?fn (\w+).*?^}', text(u), re.M | re.S)]
            way, seen, got = [f], {f}, []
            while way:
                g = way.pop()
                for n, b in body[u]:
                    if n in seen or not re.search(r'\b(c2r_ra_)?%s\b' % g, b): continue
                    seen.add(n); e = end.get((u, n))
                    if e and e[5] == INLINED: way.append(n)
                    else: got.append(not e or e[2] != 'neither')       # one without a row is entered by a start, or isn't the image's
            x = x[:5] + (x[5] + (', all of them held or entered' if got and all(got) else ', not all of them held or entered'),) + x[6:]
        out.append(x)
    return out


def main(K, write):
    if K.KREF == 'k0': raise SystemExit('kh ends: for a reference with an entered.tsv (KH_REF=alp)')
    READ.update({(x[0], x[1]): x[2] for x in rows_of(K.GEN + 'read.tsv')})
    k4, batch, out = os.path.dirname(os.path.dirname(K.RES)) + '/k4/', os.environ.get('KH_BATCH', 'alp-8'), K.RES + '/ends.tsv'
    name = lambda n: re.sub(r'\.(isra|constprop|part|cold|rust|c2r_weak)\b.*', '', K.base(n) or n)
    never, since, old = set(), set(), set()      # old: entered by a start of the kernel before, with the same object code (bin/run-kh code)
    code = {(x[0], x[1], x[2]): (x[3], x[4]) for x in rows_of(K.RES + '/code.tsv')}; same = lambda *x: code.get(x, ('', ''))[1].startswith('same')
    if os.path.exists(K.WORK + '/entered.tsv'):
        for u, f, e in rows_of(K.WORK + '/entered.tsv'): (never if e == '0' else since if e == '2' else old if e == '3' else set()).add((u, f))
    else:
        for x in rows_of(out): (old if x[2] == OLD else since if x[4] == 'before' else never).add((x[0], x[1]))
    if not never: raise SystemExit('kh ends: no list of the functions: neither WORK/entered.tsv nor a table')
    by = collections.defaultdict(list)
    for p in PROGRAMS:
        t = rows_of('%s%s.%s.tsv' % (k4, batch, p))
        if not t: raise SystemExit('kh ends: no table of the program %s for %s' % (p, batch))
        for x in t:
            if same(x[0], name(x[1]), 'program'): by[x[0], name(x[1])].append(p)       # a program entered another text's function: that says nothing here
    state = {(x[0], x[1]): (x[2], int(x[3]), int(x[4]), x[5]) for x in rows_of(K.RES + '/functions.tsv')}
    aside = {x for x in state if not same(*x, 'harness')}; state = {x: v for x, v in state.items() if x not in aside}       # judged on other code than this kernel's: no verdict
    judged = {x[0] for x in rows_of(K.RES + '/units.tsv')}
    was = {(x[0], x[1]): x[5] for x in rows_of(out)} if os.path.exists(out) else {}
    seen = {}
    def there(u):
        """The names of the functions in gcc's object of the unit; None where that kernel's build is not here."""
        if u not in seen:
            p = '%s/%s.o' % (K.REF, u.replace('__', '/'))
            seen[u] = {name(n) for _, _, l, n in K.nm(p) if l in 'tTwW'} if os.path.exists(p) else None
        return seen[u]
    here = lambda x: state.get((x[0], name(x[1])), ('',))[0].startswith('held'); never |= {x for x in old if here(x)}; old = {x for x in old if not here(x)}      # held too: that says more
    ni = {x for x in never | since if x[0] == 'kernel__sys_ni'}
    R = ends(never - ni, since - ni, state, by, judged, rows_of(K.REPO + '/harness/gen/places.tsv'), name, there)
    R = [x[:5] + (was.get(x[:2], x[5]) if x[5] == 'no entry' else x[5],) + x[6:] for x in R]       # without the build: what the table says
    def text(u, last={}):
        if u not in last: last.clear(); p = '%s/rs/%s.rs' % (K.WORK, u); last[u] = open(p).read() if os.path.exists(p) else ''
        return last[u]
    for u, f in sorted(old):
        k = [(*code[u, name(f), w], w) for w in ('start', 'boot') if same(u, name(f), w)]; R.append((u, name(f), OLD, '-', k[0][0], k[0][1], '-') if k else (u, name(f), OLD, '-', '-', '-', '-'))
    R = [x[:5] + ('judged on other code than this kernel has',) + x[6:] if x[2] == 'neither' and x[:2] in aside else x for x in sorted(R, key=lambda x: x[:2])]
    R = users(R, text, name); R = [x[:5] + (was.get(x[:2], x[5]) if x[5] == INLINED else x[5],) + x[6:] for x in R]
    kernel = {}         # a text's digest -> the first kernel that has it
    for k in os.environ.get('KH_KERNELS', 'alp-8 alp-9 alp-10 alp-11').split():
        for u, d in re.findall(r'"([-\w.]+)"\s*\{:rs "([-\w]+)"', open('%sbuild-%s.edn' % (k4, k)).read()) if os.path.exists('%sbuild-%s.edn' % (k4, k)) else (): kernel.setdefault((u, d[:12]), k)
    def rests(u, f, end):
        """What the end rests on: this kernel's own object, or an older kernel's test or start, the function's own code being the same (and that of all it calls in its unit, or not)."""
        of, v = next((code[u, f, w] for w in (('harness',) if end.startswith('held') else ('start', 'boot') if end == OLD else ('program',) if end == 'entered' else ()) if (u, f, w) in code), ('-', '-'))
        return '-' if v == '-' else 'this kernel' if v in ('same object', 'same text') and end.startswith('held') else '%s, %s' % (kernel.get((u, of), of), 'a callee changed' if v == 'same, a callee not' else 'same code')
    R = [x + (rests(x[0], x[1], x[2]),) for x in R]
    if len(R) != len({x[:2] for x in R}) or any(x[2] == 'neither' and x[5] == '-' for x in R): raise SystemExit('kh ends: a function twice, or one without an end')
    n = collections.Counter(x[2] for x in R); left = [x for x in R if x[2] == 'neither']; both = collections.Counter((x[5], x[6]) for x in left)
    print("kh ends %s: %d functions that no start enters: %d held, %d held and entered by a program, %d held on lent memory alone, %d entered by a program, %d by a start of an older kernel (both with the same object code), %d c2r's own, %d neither (and %d system calls that are not there)" % (
        K.KREF, len(R), n['held'], n['held and entered'], n['held on lent memory'], n['entered'], n[OLD], n["c2r's own"], len(left), len(ni)))
    print('  rests on: ' + '; '.join('%s %d' % x for x in collections.Counter(x[7] for x in R if x[7] != '-').most_common()))
    for i, w in (5, 'why'), (6, 'where'): print('  %s: ' % w + '; '.join('%s %d' % x for x in collections.Counter(x[i] for x in left).most_common()))
    if write:
        with open(out, 'w') as f:
            f.write(";; Every function of this kernel's Rust that no start of it enters, and its end (bin/run-kh ends): a unit, the function, its end, how much of gcc's object the harness entered (whole, half or\n"
                    ";; more, thin), the programs that enter it (before: one of an older list), and for `neither` why the harness has no verdict and where a boot would enter it (harness/gen/places.tsv);\n"
                    ";; last, what the end rests on: this kernel's own object, or an older kernel's test, start or program, with the same code (`a callee changed`: the function's own code is the same, that of a function it calls is not)\n")
            for x in R: f.write('\t'.join(x) + '\n')
    return 0
