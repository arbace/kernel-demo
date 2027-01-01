"""Which cures of wrong code in c2r (plan/c2r-needs.tsv) a print had, by the commit of Arbace that made it.

Most records name commits of Arbace as it stood before its kernel work was published, as one commit: a reader's checkout holds none of them.
plan/c2r-needs.tsv names that one commit in a line `published<TAB>ID`; it holds every cure. plan/c2r-prints.tsv says for each of the older commits what
the history said of it: its time, and the cures that it lacked. A checkout that holds a commit is asked about it; else the table is, where the checkout
holds the published commit; else the print counts as made without every cure."""
import os, subprocess


class Cures:
    def __init__(s, repo, arbace):
        s.arbace, s.published, s.needs, s.prints, s.known = arbace, None, [], {}, {}
        for name, take in (('c2r-needs.tsv', s.need), ('c2r-prints.tsv', s.older)):
            f = repo + '/plan/' + name
            if os.path.exists(f):
                for l in open(f):
                    if l.strip() and l[0] != ';': take(l.rstrip('\n').split('\t'))

    def need(s, p):
        if p[0] == 'published': s.published = p[1]
        else: s.needs.append(tuple(p[:2]))

    def older(s, p): s.prints[p[0]] = (int(p[1]), [] if p[2] == '-' else p[2].split(','))

    def git(s, *a): return subprocess.run(['git', '-C', s.arbace, *a], capture_output=True, text=True)

    def held(s, c):
        if c not in s.known: s.known[c] = bool(c) and s.git('cat-file', '-e', c + '^{commit}').returncode == 0
        return s.known[c]

    def ancestor(s, a, c): return s.git('merge-base', '--is-ancestor', a, c).returncode == 0

    def table(s, c):
        """What the table says of C, a commit that the checkout does not hold; None where it may not be asked, or says nothing."""
        if not (c and len(c) >= 7 and s.published and s.held(s.published)): return None
        x = [v for k, v in s.prints.items() if k.startswith(c)]
        return x[0] if len(x) == 1 else None

    def time(s, c):
        """The commit's time, 0 where nothing says it."""
        c = c.rstrip('+') if c else c
        if s.held(c): return int(s.git('log', '-1', '--format=%ct', c).stdout)
        t = s.table(c)
        return t[0] if t else 0

    def has(s, cure, c):
        """Whether the print of commit C (`+...`: with changes) was made with the cure CURE."""
        c = c.split('+')[0] if c else c
        if cure == 'pending' or not c: return False
        if s.held(c): return s.ancestor(cure, c) or bool(s.published) and s.ancestor(s.published, c)
        t = s.table(c)
        return t is not None and cure[:10] not in t[1]
