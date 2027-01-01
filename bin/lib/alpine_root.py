"""alpine_root.py DEST PACKAGE...: a tree of the named Alpine packages' files as this host has them installed, for a disk image in the
store (bin/alpineimage, plan/B4.md); never for a repository. A file is taken only if its SHA-1 is the one apk's database records for its
package, so what is taken is the package's and nothing that this host changed; a file that differs is left out and named. DEST/../root.tsv lists
what was taken: package and version, mode, owner, path, digest. Python's standard library alone; run with -I."""
import base64
import hashlib
import os
import shutil
import sys

DB = '/lib/apk/db/installed' if os.path.exists('/lib/apk/db/installed') else '/usr/lib/apk/db/installed'
dest, want = sys.argv[1], sys.argv[2:]
taken, left, seen = [], [], set()
for block in open(DB, encoding='utf-8', errors='surrogateescape').read().split('\n\n'):
    lines = [l.split(':', 1) for l in block.split('\n') if ':' in l]
    head = {k: v for k, v in lines if k in 'PV'}
    if head.get('P') not in want:
        continue
    seen.add(head['P'])
    name, folder, path = head['P'] + '-' + head['V'], '', None
    for k, v in lines:
        if k == 'F':
            folder, mode = v, 0o755
            os.makedirs(os.path.join(dest, v), exist_ok=True)
            path = v
        elif k == 'M':
            uid, gid, m = v.split(':')[:3]
            os.chmod(os.path.join(dest, path), int(m, 8))
            os.chown(os.path.join(dest, path), int(uid), int(gid))
        elif k == 'R':
            path, own = os.path.join(folder, v), (0, 0, None)
        elif k == 'a':
            f = v.split(':')
            own = (int(f[0]), int(f[1]), int(f[2], 8))
        elif k == 'Z':
            src, to = '/' + path, os.path.join(dest, path)
            if not os.path.lexists(src):
                left.append((name, path, 'not here'))
                continue
            link = os.path.islink(src)
            data = os.readlink(src).encode() if link else open(src, 'rb').read()
            if 'Q1' + base64.b64encode(hashlib.sha1(data).digest()).decode() != v:
                left.append((name, path, 'not the package\'s'))
                continue
            if link:
                os.symlink(data, to)
                mode = 0o777
            else:
                open(to, 'wb').write(data)
                mode = own[2] if own[2] is not None else 0o755 if os.stat(src).st_mode & 0o111 else 0o644
                os.chown(to, own[0], own[1])
                os.chmod(to, mode)
            taken.append((name, '%o' % mode, '%d:%d' % own[:2], path, v))
if set(want) - seen:
    raise SystemExit('alpine_root: not installed: ' + ' '.join(sorted(set(want) - seen)))
with open(os.path.join(os.path.dirname(dest), 'root.tsv'), 'w') as f:
    f.writelines('\t'.join(t) + '\n' for t in taken)
for t in left:
    print('left out: ' + ' '.join(t))
print('alpine_root: %d files of %d packages, %d left out' % (len(taken), len(seen), len(left)))
