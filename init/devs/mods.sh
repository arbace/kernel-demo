#!/bin/bash
# mods.sh DIR: C's own modules that the parts of init/devs load, stripped, into DIR with DIR/list, their names in the order of loading, and a last line devs.ko (inner.sh makes it). Each is built in DIR.work
# from a copy of its folder with a Kbuild that names it alone (drivers/scsi and crypto have hundreds), KVM's from its own; against the built C kernel $KB, sources $KS, compiler $KERNEL_DEMO_CC. Nothing is mounted, the store is only read.
: "${KB:?}" "${KS:?}" "${KERNEL_DEMO_CC:?}"; set -eu; mkdir -p "$1" "$1.work"; o=$(cd "$1" && pwd); w=$o.work
mk() { make -C "$KB" M="$1" ARCH=x86_64 CC="$KERNEL_DEMO_CC" RUSTC=no-rustc AWK=awk KBUILD_BUILD_USER=kd KBUILD_BUILD_HOST=kd KBUILD_MODPOST_WARN=1 KBUILD_EXTRA_SYMBOLS="$(find "$w" -maxdepth 1 -name '*.sym' | tr '\n' ' ')" -j4 modules > "$2" 2>&1 || { grep -h 'error:\|Error ' "$2" | head -n 5 >&2; exit 1; }; }
one() { local d=$1 t=$w/${1//\//_} m; shift; rm -rf "${t:?}"; cp -r "$KS/$d" "$t"; rm -f "$t/Makefile" "$t/Kbuild"; { for m; do case $m in *=*) echo "${m%%=*}-y := ${m#*=}" | tr , ' ' ;; *) echo "obj-m += $m.o" ;; esac; done; echo "ccflags-y := -I\$(srctree)/$d"; } > "$t/Kbuild"
  mk "$t" "$t.log"; cp "$t/Module.symvers" "$t.sym"; for m in "$t"/*.ko; do strip -g -o "$o/${m##*/}" "$m"; done; rm -rf "${t:?}"; }
one drivers/scsi sd_mod sg sd_mod=sd.o,sd_dif.o
one drivers/md raid0 raid1 raid10
one drivers/nvdimm nd_pmem nd_btt nd_pmem=pmem.o nd_btt=btt.o
one crypto rng crypto_user
one drivers/acpi button
t=$w/kvm; rm -rf "${t:?}"; mkdir -p "$t/arch/x86" "$t/virt"; cp -r "$KS/arch/x86/kvm" "$t/arch/x86/"; cp -r "$KS/virt/kvm" "$KS/virt/lib" "$t/virt/"; k=$t/arch/x86/kvm
sed -i "s|-I *arch/x86/kvm|-I$k|g; s|\$(srctree)/arch/x86/kvm|$k|g; s|\$(srctree)/virt/kvm|$t/virt/kvm|g" "$k/Makefile" "$t/virt/kvm/Makefile.kvm"
mk "$t/virt/lib" "$t.lib.log"; cp "$t/virt/lib/Module.symvers" "$w/virt_lib.sym"; mk "$k" "$t.log"; for m in "$t/virt/lib/irqbypass.ko" "$k/kvm.ko" "$k/kvm-amd.ko"; do strip -g -o "$o/${m##*/}" "$m"; done; rm -rf "${t:?}"
printf '%s.ko\n' sd_mod sg raid0 raid1 raid10 nd_btt nd_pmem rng crypto_user irqbypass kvm kvm-amd button devs > "$o/list"
while read -r m; do [ "$m" = devs.ko ] || [ -s "$o/$m" ] || { echo "mods: no $m" >&2; exit 1; }; done < "$o/list"
