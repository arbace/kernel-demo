"""ko_archive.py IN.cpio DIR OUT.cpio [NAME,...]: the uncompressed newc archive IN with DIR's NAME.ko in the place of each mod/NAME.ko it has, all else byte for byte, the padding made again; prints
"NAME" "SHA-256" for each that took one's place. A word NAME=FILE after these puts FILE, executable, in the place of the archive's NAME, or at its end; DIR `-` has no module. A module of DIR's that IN has not, or none in the place of another's, is an error. Python's standard library alone; run with -I."""
import hashlib, os, sys

src, d, to = open(sys.argv[1], 'rb').read(), sys.argv[2], sys.argv[3]
only = {x for x in (sys.argv[4] if len(sys.argv) > 4 else '').split(',') if x}
new = {f[:-3]: open(os.path.join(d, f), 'rb').read() for f in sorted(os.listdir(d) if d != '-' else []) if f.endswith('.ko') and (not only or f[:-3] in only)}
if only - set(new): sys.exit('ko_archive: %s has no %s' % (d, ' '.join(sorted(only - set(new)))))
files = {a: open(b, 'rb').read() for a, _, b in (x.partition('=') for x in sys.argv[5:])}
at, done, ino = 0, {}, 1
pad = lambda n: -n % 4
with open(to, 'wb') as out:
    while src[at:at + 6] == b'070701':
        h = [int(src[at + 6 + 8 * k:at + 14 + 8 * k], 16) for k in range(13)]
        a = at + 110; name = src[a:a + h[11] - 1].decode(); b = a + h[11]; b += pad(b); data = src[b:b + h[6]]
        m = name[4:-3] if name.startswith('mod/') and name.endswith('.ko') and name.count('/') == 1 else None
        if m in new:
            data = new[m]; h[6] = len(data); done[m] = hashlib.sha256(data).hexdigest()
        if name in files: data = files.pop(name); h[6] = len(data)
        if name == 'TRAILER!!!':
            for n in sorted(files):
                e = b'070701' + b''.join(b'%08X' % x for x in [1 << 20 | ino, 0o100755, 0, 0, 1, 0, len(files[n]), 0, 0, 0, 0, len(n) + 1, 0]) + n.encode() + b'\0'; ino += 1
                e += b'\0' * pad(len(e)) + files[n]
                out.write(e + b'\0' * pad(len(e)))
        e = b'070701' + b''.join(b'%08X' % x for x in h) + name.encode() + b'\0'
        e += b'\0' * pad(len(e)) + data
        out.write(e + b'\0' * pad(len(e)))
        at = b + len(src[b:b]) + int(src[at + 54:at + 62], 16); at += pad(at)
        if name == 'TRAILER!!!': break
    out.write(src[at:])
if not done and d != '-': sys.exit('ko_archive: no module of %s is in the archive' % d)
print(' '.join('"%s" "%s"' % x for x in sorted(done.items())), end='')
if set(new) - set(done): print('ko_archive: not in the archive: ' + ' '.join(sorted(set(new) - set(done))), file=sys.stderr)
