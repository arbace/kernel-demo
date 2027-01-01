#!/bin/bash
# mods.sh: C's own modules of mods.list in a private copy of tree a's build directory (no mount; the store is only read). ko/*.ko without debugging sections, ko/list in the order of loading.
# S (env.sh) holds before: mo, a copy of the build directory; mo/kernel.symvers, what C's kernel exports, in the form of Module.symvers; config.0, a copy of mo's .config
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"; kd_cc || exit 1; export MO=$S/mo; O=$MO; cd "$S" || exit 1; mkdir -p ko
M="make -C $KERNEL_DEMO_TREE O=$O ARCH=x86_64 CC=$KERNEL_DEMO_CC RUSTC=no-rustc AWK=awk"
if ! /bin/grep -q '^CONFIG_NETDEVSIM=m' $O/.config; then sed -i 's/^# CONFIG_NETDEVSIM is not set/CONFIG_NETDEVSIM=m/' $O/.config; $M olddefconfig || exit 1; fi; diff config.0 $O/.config > config.diff; [ "$(/bin/grep -c '^[<>]' config.diff)" = 2 ] || { cat config.diff; exit 1; }
KBUILD_BUILD_TIMESTAMP="2026-12-23 12:06:21" KBUILD_BUILD_USER=kd KBUILD_BUILD_HOST=kd KBUILD_BUILD_VERSION=1-Alpine nice -n 10 $M KBUILD_BUILTIN= MODPOST=$here/modpost -j6 $(cat "$here/mods.list") || exit 1
for m in $(cat "$here/mods.list"); do strip -g -o ko/${m##*/} mo/$m || exit 1; echo "${m##*/} $(modinfo -F depends mo/$m 2>/dev/null)"; done > deps
python3 -I - <<'P'
d = {}; name = {}
for l in open('deps'): k, *x = l.split(); d[k] = [y.replace('_', '-') for y in (x or [''])[0].split(',') if y]; name[k[:-3].replace('_', '-')] = k
o = []
def go(k):
    if k in o: return
    for x in d[k]: go(name[x]) if x in name else print('MISSING', x, 'for', k)
    o.append(k)
for k in d: go(k)
open('ko/list', 'w').write('\n'.join(o) + '\n'); print(len(o), 'modules')
P
echo BUILT
