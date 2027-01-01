"""The units of a reference's modules (plan/MODULES-ALP.md), beside vmlinux's: which they are, by whose command each was compiled, where C's object lies.
A module's own tree is the reference's build where its .ko is there, else the tree `modules` beside it (bin/ref-alp --tree modules build). Python's standard library alone."""
import os, re, shlex, shutil, subprocess


def modules(repo, which, ref):
    """[(module's path without .ko, the tree it was built in)] of the reference WHICH: those its own build has, then plan/WHICH.modules'."""
    own = [m for m in ('fs/mbcache', 'fs/ext2/ext2', 'drivers/block/virtio_blk') if os.path.exists('%s/%s.ko' % (ref, m))]
    f, up = '%s/plan/%s.modules' % (repo, which), os.path.normpath(ref + '/../../modules/up')
    more = [x[:-3] for x in (l.split('#')[0].strip() for l in open(f)) if x] if os.path.exists(f) else []
    return [(m, ref) for m in own] + [(m, up) for m in more if m not in own and os.path.exists('%s/%s.mod' % (up, m))]


def saved(tree, obj):
    """The command that made OBJ in TREE, by Kbuild's own record."""
    d, b = os.path.split(obj)
    for l in open('%s/%s/.%s.cmd' % (tree, d, b)):
        if l.startswith('savedcmd_'): return l.split(':=', 1)[1].strip()


def parts(module, tree):
    """The objects a module is joined of, in its link's order."""
    return [os.path.relpath(x, tree) if x[0] == '/' else x for x in open('%s/%s.mod' % (tree, module)).read().split() if x.endswith('.o')]


def tus(repo, which, ref):
    """{unit: [unit, source, C's object, the command, '', module]}, as k1.tus says vmlinux's. The object's path is a whole one where another tree than REF has it; objtool goes over the joined module, never over a unit."""
    r = {}
    for m, tree in modules(repo, which, ref):
        for obj in parts(m, tree):
            comp = re.sub(r'-Wp,-MMD,\S+\s+', '', saved(tree, obj).partition(' ; ')[0]).strip()
            src = comp.split()[-1]
            if not src.endswith('.c'): continue
            comp = comp[:-len(src)].strip()
            if not comp.endswith(' -c -o ' + obj): raise SystemExit('ladder: an unexpected command for %s: %s' % (obj, comp[-200:]))
            at = obj if tree == ref else '%s/%s' % (tree, obj)
            i = obj[:-2].replace('/', '__')
            r[i] = [i, src, at, comp[:-len(obj)] + at, '', m]
    return r


def sh(cmd, cwd, what, log):
    """CMD, whose words go to LOG; one that fails is an error."""
    p = subprocess.run(cmd, cwd=cwd, shell=isinstance(cmd, str), capture_output=True, text=True, env=dict(os.environ, LC_ALL='C'))
    log.append('== %s\n%s' % (what, p.stdout + p.stderr))
    if p.returncode: raise SystemExit('ladder: %s ended %d: %s' % (what, p.returncode, (p.stdout + p.stderr)[-1500:]))
    return p.stdout + p.stderr


