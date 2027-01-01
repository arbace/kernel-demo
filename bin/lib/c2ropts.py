"""c2ropts.py [--ref NAME] [--table | --controls]: the options of the kernel's own commands that Arbace's c2r is told, and why it isn't told the others.

Two options that c2r reads stood in Alpine's commands and were not passed on (-fpatchable-function-entry, -fzero-call-used-regs): its entries of
assembly had neither the room before them nor the cleared registers, and nothing said so. So every option of a unit's command is now one of these:
told as it stands (TOLD), said to every unit alike (k3.READ_OPTS), or left out for a reason written here (LEFT). One that is none of them is
refused by name, and so is one left out that c2r reads: what c2r reads is taken from its own text ($ARBACE/arbace/kernel/c2r.ae).
rustc is told of null pointers by its own name too, but c2r asks for the option when it answers what gcc knows of an address (Arbace's doc/core/SPEC.md); told since 2026-12-30.
So is the stack protector's word: c2r writes it into the entry of a variadic function, which no option of rustc's reaches; in every other function it is the hardening behind rustc (plan/HARDENING.md).
Preprocessor's options (-D, -I, ...) and warnings change nothing in a preprocessed text."""
import os, re, sys, collections

# by the word before `=`; the last of a family counts, as for gcc. The first two, and the unit's level, are print_opts' own
TOLD = ('-fcf-protection', '-mfunction-return', '-fpatchable-function-entry', '-fzero-call-used-regs', '-falign-functions', '-fmin-function-alignment', '-fomit-frame-pointer', '-fno-omit-frame-pointer', '-fdelete-null-pointer-checks', '-fno-delete-null-pointer-checks', '-mbranch-protection',
        '-fstack-protector', '-fstack-protector-strong', '-fstack-protector-all', '-fstack-protector-explicit', '-fno-stack-protector', '-mstack-protector-guard', '-mstack-protector-guard-reg', '-mstack-protector-guard-offset',
        '-mstack-protector-guard-symbol')
CODE = "gcc's code alone: no word of a unit's text means another thing by it"
RUSTC = "rustc is told it by its own name (bin/rust-sysroot --flags)"
LEFT = ((r'-O.*', "print_opts' own: the level"), (r'-f(no-)?(PIE|PIC|pie|pic)|-mcmodel=.*', 'k3.PI and NO_PIE name the units it matters in; ' + RUSTC),
        (r'-ffreestanding|-fno-builtin', 'every unit is read as freestanding'),
        (r'-falign-(jumps|loops)=.*|-f(no-)?conserve-stack|-fno-stack-check|-mskip-rax-setup|-mtune=.*|-f(no-)?(data|function)-sections|-g.*|-m64|-pipe', CODE),
        (r'-fmacro-prefix-map=.*|-nostdinc|-include|-I.*|-D.*|-U.*|-i.*|-W.*|-w|--param=.*|-x|-c|-o|-E|-P', "the preprocessor's, or a warning's"),
        (r'-f(no-)?asynchronous-unwind-tables|-f(no-)?jump-tables|-f(no-)?stack-clash-protection|-march=.*|-mno-red-zone|-mpreferred-stack-boundary=.*'
         r'|-mindirect-branch(-register|-cs-prefix)?(=.*)?|-mharden-sls=.*', RUSTC),
        (r'-f(no-)?strict-aliasing|-f(no-)?allow-store-data-races', 'Rust has no such freedom to take away'),
        (r'-fplugin(-arg-.*)?=.*', "the file of random bytes (ladder.entropy)"))


def read_by_c2r(text):
    """The matchers of options in c2r's TEXT, but for the table of what it only tells of: from each line that speaks of the unit's options `opts`."""
    r = set()
    for l in text.split('\n'):
        if not re.search(r'\bopts\b', l): continue
        for rx, s in re.findall(r'(#?)"(-(?:[fmO]|std)(?:[^"\\]|\\.)*)"', l):
            if rx: r.add((re.compile(s), s))
            elif 'starts-with? % "' + s + '"' in l: r.add((re.compile(re.escape(s) + '.*'), s + '...'))
            else: r.add((re.compile(re.escape(s)), s))
    if len(r) < 10: raise SystemExit("c2ropts: c2r's text is read as naming %d options only: its lines are written another way now" % len(r))
    return r


