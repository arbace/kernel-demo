"""mutant.py TREE FILE LINE SHA256 COLUMN LENGTH NEW OUT: the file FILE of the kernel's tree TREE with one line changed, written to OUT: LENGTH bytes from
the byte COLUMN (from 0) of the line LINE (from 1) are NEW. The line is named, never quoted: the SHA-256 of its text, without its end, must be the one
given, so another version of the file is refused. Python -I.
`within` does the same in a text that a tool prints: LINE counts from the head of a function."""
import hashlib
import re
import sys


def planted(t, name, line, sha, col, n, new):
    """The bytes T, named NAME, with N bytes from the byte COL of the line LINE (from 1) NEW."""
    L = t.split(b'\n')
    k = line - 1
    if not 0 <= k < len(L) or hashlib.sha256(L[k]).hexdigest() != sha: sys.exit('mutant: line %s of %s is not the one that is meant' % (line, name))
    was = L[k]
    L[k] = was[:col] + new.encode() + was[col + n:]
    if col + n > len(was) or L[k] == was: sys.exit('mutant: %s:%s: nothing changes' % (name, line))
    return b'\n'.join(L)


def within(text, f, line, sha, col, n, new):
    """TEXT, Rust or C, with N bytes changed in the LINE-th line behind the one where the body of its function F has its head."""
    at = [m.start() for m in re.finditer(r'(?m)^(?!#).*\b(?:r#)?%s\((?=[^;{]*\{)' % re.escape(f), text) if text[m.start()] not in ' \t}']
    if len(at) != 1: sys.exit('mutant: %d bodies of %s' % (len(at), f))
    return planted(text.encode(), f, text.count('\n', 0, at[0]) + 1 + line, sha, col, n, new).decode()


if __name__ == '__main__':
    tree, file, line, sha, col, n, new, out = sys.argv[1:]
    got = planted(open(tree + '/' + file, 'rb').read(), file, int(line), sha, int(col), int(n), new)
    open(out, 'wb').write(got)
