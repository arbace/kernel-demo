"""bin/print-bulk's work: the plan, the runs, the table (its header says what each is)."""
import argparse, collections, json, os, re, shutil, subprocess, sys, tarfile, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ladder
REPO, REF, CACHE = ladder.REPO, ladder.REF, ladder.CACHE
OUT = '%s/bulk-%s' % (ladder.L, ladder.WHICH)
LOTS = OUT + '/lots'
TIERS = 'a boot enters it', 'no boot enters it', 'a driver that a boot enters', 'a driver'


def say(s): print('print-bulk: ' + s, flush=True)
TEXT = 'source'        # bin/ladder batch's text without --accepted
CRATE = False         # --crate: prints with the forms of the shared crate (bin/ladder --crate), which are prints of their own


def rows(f): return [l.rstrip('\n').split('\t') for l in open(f, encoding='utf-8') if l[0] not in ';#']


def put(f, head, ls):
    n = '%s.%d.new' % (f, os.getpid())      # (several runs, each of lots of its own, write the one table)
    with open(n, 'w') as o: o.write(';; ' + head + '\n'); o.writelines('\t'.join(map(str, l)) + '\n' for l in ls)
    os.replace(n, f)


def source(i):
    """Unit I's source as ref/reach-R.tsv names it."""
    return re.sub(r'\.o$', '.c', ladder.tus()[i][2])


def ordered(a):
    """plan --order FILE: lot, unit, its kind a line, taken as it stands, for a reference that has no ref/reach-R.tsv or a print with an order of its own."""
    ls = [(int(r[0]), r[1], r[2] if len(r) > 2 else '-') for r in rows(a.order)]; ids = [i for _, i, _ in ls]
    if bad := [i for i in ids if i not in ladder.tus()] + [i for i, n in collections.Counter(ids).items() if n > 1]: raise SystemExit('print-bulk: --order: not a unit of %s, or named twice: %s' % (ladder.WHICH, ' '.join(bad[:8])))
    have = whole(a)
    if both := sorted(have & set(ids)): raise SystemExit('print-bulk: --order: whole already: ' + ' '.join(both[:8]))
    listed(ids, sorted(ls, key=lambda x: x[0]), a)
    rest = [i for i in ladder.tus() if i not in ids and i not in have]
    say('%d units in %d lots, by %s; %d left out as whole; %d in neither%s' % (len(ids), len({x[0] for x in ls}), os.path.basename(a.order), len(have), len(rest), ': ' + ' '.join(rest[:8]) if rest else ''))
    return 0


def whole(a): return {r[0] for n in a.have for r in rows('%s/results/k4/%s.tsv' % (REPO, n)) if r[1] == 'boots' and r[2].endswith(', 0 in C')}


def listed(ids, ls, a):
    os.makedirs(OUT, exist_ok=True)
    put(OUT + '/plan.tsv', 'bin/print-bulk plan, reference %s, without the units that are whole in %s: lot, unit, its kind' % (ladder.WHICH, ', '.join(a.have) or 'none'), ls)
    os.makedirs(ladder.RUN, exist_ok=True)
    try: text = ladder.texts(ids)
    finally: shutil.rmtree(ladder.RUN, ignore_errors=True)
    put(OUT + '/objects.tsv', "a unit, gcc's object of its text (the reference's build, objtool's work in it), the text's SHA-256 (gcc -E by the unit's own command), the object's SHA-256",
        [(i, os.path.join(REF, ladder.tus()[i][2]), text[i], ladder.k3.sha(os.path.join(REF, ladder.tus()[i][2]))) for i in ids])


def plan(a):
    if a.order: return ordered(a)
    reach = {r[0]: int(r[-1]) for r in rows('%s/ref/reach-%s.tsv' % (REPO, ladder.WHICH)) if r[-1].isdigit()}
    have = whole(a)
    todo, away = [], []
    for i in ladder.tus():
        s = source(i)
        if s not in reach: away.append(i)
        if i not in have: todo.append((2 * s.startswith(('drivers/', 'sound/')) + (reach.get(s, 0) == 0), i))
    size = {i: os.path.getsize(os.path.join(REF, ladder.tus()[i][2])) for _, i in todo}
    # (a tier's units of all sizes in each of its lots, so that lots take alike long; the small ones first in a lot)
    todo.sort(key=lambda x: (x[0], size[x[1]], x[1]))
    order = []
    for t in range(4):
        u = [i for k, i in todo if k == t]; n = max(1, round(len(u) / a.lot))
        order += [(t, u[k::n]) for k in range(n) if u]
    ids = [i for _, u in order for i in u]
    listed(ids, [(k + 1, i, TIERS[t]) for k, (t, u) in enumerate(order) for i in u], a)
    n = collections.Counter(TIERS[t] for t, u in order for _ in u)
    say('%d units in %d lots (%s); %d left out as whole' % (len(ids), len(order), ', '.join('%s: %d' % (x, n[x]) for x in TIERS), len(have)))
    if away: say('%d units are not in ref/reach-%s.tsv, taken as not entered: %s' % (len(away), ladder.WHICH, ' '.join(away[:8])))
    return 0


