#!/usr/bin/env python3
"""compare_record.py OUT.sig OUT.txt C-VMLINUX VMLINUX OUT.tsv KEY=VALUE...: bin/compare's record of a run, a line a unit. The first line is `# run: ` and
a JSON object: the run's keys (reference, version, Arbace's commit, command line, date), the digests of the C kernel and of the one with Rust, and the whole run's numbers.

A run by the stricter judge has more: `control`, how often each kernel did something to the processor itself or ordered the memory, `control_same`, `control_differences`; `store_points`, the
points at which the two memories were held together, `stores_moved`, the stores told on the other side of one, `memories_left_unlike`, the points behind which the memories stayed unlike.
`another_value_for_a_while`, `code_written` and `code_written_same`, the kernel's own code written by itself outside the judged calls, `other_stacks_words` and `other_stacks_words_same`, words stored to another task's stack.

KEY native=DIGEST: no unit of the image is in Rust, its C was compiled by Arbace's own compiler (the digest is its vmlinux.a's); the Rust named gave its functions' types alone.
KEY build=FILE is the image's build record: a Rust text that is not the one FILE says the image was built from is refused, and `rust_held_to_build` says
that every unit was checked so. Without it the digests are of the Rust that was given, on the giver's word.

A unit's numbers are those of its functions that have a signature: how many, how many entered in both kernels, their calls, the bytes stored the
same, the differences, and what was counted but not judged. A function that two units define is neither's (`shared`). `rust` says how many of its
functions are of another size than the C kernel's or in one of the two images alone: the proof that the image holds the unit's Rust at all, for a directory of
Rust may hold units that were not linked. `order_same` and `order_differences` are those of the run's order; `order_held`, with NATIVE, how many of the former are calls from one unit into another
or bytes sent, which must stand one for one (Arbace's x86m compare --units). The verdict: `differs`; `no function`, a table or none with a signature; `not entered`, this boot says nothing of it; `not compared`, the boot
enters it (ref/reach.tsv) before the kernel stands where it is linked, where nothing is watched (__startup_64); `no Rust seen`, its functions are gcc's by their sizes; else `same`."""
import hashlib, json, os, re, subprocess, sys


def sizes(f):
    r = {}
    for l in subprocess.check_output(['nm', '-S', f], text=True).splitlines():
        p = l.split()
        if len(p) == 4 and p[2] in 'tTwW': r.setdefault(p[3].split('.')[0], set()).add(int(p[1], 16))
    return r


def reached(ref):  # the units that this reference's boot enters, by the monitor's stops or Arbace's machine
    f = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../ref/reach-alp.tsv' if ref == 'alp' else '../../ref/reach.tsv')
    t = [l.rstrip('\n').split('\t') for l in open(f) if not l.startswith('#')]
    if ref + '_entered' not in t[0]: return set()
    k = t[0].index(ref + '_entered')
    return {l[0].rsplit('.', 1)[0].replace('/', '__') for l in t[1:] if l[k].isdigit() and int(l[k])}


