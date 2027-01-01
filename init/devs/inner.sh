#!/bin/bash
# inner.sh DIR: the module of init/devs/inner, built in DIR against the built C kernel $KB (KERNEL_DEMO_CC: its compiler): DIR/devs.ko. Unresolved names only warn: read them.
# The module's numbers of PCI devices, DIR/ids.h, are read out of that kernel here (inner/ids.py: its System.map, vmlinux and modules.builtin.modinfo); they are the kernel's own and stand in no repository.
: "${KB:?}" "${KERNEL_DEMO_CC:?}"; set -eu; d=${PARTS_OF:-$(cd "$(dirname "$0")" && pwd)}; mkdir -p "$1"; b=$(cd "$1" && pwd); for f in "$d"/inner/*; do cmp -s "$f" "$b/${f##*/}" || cp "$f" "$b/"; done
[ ! -f "$d/inner/ids.py" ] || { python3 -IB "$d/inner/ids.py" "$KB/System.map" "$KB/vmlinux" "$KB/modules.builtin.modinfo" > "$b/ids.new"; cmp -s "$b/ids.new" "$b/ids.h" && rm "$b/ids.new" || mv "$b/ids.new" "$b/ids.h"; }
make -C "$KB" M="$b" ARCH=x86_64 CC="$KERNEL_DEMO_CC" RUSTC=no-rustc AWK=awk KBUILD_BUILD_USER=kd KBUILD_BUILD_HOST=kd KBUILD_MODPOST_WARN=1 -j4 modules