def why_left(x): return next((w for rx, w in LEFT if re.fullmatch(rx, x)), None)


def told(words, every, reads=(), told_=TOLD):
    """Of a unit's command WORDS those that c2r is told, the last of each family; EVERY: what every unit is told. A word that is neither, or is left out though READS has it, is refused by name."""
    last, i = {}, 0
    while i < len(words):
        x = words[i]; i += 1
        if x in ('-include', '-isystem', '-iquote', '-idirafter', '-imacros', '-I', '-D', '-U', '-o', '-x', '-MF', '-MT', '-MQ', '--param'): i += 1; continue
        if x[:1] != '-' or x in every: continue
        k = x.split('=')[0]
        if k in told_: last[re.sub('^-fno-(omit|delete)', r'-f\1', re.sub('^-f(no-)?stack-protector.*', '-fstack-protector', k))] = x; continue
        w = why_left(x)
        if not w: raise SystemExit('c2ropts: %s of the kernel\'s command: neither told to c2r nor left out for a reason (bin/lib/c2ropts.py)' % x)
        if "print_opts' own" in w or 'k3.PI' in w or 'freestanding' in w: continue
        for rx, s in reads:
            if rx.fullmatch(x): raise SystemExit('c2ropts: %s of the kernel\'s command is left out (%s), but c2r reads it (%s)' % (x, w, s))
    return [last[k] for k in sorted(last)]


def c2r_text(): return open(os.path.join(os.environ['ARBACE'], 'arbace/kernel/c2r.ae')).read()


def main(a):
    import ladder, k3
    every = k3.READ_OPTS.split(); reads = read_by_c2r(c2r_text())
    cs = {u: (t[3].split() if isinstance(t[3], str) else list(t[3])) for u, t in ladder.tus().items()}
    if a[:1] == ['--controls']:
        bad = 0
        def row(what, f, want):
            nonlocal bad
            try: f(); said = 'nothing said'
            except SystemExit as e: said = str(e)
            ok = want in said; bad += not ok; print('  %s %s: %s' % ('ok  ' if ok else 'FAIL', what, said[:170]))
        some = next(iter(cs.values()))
        row("an option told no more, which c2r reads", lambda: [told(c, every, reads, tuple(x for x in TOLD if x != '-fzero-call-used-regs')) for c in cs.values()], '-fzero-call-used-regs=')
        row("the null pointers' option told no more", lambda: [told(c, every, reads, tuple(x for x in TOLD if 'null-pointer' not in x)) for c in cs.values()], 'null-pointer-checks')
        row("an option of the command that no table has", lambda: told(some + ['-fno-such-thing'], every, reads), '-fno-such-thing')
        row("an option left out that a later c2r reads", lambda: told(some + ['-mskip-rax-setup'], every, read_by_c2r(c2r_text() + '\n (some #{"-mskip-rax-setup"} opts)')), 'but c2r reads it (-mskip-rax-setup)')
        row("a c2r written another way", lambda: read_by_c2r('nothing'), 'another way')
        return 1 if bad else 0
    n = collections.Counter(x for c in cs.values() for x in set(told(c, every, reads))); at = collections.Counter(x for c in cs.values() for x in set(c) if re.match(r'-[fmO]|-std', x))
    if a[:1] == ['--table']:
        for x, k in sorted(at.items()):
            x_ = re.sub(r'=/.*', '=...', x); r = [s for rx, s in reads if rx.fullmatch(x)]
            print('%s\t%d\t%s\t%s' % (x_, k, 'read' if r else '-', 'every unit is told it' if x in every else 'told' if n[x] else 'left: ' + (why_left(x) or '?')))
    print('c2ropts: %d units, each option of their commands told to c2r or left out for a reason; told by the unit: %s' % (len(cs), ', '.join('%s (%d)' % x for x in sorted(n.items()))))
    return 0


if __name__ == '__main__':
    a, sys.argv = sys.argv[1:], sys.argv[:1]
    sys.exit(main(a))
