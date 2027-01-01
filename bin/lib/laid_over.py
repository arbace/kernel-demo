#!/usr/bin/env python3
"""laid_over.py OUT DIR...: a directory of links to what the DIRs hold, the first that has a name before the others, as a build's own files lie over the tree
it began from. Only a directory that several have is a directory here. An overlay's marks of what was deleted (character devices) hide a name."""
import os, stat, sys

def lay(out, dirs):
    os.mkdir(out)
    for n in sorted({n for d in dirs for n in os.listdir(d)}):
        l = [os.path.join(d, n) for d in dirs if os.path.lexists(os.path.join(d, n))]
        if stat.S_ISCHR(os.lstat(l[0]).st_mode): continue
        if not os.path.isdir(l[0]): os.symlink(os.path.realpath(l[0]), os.path.join(out, n)); continue
        l = [x for x in l if os.path.isdir(x)]
        if len(l) == 1: os.symlink(l[0], os.path.join(out, n))
        else: lay(os.path.join(out, n), l)

lay(os.path.abspath(sys.argv[1]), [os.path.abspath(d) for d in sys.argv[2:]])
