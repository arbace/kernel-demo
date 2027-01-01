#!/usr/bin/env python3
"""entries.py BUILD EXECUTED REF|- CMDLINE KDVMM-OPTION...: a boot of BUILD's bzImage in bin/kdvmm (/dev/kvm) that stops once at the entry of
each function: EXECUTED gets the address of each function entered, a line each, as bin/lib/entered.py reads them. EXECUTED.unwatched: those no
watch can be set in, of which the boot says nothing. For the boots that
Arbace's machine does not run: a disk, typed input. A function whose first instruction cannot be watched is watched at the first one of its
entry block that can. The transcript goes beside, EXECUTED.txt, and is judged against REF (REF.txt, REF.edn), whose initial RAM disk and disk
the machine must have; - is no reference (Alpine's: bin/boot-alpine says what must hold), and the boot must only halt. ENTRIES_BUILD names the
build record where BUILD is not the reference's own kernel (one with units in Rust): the sizes the boot prints are held to it. Python -I."""
import hashlib, os, re, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k3_exec


def main(build, dest, ref, cmdline, *opts):
    im = k3_exec.Image(build)
    at = {a: w for a, (_, w) in im.blocks().items() if a in im.funcs and w}
    lst, hits, txt = dest + '.list', dest + '.hits', dest + '.txt'
    with open(lst, 'w') as f:
        f.write('%x\n' % im.sym['startup_64'])
        for a in sorted(set(at.values())): f.write('%x %s\n' % (a, im.at(a, 1).hex()))
    with open(dest + '.unwatched', 'w') as f: f.writelines('%x\n' % a for a in sorted(set(im.funcs) - set(at)))
    t0 = time.time()
    with open(txt, 'wb') as o:
        r = subprocess.run([k3_exec.REPO + '/bin/kdvmm', *([] if '-mem' in opts else ['-mem', '128']), '-timeout', '100s', '-cmdline', cmdline, '-trace', lst, '-hits', hits, *opts,
                            build + '/arch/x86/boot/bzImage'], stdout=o, stderr=subprocess.PIPE, text=True)
    said = r.stderr.strip()
    L = open(hits).read().split('\n') if r.returncode == 0 else []
    if r.returncode or L[-2:] != ['end', '']: sys.exit('entries: status %d: %s' % (r.returncode, said))
    ran = {int(x, 16) for x in L if re.fullmatch('[0-9a-f]{16}', x)}
    n = 0
    with open(dest, 'w') as f:
        for a, w in sorted(at.items()):
            if w in ran: n += 1; f.write('%x\n' % a)
    print('entries: %d of %d functions entered; %s' % (n, len(at), said), flush=True)
    if ref == '-':
        if 'system halted;' not in said and 'powered off;' not in said: sys.exit('entries: it did not halt')
        return
    rec = open(ref + '.edn', encoding='utf-8').read()
    for key, opt in ((r':archive-sha256 "(\w+)"', '-initrd'), (r':image-sha256 "(\w+)"', '-disk')):
        want = re.search(key, rec)
        got = hashlib.sha256(open(opts[opts.index(opt) + 1], 'rb').read()).hexdigest() if opt in opts else None
        if (want.group(1) if want else None) != got: sys.exit('entries: %s is not %s\'s' % (opt, ref))
    if re.search(r':cmdline "([^"]*)"', rec).group(1) != cmdline: sys.exit('entries: the command line is not %s\'s' % ref)
    rec, k = re.subn(r':elapsed-ns \d+', ':elapsed-ns ' + re.search(r'elapsed_ns (\d+)', said).group(1), rec)
    build_rec = re.search(r':build "(ref/[^"]*)"', rec).group(1)
    rec = rec.replace(':build "%s"' % build_rec, ':build "%s"' % (os.environ.get('ENTRIES_BUILD') or os.path.join(k3_exec.REPO, build_rec)), 1)
    rec = re.sub(r':started "[^"]*"', ':started "%.6f"' % t0, rec)      # alp's: the moment this boot began
    if k != 1: sys.exit('entries: %s.edn has %d times' % (ref, k))
    open(dest + '.edn', 'w', encoding='utf-8').write(rec)
    sys.exit(subprocess.run([k3_exec.REPO + '/bin/judge-boot', ref + '.txt', txt]).returncode)


if __name__ == '__main__': main(*sys.argv[1:])