def prints():
    """{(unit, text): [print.json with its folder, the newest last]}"""
    r = collections.defaultdict(list)
    for k in os.listdir(CACHE + '/print') if os.path.isdir(CACHE + '/print') else ():
        if '.' in k: continue      # (another run is about to put it there)
        try: m = json.load(open('%s/print/%s/print.json' % (CACHE, k)))
        except OSError: continue
        if CRATE and m['status'] == 'ok' and ladder.SC.missing(m['unit'], ladder.pdir(k)): continue      # (made without the forms the shared crate is made of: none for it)
        r[m['unit'], m['text']].append(dict(m, dir=ladder.pdir(k), key=k))
    for f in sorted(os.listdir(LOTS)) if os.path.isdir(LOTS) else ():      # (those of a packed lot, whose texts are in its archive)
        if f.endswith('.json'):
            for m in json.load(open(LOTS + '/' + f)): r[m['unit'], m['text']].append(m)
    for x in r.values(): x.sort(key=lambda m: m['at'])
    return r


def rs_of(m): return m.get('rs') if 'dir' not in m else ladder.k3.sha('%s/%s.rs' % (m['dir'], m['unit'])) if m['status'] == 'ok' else '-'


def heads():
    """{lot: Arbace's commits that it was printed by, the newest last} (OUT/heads.tsv)"""
    r = collections.defaultdict(list)
    for x in rows(OUT + '/heads.tsv') if os.path.exists(OUT + '/heads.tsv') else (): r[int(x[0])].append(x[1])
    return r


def printed_by(lot, at):
    if at not in heads()[lot]:
        with open(OUT + '/heads.tsv', 'a') as o: o.write('%d\t%s\n' % (lot, at))


WORDS = {}


def told(i, a):
    """What this run tells c2r of unit I beside its text (ladder.print_words): a print, or a word that a unit has none, counts for this run only where it was told the same."""
    if i not in WORDS: WORDS[i] = ladder.print_words(i, argparse.Namespace(accepted=a.accepted, text='gcc' if a.accepted else TEXT))
    return WORDS[i]


def same(m, i, a):
    # (a print of before its record said it: by its key, which has these words and Arbace's executable in it)
    if m.get('words'): return m['words'] == told(i, a)
    return m.get('key') == ladder.print_key(m['text'], i, argparse.Namespace(accepted=a.accepted, text='gcc' if a.accepted else TEXT))


def noted(f, at, a):
    """{unit: its line} of OUT/F, tried.tsv or slow.tsv, by the commit AT told what this run tells"""
    return {r[0]: r for r in rows(OUT + '/' + f) if len(r) > 3 and r[2] == at and r[3] == told(r[0], a)} if os.path.exists(OUT + '/' + f) else {}


def pick(ms, hs, i=None, a=None):
    """Of a unit's prints the one by the newest of its lot's heads HS, and of those the last; with A only those that were told what this run tells."""
    return max((m for m in ms if m['c2r'] in hs and (a is None or same(m, i, a))), key=lambda m: (hs.index(m['c2r']), m['at']), default=None)