def build(repo, which, ref, module, d, objs, rt=None):
    """D/NAME.ko (and D/NAME.g.ko, not stripped): MODULE joined of OBJS, {C's object as the module's list names it: the object that takes its place}, of C's own for the others, by the steps Kbuild takes, in the
    directory D alone: nothing is mounted and no build tree is written. RT, the runtime's object, stands beside the first of OBJS. Again are done: the join, objtool over it, modpost for this one module (the versions of what it
    asks for and exports: the exports' own are C's, of its .cmd files, for genksyms reads C), the .mod.c compiled by its recorded command, the last link. The types' table (BTF) is C's module's own, for no Rust has types that
    pahole takes: it stands on vmlinux's, which every kernel of ours has byte for byte. The words of every step: D/NAME.log. [objtool's words, modpost's words]"""
    tree = dict(modules(repo, which, ref))[module]
    name, here, log = os.path.basename(module), os.path.join(d, os.path.dirname(module)), []
    os.makedirs(here, exist_ok=True)
    ps = parts(module, tree); first = next((p for p in ps if p in objs), None)
    if bad := set(objs) - set(ps): raise SystemExit('ladder: %s is not of %s' % (' '.join(sorted(bad)), module))
    for p in ps:
        a, b = os.path.split(p); os.makedirs(os.path.join(d, a), exist_ok=True)
        shutil.copyfile('%s/%s/.%s.cmd' % (tree, a, b), '%s/%s/.%s.cmd' % (d, a, b))          # (where modpost finds the versions of what the unit exports)
        one, o = len(ps) == 1 and p == module + '.o', objs.get(p, tree + '/' + p)
        if p == first and rt: sh(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', d + '/' + p, o, rt], d, 'ld %s' % p, log)
        elif not one or p in objs: shutil.copyfile(o, d + '/' + p)
    shutil.copyfile('%s/%s.mod' % (tree, module), '%s/%s.mod' % (d, module))
    said = ''
    if ps == [module + '.o']:
        # (C's own object of a module of one unit has been read by objtool already, and is what its compile left no more)
        if first: said = sh(saved(tree, ps[0]).partition(' ; ')[2].rsplit(' ', 1)[0] + ' ' + shlex.quote('%s/%s.o' % (d, module)), ref, 'objtool', log)
        else: shutil.copyfile(tree + '/' + ps[0], d + '/' + ps[0])
    else:
        ld, _, ot = saved(tree, module + '.o').partition(' ; ')
        sh(ld, d, 'ld %s.o' % module, log)
        said = sh(ot.rsplit(' ', 1)[0] + ' ' + shlex.quote('%s/%s.o' % (d, module)), ref, 'objtool', log)
    with open(d + '/others.symvers', 'w') as f:
        f.writelines(l for l in open(tree + '/Module.symvers' if os.path.exists(tree + '/Module.symvers') else ref + '/Module.symvers') if l.split('\t')[2] != module)
    open(d + '/modules.order', 'w').write(module + '.o\n')
    # (without -n, that a name nobody has is an error)
    post = sh([ref + '/scripts/mod/modpost', '-M', '-m', '-b', '-i', 'others.symvers', '-o', 'Module.symvers', '-T', 'modules.order'], d, 'modpost', log)
    comp, _, ot = saved(tree, module + '.mod.o').partition(' ; ')
    comp = re.sub(r'-Wp,-MMD,\S+\s+', '', comp).strip()
    end = ' -c -o %s.mod.o %s.mod.c' % (module, module)
    if not comp.endswith(end): raise SystemExit('ladder: an unexpected command for %s.mod.o: %s' % (module, comp[-200:]))
    at = shlex.quote(d + '/' + module)
    # (the file under the name that C's has in its debugging information, not this directory's: the same objects give the same build id)
    sh('%s -ffile-prefix-map=%s/= -c -o %s.mod.o %s.mod.c' % (comp[:-len(end)], shlex.quote(d), at, at), ref, 'gcc %s.mod.c' % module, log)
    sh(ot.strip().rsplit(' ', 1)[0] + ' ' + at + '.mod.o', ref, 'objtool %s.mod.o' % module, log)
    ko, c = '%s/%s.g.ko' % (d, name), '%s/%s.ko' % (tree, module)
    common = next(x for x in (tree + '/.module-common.o', ref + '/.module-common.o') if os.path.exists(x))
    l = shlex.split(saved(tree, module + '.ko')); l = l[:l.index('-T')]
    sh(l + ['-T', ref + '/scripts/module.lds', '-o', ko, module + '.o', module + '.mod.o', common], d, 'ld %s.ko' % module, log)
    # the types: C's table, and the numbers in it of what this object's .BTF_ids names, by the kernel's own tool
    btf = d + '/c.BTF'
    sh(['objcopy', '-O', 'binary', '--only-section=.BTF', '--set-section-flags', '.BTF=alloc', c, btf], d, 'C\'s types', log)
    if os.path.getsize(btf):
        r = ref + '/tools/bpf/resolve_btfids/resolve_btfids'
        sh([r, '--btf_base', ref + '/vmlinux', '--btf', btf, ko], d, 'resolve_btfids', log)
        sh(['objcopy', '--add-section', '.BTF=' + btf, ko], d, 'the types in', log)
        if os.path.exists(ko + '.BTF_ids'): sh([r, '--patch_btfids', ko + '.BTF_ids', ko], d, 'the types\' numbers in', log)
        for x in '.BTF', '.BTF_ids':
            if os.path.exists(ko + x): os.remove(ko + x)
    sh(['strip', '-g', '-o', '%s/%s.ko' % (d, name), ko], d, 'strip', log)
    open('%s/%s.log' % (d, name), 'w').write('\n'.join(log))
    return said, post