def main(sig, txt, c, image, out, *keys):
    units, cur, shared = {}, None, set()
    for l in open(sig):
        p = l.split()
        if p[:2] == ['#', 'unit']: cur = units[p[2]] = dict(sha=p[3], fns=[], all=[]); continue
        if p[:2] == ['#', 'also']: shared.add(p[2]); cur['fns'].append(p[2]); continue
        cur['all'].append(p[0])
        if len(p) > 1: cur['fns'].append(p[0])
    t = open(txt).read()
    of = {m[1]: [int(x) for x in m.groups()[1:]] for m in re.finditer(r'(?m)^of (\S+): (\d+) calls, (\d+) bytes stored, (\d+) differences, (\d+) left out$', t)}
    whole = re.search(r'(?m)^judged: (\d+) calls of (\d+) functions.* (\d+) bytes stored, (\d+) differences$', t)
    same, order = re.search(r'(?m)^the same: (\d+) functions entered', t), re.search(r'(?m)^(\d+) differences, (\d+) (?:functions entered|events of the first)', t)
    if not whole or not (same or order): sys.exit('compare_record: %s holds no verdict' % txt)
    n = [int(x) for x in whole.groups()]
    if [sum(x[k] for x in of.values()) for k in (0, 1, 2)] != [n[0], n[2], n[3]] or len(of) != n[1]: sys.exit('compare_record: the functions do not add up to the run')
    run = dict(k.split('=', 1) for k in keys)
    tree = re.search(r'(?m)^\d+ differences, \d+ events of the first stand for one of the second, (\d+) of them held$', t)
    if tree: run['order_held'] = int(tree[1])  # calls that no compiler makes part of their caller, and bytes sent
    run.update(c_vmlinux=hashlib.sha256(open(c, 'rb').read()).hexdigest(), vmlinux=hashlib.sha256(open(image, 'rb').read()).hexdigest(), order_same=int((same or order)[1 if same else 2]),
               order_differences=0 if same else int(order[1]), calls=n[0], functions=n[1], bytes=n[2], differences=n[3])
    told = re.search(r'(?m)^told alone: (\d+) rows, (\d+) of them not known$', t)
    if told: run.update(told=int(told[1]), told_unknown=int(told[2]))  # kinds of things that were told and not judged, and those that plan/compare-told.tsv hasn't
    if re.search(r'(?m)^NOT compared to the end', t): sys.exit('compare_record: %s: the two were lost on the way' % txt)
    wrote = re.search(r'(?m)^written elsewhere than to the memory: (\d+) and (\d+) times, (\d+) the same by place, width and value, (\d+) differences$', t)
    if wrote: run.update(writes_same=int(wrote[3]), writes_differences=int(wrote[4]))  # to ports, devices and model registers
    # a stricter Arbace also holds together the instructions that rule the processor and the points that order the stores
    ruled = re.search(r'(?m)^done to the processor itself: (\d+) and (\d+) times, (\d+) the same by place, width and value, (\d+) differences$', t)
    if ruled: run.update(control=[int(ruled[1]), int(ruled[2])], control_same=int(ruled[3]), control_differences=int(ruled[4]))
    stood = re.search(r'(?m)^the order of what is written: (\d+) points held together, (\d+) stores moved over one, (\d+) differences$', t)
    if stood: run.update(store_points=int(stood[1]), stores_moved=int(stood[2]))
    unlike = re.search(r'(?m)^not judged: (\d+) times the memories became unlike before a point and did not become alike again', t)
    if unlike: run['memories_left_unlike'] = int(unlike[1])
    while_ = re.search(r'(?m)^not judged: (\d+) times another value stood in the same words for a while', t)
    if while_: run['another_value_for_a_while'] = int(while_[1])
    code = re.search(r"(?m)^judged: (\d+) and (\d+) times the image's own code written, .*?, (\d+) the same by the place", t)
    if code: run.update(code_written=[int(code[1]), int(code[2])], code_written_same=int(code[3]))
    other = re.search(r"(?m)^judged: (\d+) and (\d+) words stored to another's stack, .*?, (\d+) the same by their values", t)
    if other: run.update(other_stacks_words=[int(other[1]), int(other[2])], other_stacks_words_same=int(other[3]))
    reach = re.search(r"(?m)^of the judge's calls, \d+ in the first and \d+ in the second: \d+ judged, (\d+) and (\d+) passed over, (\d+) and (\d+) not reached$", t)
    if reach: run.update(calls_passed_over=[int(reach[1]), int(reach[2])], calls_not_reached=[int(reach[3]), int(reach[4])])  # of each kernel
    build = run.pop('build', '')          # the image's build record: its Rust must be the Rust given
    held = dict(re.findall(r'"([\w.-]+)" \{:rs "([0-9a-f]{64})"', open(build).read())) if build else {}
    for u, v in units.items():
        if u in held and held[u] != v['sha']: sys.exit('compare_record: %s: the image was built from another print, %s, not %s (%s)' % (u, held[u][:12], v['sha'][:12], build))
    run.update(build=os.path.relpath(build, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))) if build else '', build_is_of_this_image=bool(build) and run['vmlinux'] in open(build).read(),
               rust_held_to_build=bool(held) and all(u in held for u in units))
    a, b, seen = sizes(c), sizes(image), reached(run.get('reference', '')) if run.get('version', '').startswith('7.3.11') else set()
    with open(out, 'w') as f:
        f.write('# run: %s\n' % json.dumps(run, sort_keys=True))
        f.write('unit\trust_sha256\tfunctions\tshared\trust\tentered\tcalls\tbytes\tdifferences\tleft_out\tverdict\n')
        for u, v in units.items():
            mine = [x for x in v['fns'] if x not in shared]
            got = [of[x] for x in mine if x in of]
            s = [sum(x[k] for x in got) for k in range(4)]
            rust = sum(1 for x in v['all'] if x not in shared and a.get(x) != b.get(x))
            verdict = 'differs' if s[2] else 'no function' if not mine else 'no Rust seen' if not rust else ('not compared' if u in seen else 'not entered') if not got else 'same'
            f.write('\t'.join(map(str, [u, v['sha'], len(mine), len(v['fns']) - len(mine), rust, len(got), *s, verdict])) + '\n')


if __name__ == '__main__': main(*sys.argv[1:])