def table(a=None):
    """OUT/table.tsv; with A, a run's, by the prints alone that were told what the run tells."""
    hs, have, ls, by = heads(), prints(), [], collections.defaultdict(collections.Counter)
    sums = {r[0]: r[2:] for r in rows(OUT + '/objects.tsv')}
    tried = {r[0]: r[1] for r in rows(OUT + '/tried.tsv') if len(r) > 2} if os.path.exists(OUT + '/tried.tsv') else {}
    checked = {int(f[:-8]): {(r[0], r[4]): r[2] for r in rows(LOTS + '/' + f)} for f in (os.listdir(LOTS) if os.path.isdir(LOTS) else ()) if f.endswith('.obj.tsv')}
    for lot, i, kind in rows(OUT + '/plan.tsv'):
        m = pick(have.get((i, sums[i][0]), ()), hs[int(lot)], i, a)
        if not m:
            word = 'no row' if i in tried else '-'; ls.append((lot, i, word, 0, 0, tried.get(i, '-'), '-', '-', '-', '-', *sums[i])); by[int(lot)][word] += 1; continue
        word = ('whole' if not m['c'] else 'part') if m['status'] == 'ok' else 'refused'
        few = 'a run-time size check' in checked.get(int(lot), {}).get((i, rs_of(m)), '')         # (its object's word: bin/ladder's, plan/checks-less.tsv)
        if few and word == 'whole': word = 'part'
        why = ', '.join('%s %d' % x for x in sorted(m['why'].items(), key=lambda x: (-x[1], x[0]))) or m['message'].replace('\t', ' ') or ('-' if m['status'] == 'ok' else m['status'])
        if few: why = (why + ', ' if why != '-' else '') + 'a run-time size check fewer than gcc\'s'
        ls.append((lot, i, word, m['functions'], m['c'], why, '-' if m.get('lost') is None else m['lost'], m.get('unkept') or '-', m['c2r'][:10], rs_of(m), *sums[i]))
        by[int(lot)][word] += 1
    put(OUT + '/table.tsv', "bin/print-bulk table: lot, unit, whole | part | refused | no row | - (not yet), functions, those in C, why (c2r's classes, or how the process ended), sizes lost (before a later change of c2r: can be too low), options not in it, c2r, the Rust's SHA-256, the text's, gcc's object's", ls)
    for k, n in sorted(by.items()): say('lot %d: %s' % (k, ', '.join('%d %s' % (n[w], w if w != '-' else 'not yet') for w in ('whole', 'part', 'refused', 'no row', '-') if n[w])))
    n = sum(by.values(), collections.Counter()); say('all: ' + ', '.join('%d %s' % (n[w], w if w != '-' else 'not yet') for w in ('whole', 'part', 'refused', 'no row', '-') if n[w]))
    return 0


