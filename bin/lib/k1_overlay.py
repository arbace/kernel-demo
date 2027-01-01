#!/usr/bin/env python3
# K1's run-time overlay: the top-level forms of the branch's changed repr/c namespaces that differ from the base's, as one
# file to load on a stage 0 whose embedded (compiled) repr/c is the base's: only those forms evaluated, the rest compiled.
# usage: k1_overlay.py WORKTREE BASE OUT
import subprocess, sys
wt, base, out = sys.argv[1:4]
files = [('arbace/repr/c/parse.ae', 'arbace.repr.c.parse'), ('arbace/repr/c/convert.ae', 'arbace.repr.c.convert'),
         ('arbace/repr/c/print.ae', 'arbace.repr.c.print'), ('arbace/repr/c/rtcheck.ae', 'arbace.repr.c.rtcheck'),
         ('arbace/repr/c.ae', 'arbace.repr.c')]

def forms(text):
    """Top-level forms: each begins at a line starting with '(' in column 0; preceding comment lines are not kept."""
    out, cur = [], None
    for line in text.split('\n'):
        if line.startswith('('):
            if cur is not None: out.append('\n'.join(cur).rstrip())
            cur = [line]
        elif cur is not None:
            cur.append(line)
    if cur is not None: out.append('\n'.join(cur).rstrip())
    # drop trailing comment-only lines of each form
    res = []
    for f in out:
        ls = f.split('\n')
        while len(ls) > 1 and (ls[-1].startswith(';') or ls[-1].strip() == ''): ls.pop()
        res.append('\n'.join(ls))
    return res

with open(out, 'w') as o:
    for path, ns in files:
        new = open(wt + '/' + path).read()
        old = subprocess.run(['git', '-C', wt, 'show', base + ':' + path], capture_output=True, text=True).stdout
        oldset = set(forms(old))
        nf = forms(new)
        ch = [f for f in nf if f not in oldset and not f.startswith('(ns ')]
        if not ch: continue
        o.write('(require \'%s)\n(in-ns \'%s)\n' % (ns, ns))
        for f in ch:
            o.write(f + '\n\n')
        print(path, len(ch), 'forms:', ' '.join(f.split()[1] if len(f.split()) > 1 else '?' for f in ch), file=sys.stderr)
    o.write("(in-ns 'user)\n")
