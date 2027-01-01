"""Which commit of Arbace makes the shared crate (bin/core-kernel c2r-crate), and where it stands: ARBACE's own, or the one commit that plan/crate-by.tsv names for ARBACE's. That one comes behind ARBACE's commit, or behind
the commit of plan/prints-by.tsv that does, and changes the crate's builder and its cases alone, so no print is another by it. CRATE_ARBACE names a checkout of it, which has no change.
A line may name one commit more, right behind the crate's, that changes the judge of its code and the judge's cases alone: the checkout stands there, and its judge is the one that is asked (judge_by)."""
import os, subprocess

JUDGE = 'test/core/kernel/share/judge.py'
MAY = ('arbace/kernel/c2r/crate.ae', 'bin/lib/core/c2r-crate', 'test/core/kernel/share_cases.ae')


def git(at, *a): return subprocess.run(['git', '-C', at] + list(a), capture_output=True, text=True, check=True).stdout.strip()


def rows(f): return [l.rstrip('\n').split('\t') for l in open(f) if l.strip() and l[0] not in ';#'] if os.path.exists(f) else []


def crate_by(repo, arbace):
    """(the commit, its checkout, what plan/crate-by.tsv says of it or ''); a ValueError in words where the table and the checkout don't agree."""
    head = git(arbace, 'rev-parse', 'HEAD'); by = [x for x in rows(repo + '/plan/crate-by.tsv') if x[1] == head]; at = os.environ.get('CRATE_ARBACE')
    if not by:
        if at: raise ValueError('CRATE_ARBACE names %s, and plan/crate-by.tsv names no commit for %s' % (at, head[:10]))
        return head, arbace, ''
    if len(by) > 1: raise ValueError('plan/crate-by.tsv names %d commits for %s' % (len(by), head[:10]))
    c, _, what, *judge = by[0]; stands = judge[0] if judge else c
    if not at: raise ValueError('plan/crate-by.tsv: the crate is made by %s: CRATE_ARBACE names no checkout of it' % c[:10])
    if git(at, 'rev-parse', 'HEAD') != stands: raise ValueError('CRATE_ARBACE stands at %s, not at %s, which plan/crate-by.tsv names' % (git(at, 'rev-parse', 'HEAD')[:10], stands[:10]))
    if x := git(at, 'status', '--porcelain', '--untracked-files=no'): raise ValueError('CRATE_ARBACE has changes: ' + x.splitlines()[0])
    before = git(at, 'rev-parse', c + '^')
    if before not in {head} | {x[1] for x in rows(repo + '/plan/prints-by.tsv') if x[2] == head}: raise ValueError('plan/crate-by.tsv: %s comes behind %s, not behind %s or the commit that plan/prints-by.tsv names for it' % (c[:10], before[:10], head[:10]))
    if x := [f for f in git(at, 'diff', '--name-only', before, c).split() if f not in MAY]: raise ValueError("plan/crate-by.tsv: %s changes more than the crate's builder and its cases: %s" % (c[:10], x[0]))
    if judge:
        if git(at, 'rev-parse', stands + '^') != c: raise ValueError('plan/crate-by.tsv: the judge\'s %s does not come right behind %s' % (stands[:10], c[:10]))
        if x := [f for f in git(at, 'diff', '--name-only', c, stands).split() if f not in (JUDGE, 'bin/lib/core/c2r-crate')]: raise ValueError('plan/crate-by.tsv: %s changes more than the judge and its cases: %s' % (stands[:10], x[0]))
    return c, at, what


def judge_by(repo, arbace):
    """(the judge of the crate's code, its commit, what plan/crate-by.tsv says of it or '')."""
    c, at, _ = crate_by(repo, arbace); by = [x for x in rows(repo + '/plan/crate-by.tsv') if x[0] == c and len(x) > 3]
    return ('%s/%s' % (at, JUDGE), by[0][3], by[0][4]) if by else ('%s/%s' % (arbace, JUDGE), git(arbace, 'rev-parse', 'HEAD'), '')