def run(a):
    at = ladder.k3.c2r_at()
    if len(a.head) < 10 or not at.startswith(a.head) or '+' in at: raise SystemExit("print-bulk: ARBACE stands at %s, not at %s without changes: nothing printed" % (at[:28], a.head))
    lo, _, hi = a.lots.partition('-'); lo = int(lo or 1); hi = int(hi or (lo if '-' not in a.lots and a.lots else 10 ** 6))
    lots = collections.defaultdict(list)
    for lot, i, _ in rows(OUT + '/plan.tsv'): lots[int(lot)].append(i)
    text = {r[0]: r[2] for r in rows(OUT + '/objects.tsv')}
    for lot in [k for k in sorted(lots) if lo <= k <= hi]:
        if at not in heads()[lot] and heads()[lot] and not a.anew: raise SystemExit('print-bulk: lot %d is printed by %s; --anew prints it again by %s' % (lot, ' '.join(h[:10] for h in heads()[lot]), at[:10]))
        printed_by(lot, at); have = prints(); t0 = time.time()
        tried = noted('tried.tsv', at, a)
        slow = noted('slow.tsv', at, a)
        todo = [i for i in lots[lot] if i not in tried and (i in slow if a.slow else not a.once or i not in slow) and not pick(have.get((i, text[i]), ()), [at], i, a)]
        say('lot %d: %d units, %d to print' % (lot, len(lots[lot]), len(todo)))
        per = a.chunk * a.prints; n = -(-len(todo) // per)      # (with several at once each call gets units of all sizes)
        work = [todo[k::n] for k in range(n)] if a.threads * a.prints > 1 else [todo[k:k + per] for k in range(0, len(todo), per)]
        while work:
            c = work.pop(0)
            if a.calls == 0: table(a); return 4
            a.calls -= 1
            free = shutil.disk_usage(OUT).free / 2 ** 30
            if os.path.exists(OUT + '/stop') or free < a.free: say('stopped: %s' % ('OUT/stop' if free >= a.free else '%.1f GiB free' % free)); table(a); return 3
            if ladder.k3.c2r_at() != at: say('stopped: Arbace changed'); table(a); return 3
            name = 'x_bulk%d' % os.getpid()
            p = subprocess.run([REPO + '/bin/ladder', '--ref', ladder.WHICH, 'batch', name, '--to', 'print', '--crate' if a.crate else '--no-crate', *c, '--chunk', str(a.chunk), '--prints', str(a.prints), '--threads', str(a.threads), '--print-gib', str(a.gib), '--print-seconds', str(a.seconds), '--unit-seconds', str(a.unit_seconds), '--print-rounds', str(int(a.once)), *(['--accepted'] if a.accepted else [])], capture_output=True, text=True)
            with open(OUT + '/log', 'a') as o: o.write(p.stdout + p.stderr)
            for f in os.listdir(ladder.RES):
                if f.startswith(name + '.'): os.remove(ladder.RES + '/' + f)
            with open(OUT + '/seconds.tsv', 'a') as o:
                for l, peak in re.findall(r'(?m)^ladder: print: \d+ threads; seconds a unit: (.*); the process at most (\d+) MiB', p.stdout):
                    x = l.split(); o.writelines('%s\t%s\t%s\t%s\n' % (u, s, peak, at) for u, s in zip(x[::2], x[1::2]))
            have = prints()
            left = [i for i in c if not pick(have.get((i, text[i]), ()), [at], i, a)]
            if a.once:
                # (what a process did not begin waits for the next call; the unit it was at is a slow one if it had half of the time, and so is each unit of a process that ended by itself, or alone)
                had = {u: int(x) for l in re.findall(r'(?m)^ladder: print: \d+ threads; seconds a unit: (.*); the process', p.stdout) for u, x in zip(l.split()[::2], l.split()[1::2])}
                cut = re.findall(r'(?m)^ladder: print: \d+ units in [^:]*: (.*); (\d+) not reached, cut in (\S+)', p.stdout)
                slow = {u: a.seconds - sum(had.get(x.rsplit(' ', 1)[0], 0) for x in l.split(', ') if x) for l, _, u in cut}
                slow = {u: x for u, x in slow.items() if 2 * x >= a.seconds}
                if re.search(r'(?m)^ladder: print: .*no row', p.stdout): slow.update((i, 0) for i in left if i not in slow)
                if left and not cut and not slow: say('stopped: bin/ladder ended %d without a word on %s (%s/log)' % (p.returncode, left[0], OUT)); table(a); return 2
                # (a unit that was alone and ended without a row and without being cut would end so again: it is noted, and not begun once more)
                if left and len(c) == 1 and not cut and (w := re.findall(r'(?m)^ladder: print: .*?no row \((the process ended -?\d+)', p.stdout)):
                    with open(OUT + '/tried.tsv', 'a') as o: o.write('%s\t%s\t%s\t%s\n' % (left[0], w[0], at, told(left[0], a)))
                with open(OUT + '/slow.tsv', 'a') as o: o.writelines('%s\t%d\t%s\t%s\n' % (u, x, at, told(u, a)) for u, x in slow.items())
                # (what this call's time did not reach waits for another call, though no more chunks stand behind: the lot isn't done)
                if not work and any(i not in slow for i in left): table(a); return 4
                continue
            # (a process that ended before its last unit says nothing of those behind: each by itself then, and only what ends alone is noted)
            if left and len(c) > 1: work[:0] = [[i] for i in left]; continue
            w = re.findall(r'(?m)^ladder: print: .*?no row \((the process ended -?\d+)', p.stdout)
            if left and not w: say('stopped: bin/ladder ended %d without a word on %s (%s/log)' % (p.returncode, left[0], OUT)); table(a); return 2
            with open(OUT + '/tried.tsv', 'a') as o: o.writelines('%s\t%s\t%s\t%s\n' % (i, w[0], at, told(i, a)) for i in left)
        say('lot %d done in %d min' % (lot, (time.time() - t0) / 60)); table(a)
    return 0


def lot_units(a):
    lo, _, hi = a.lots.partition('-')
    if not lo: raise SystemExit('print-bulk: --lots A[-B]')
    r = collections.defaultdict(list)
    for lot, i, _ in rows(OUT + '/plan.tsv'):
        if int(lo) <= int(lot) <= int(hi or lo): r[int(lot)].append(i)
    return r


def compile_(a):
    """The prints of a lot compiled by bin/ladder (--to obj): OUT/lots/N.obj.tsv, its word on each, a trap that rustc has left among them. Nothing is linked."""
    at, hs, text = ladder.k3.c2r_at(), heads(), {r[0]: r[2] for r in rows(OUT + '/objects.tsv')}
    os.makedirs(LOTS, exist_ok=True)
    for lot, ids in lot_units(a).items():
        have = prints()
        ids = [i for i in ids if (m := pick(have.get((i, text[i]), ()), [at], i, a)) and m['status'] == 'ok' and 'dir' in m]      # (bin/ladder finds the prints of ARBACE's own head)
        if not ids: say('lot %d: no print by %s to compile' % (lot, at[:10])); continue
        name = 'x_bulkobj%d' % os.getpid()
        p = subprocess.run([REPO + '/bin/ladder', '--ref', ladder.WHICH, 'batch', name, '--to', 'obj', '--no-crate', *ids, *(['--accepted'] if a.accepted else [])], capture_output=True, text=True)
        with open(OUT + '/log', 'a') as o: o.write(p.stdout + p.stderr)
        f = ladder.RES + '/' + name + '.tsv'
        if not os.path.exists(f): say('lot %d: bin/ladder ended %d without a table (%s/log)' % (lot, p.returncode, OUT)); return 2
        o = '%s/%d.obj.tsv' % (LOTS, lot); new = rows(f); had = {x[0] for x in new}
        put(o, open(f).readline()[1:].strip('; \n') + "; rows of several heads in one table, each its unit's last", new + [x for x in (rows(o) if os.path.exists(o) else ()) if x[0] not in had])
        for x in os.listdir(ladder.RES):
            if x.startswith(name + '.'): os.remove(ladder.RES + '/' + x)
        r = new; n = collections.Counter(x[1] for x in r)
        t = {x[0]: int(m[1]) for x in r if (m := re.search(r'\b(\d+) traps in the object', '\t'.join(x)))}
        say('lot %d: %d compiled: %s; %d traps left in %d units%s' % (lot, len(ids), ', '.join('%d %s' % (v, k) for k, v in n.most_common()), sum(t.values()), len(t), ''.join(' %s %d' % x for x in t.items())))
    return 0


def pack(a):
    """A lot's prints into OUT/lots/N.tar.xz, held to what stands in the cache, and then out of the cache; their records stay beside it. unpack is the way back."""
    hs, text = heads(), {r[0]: r[2] for r in rows(OUT + '/objects.tsv')}
    os.makedirs(LOTS, exist_ok=True)
    for lot, ids in lot_units(a).items():
        have, f = prints(), '%s/%d' % (LOTS, lot)
        ms = [m for i in ids if (m := pick(have.get((i, text[i]), ()), hs[lot])) and 'dir' in m]
        if not ms or os.path.exists(f + '.tar.xz'): say('lot %d: %s' % (lot, 'packed already' if ms else 'nothing to pack')); continue
        with tarfile.open(f + '.tar.xz.new', 'w:xz') as t:
            for m in ms: t.add(m['dir'], m['key'])
        size = 0
        with tarfile.open(f + '.tar.xz.new') as t:
            for x in t:
                if x.isfile():
                    b = t.extractfile(x).read(); size += len(b)
                    if b != open(ladder.pdir(x.name), 'rb').read(): raise SystemExit('print-bulk: pack: %s is not what stands in the cache' % x.name)
        with open(f + '.json', 'w') as o: json.dump([dict({k: v for k, v in m.items() if k != 'dir'}, rs=rs_of(m)) for m in ms], o)
        os.rename(f + '.tar.xz.new', f + '.tar.xz')
        for m in ms: shutil.rmtree(m['dir'])
        say('lot %d: %d prints packed, %.1f MB to %.1f' % (lot, len(ms), size / 1e6, os.path.getsize(f + '.tar.xz') / 1e6))
    return 0


def unpack(a):
    for lot in lot_units(a):
        f = '%s/%d' % (LOTS, lot)
        if not os.path.exists(f + '.tar.xz'): say('lot %d: no archive' % lot); continue
        with tarfile.open(f + '.tar.xz') as t: t.extractall(CACHE + '/print', filter='data')
        os.remove(f + '.json'); os.remove(f + '.tar.xz'); say('lot %d: in the cache again' % lot)
    return 0


def words(a):
    """A line a unit, of the plan's lots or of the whole reference: the unit and `told`; sent with a lot as ID.o.sums' line `words`."""
    for i in [i for ids in lot_units(a).values() for i in ids] if a.lots else ladder.tus(): print('%s\t%s' % (i, told(i, a)))
    return 0


def adopt(a):
    """A lot printed on another host into the cache, as if printed here: FROM/ID/ID.* what c2r wrote and ID.row its line of objects.tsv, SUMS/ID.o.sums what the lot was sent with: the text's sum, gcc's object's, and
    `words`, what `words` said of the unit then. A print is taken only where all three are this run's and its own record (ID.by) names this commit and no switch that this run doesn't have."""
    head, text = ladder.k3.c2r_at(), {r[0]: r[2] for r in rows(OUT + '/objects.tsv')}; a.text = 'gcc'
    if len(a.head) < 10 or not head.startswith(a.head): raise SystemExit('print-bulk: ARBACE stands at %s, the lot was printed by %s' % (head[:10], a.head or '? (--head)'))
    for lot, ids in lot_units(a).items():
        n = collections.Counter()
        for i in ids:
            d = '%s/%s' % (a.source, i); f = '%s/%s.row' % (d, i); r = open(f).read().rstrip('\n').split('\t') if os.path.exists(f) else []
            if a.some and not os.path.exists(d): continue
            if len(r) < 18 or r[0] != i: n['without a row'] += 1; say('adopt: %s: %s' % (i, ' '.join(r[1:3]) or 'nothing there')); continue
            s = dict(l.rstrip('\n').split('\t') for l in open('%s/%s.o.sums' % (a.sums, i)))
            if s['text'] != text[i] or r[17] != s['object']: n['another text or object'] += 1; say('adopt: %s: another text or object' % i); continue
            if s.get('words') != told(i, a): n['told otherwise'] += 1; say("adopt: %s: %s" % (i, "other options or switches" if 'words' in s else 'the lot was sent without a word on options and switches (bin/print-bulk words)')); continue
            by = ladder.k3.by('%s/%s.by' % (d, i)) if os.path.exists('%s/%s.by' % (d, i)) else {}
            if by.get('c2r', head) != head or set(by.get('switches', '').split()) - set(ladder.switches()): n['another print'] += 1; say('adopt: %s: its record names %s %s' % (i, by.get('c2r', '-')[:10], by.get('switches', ''))); continue
            ladder.keep(i, text[i], head, d, ladder.print_key(text[i], i, a), r, words=told(i, a)); n['adopted'] += 1
        if n['adopted']: printed_by(lot, head)
        say('lot %d: %s' % (lot, ', '.join('%d %s' % (v, k) for k, v in n.items()) or 'nothing of it'))
    return 0


def main():
    p = argparse.ArgumentParser(prog='bin/print-bulk'); p.add_argument('verb', choices=['plan', 'run', 'table', 'compile', 'pack', 'unpack', 'adopt', 'words']); p.add_argument('--ref')
    p.add_argument('--lot', type=int, default=100); p.add_argument('--have', action='append', default=[]); p.add_argument('--order', default='')
    p.add_argument('--head', default=''); p.add_argument('--lots', default=''); p.add_argument('--chunk', type=int, default=1); p.add_argument('--free', type=float, default=27)
    p.add_argument('--threads', type=int, default=1); p.add_argument('--gib', type=int, default=2)
    p.add_argument('--accepted', action='store_true'); p.add_argument('--seconds', type=int, default=570); p.add_argument('--unit-seconds', type=int, default=0); p.add_argument('--prints', type=int, default=1); p.add_argument('--calls', type=int, default=-1)
    p.add_argument('--once', action='store_true'); p.add_argument('--slow', action='store_true'); p.add_argument('--from', dest='source'); p.add_argument('--sums'); p.add_argument('--some', action='store_true'); p.add_argument('--anew', action='store_true')
    p.add_argument('--crate', action=argparse.BooleanOptionalAction, default=None)
    a = p.parse_args()
    if a.crate is None: a.crate = ladder.SC.default(ladder.WHICH)
    if a.crate:
        global CRATE, OUT, LOTS
        # (a plan, heads and a table of their own: the same units are printed without the forms, too)
        CRATE = True; OUT += '-crate'; LOTS = OUT + '/lots'; os.environ.update(ladder.SC.SWITCHES)
    return {'plan': plan, 'run': run, 'compile': compile_, 'pack': pack, 'unpack': unpack, 'adopt': adopt, 'words': words, 'table': lambda a: table()}[a.verb](a)


if __name__ == '__main__': sys.exit(main())
