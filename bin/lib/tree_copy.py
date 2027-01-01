"""A build tree seen as another without a mount: a plain copy of it, which Kbuild takes for its own (bin/ref-k0's crossed, mutant and modules, bin/lib/oops.py).

  copy FROM TO [REGEX]    TO: FROM's files, their times kept, without those whose path REGEX matches from its beginning. The kernel's own commands name nothing of where
                          they run; those of the host's tools (tools/) may, and Kbuild builds a tool again whose command has changed, and with it every unit: there TO
                          stands for FROM. Refused when the copy, made twice (what a link writes besides), would leave less than KD_FREE_GB (25) on the disk
  listing DIR             one digest of what stands in DIR: names, sizes, times. The original's before and after says that nobody wrote into it
  unit OUT FROM SRC FILE CHANGED
                          in OUT, a copy of FROM: the object of the source file FILE of the kernel's tree SRC compiled from CHANGED in its place, by the unit's own saved
                          command, so that every path in it is what FROM's build wrote. First from the file as it is, which must give FROM's object byte for byte
Python's standard library alone; run with -I."""
import hashlib, os, re, shlex, shutil, subprocess, sys


def walk(top):
    """The paths under TOP, relative: of its directories, and of everything else"""
    ds, fs = [], []
    for dp, dn, fn in os.walk(top):
        r = os.path.relpath(dp, top)
        for x in dn: (fs if os.path.islink(dp + '/' + x) else ds).append(os.path.normpath(r + '/' + x))
        fs += [os.path.normpath(r + '/' + x) for x in fn]
    return ds, fs


def listing(top):
    h = hashlib.sha256()
    for f in sorted(sum(walk(top), ['.'])):
        t = os.lstat(top + '/' + f); h.update(('%s %d %d\n' % (f, t.st_size, t.st_mtime_ns)).encode('utf-8', 'surrogateescape'))
    return h.hexdigest()


def copy(a, b, without='(?!)'):
    a, b, no = os.path.realpath(a), os.path.abspath(b), re.compile(without)
    ds, fs = walk(a)
    fs = [f for f in fs if not no.match(f)]
    if os.path.lexists(b): raise SystemExit('tree_copy: %s exists' % b)
    os.makedirs(b)
    v, need = os.statvfs(b), 2 * sum(os.lstat(a + '/' + f).st_size for f in fs)
    left = (v.f_bavail * v.f_frsize - need) / 1e9
    if left < float(os.environ.get('KD_FREE_GB', '25')): os.rmdir(b); raise SystemExit('tree_copy: a copy of %s would leave %.0f GB free: not made' % (a, left))
    for x in ds: os.makedirs(b + '/' + x, exist_ok=True)
    for f in fs: shutil.copy2(a + '/' + f, b + '/' + f, follow_symlinks=False)
    for f in fs:
        if not (f.startswith('tools/') and re.search(r'/\.[^/]*\.(cmd|d)$', f)) or os.path.islink(b + '/' + f): continue
        t, s = open(b + '/' + f, 'rb').read(), os.stat(b + '/' + f)
        if a.encode() in t: open(b + '/' + f, 'wb').write(t.replace(a.encode(), b.encode())); os.utime(b + '/' + f, ns=(s.st_atime_ns, s.st_mtime_ns))
    for x in sorted(ds, key=len, reverse=True) + ['.']: shutil.copystat(a + '/' + x, b + '/' + x)
    return b


def unit(out, a, src, file, changed):
    out, a, src = os.path.abspath(out), os.path.realpath(a), src.rstrip('/')
    obj = file[:-2] + '.o'
    d, n = os.path.split(obj)
    said = next(l.split(':=', 1)[1].strip() for l in open('%s/%s/.%s.cmd' % (out, d, n)) if l.startswith('savedcmd_'))
    if said.count(' -c -o %s %s/%s' % (obj, src, file)) != 1: raise SystemExit('tree_copy: %s: a command of another form' % obj)
    at = out + '.unit'; to = at + '/' + file
    shutil.rmtree(at, ignore_errors=True); os.makedirs(os.path.dirname(to))
    q = shlex.quote
    m = re.search(r' -f(?:macro|file)-prefix-map=%s/=(\S*)' % re.escape(src), said)       # (__FILE__ is what the kernel's command makes of it, the debugger's name the path)
    more = ' -iquote %s -fdebug-prefix-map=%s=%s -fdebug-prefix-map=%s/=%s/ -fmacro-prefix-map=%s/=%s' % (
        q(src + '/' + os.path.dirname(file)), q(out), q(a), q(at), q(src), q(at), m[1] if m else q(src + '/'))
    c = said.replace(' -c -o %s %s/%s' % (obj, src, file), '%s -c -o %s %s' % (more, obj, q(to)))
    for f in src + '/' + file, changed:
        shutil.copyfile(f, to)
        r = subprocess.run(c, shell=True, cwd=out, capture_output=True, text=True)
        if r.returncode: raise SystemExit('tree_copy: %s: %s' % (obj, (r.stderr.splitlines() or ['status %d' % r.returncode])[0][:200]))
        same = open(out + '/' + obj, 'rb').read() == open(a + '/' + obj, 'rb').read()
        if same != (f != changed): raise SystemExit('tree_copy: %s from %s: %s' % (obj, 'the changed file' if f == changed else 'the file as it is', 'the same object as before' if same else 'not the object of ' + a))
    shutil.rmtree(at)
    print('tree_copy: %s: from the file as it is the same object, from the changed one another' % obj)


if __name__ == '__main__':
    w, x = sys.argv[1:2], sys.argv[2:]
    if w == ['copy'] and len(x) in (2, 3): copy(*x)
    elif w == ['listing'] and len(x) == 1: print(listing(*x))
    elif w == ['unit'] and len(x) == 5: unit(*x)
    else: sys.exit(__doc__)
