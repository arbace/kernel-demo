#!/bin/bash
# tiny-make.sh random | sleepers | names | faults | smash OUT: OUT/NAME.cpio, by the clang in $CLANG and the ld.lld in $LLD (23.1.5 here). faults and smash: modules (five, two) for the kernel that these numbers belong to, 7.3.11-0-virt of Alpine:
# the words of its modules' vermagic, the size of its __this_module and the place of the first function in it, three checksums, and for smash the place of the guard in a task (asm-offsets' TSK_STACK_CANARY); `llvm-readelf -r -p .modinfo -x __versions` of any of its modules shows them.
set -eu; d=$(cd "$(dirname "$0")" && pwd); n=$1 o=$(realpath -m "$2"); mkdir -p "$o/$n"
f=(--target=aarch64-linux-gnu -std=gnu11 -O2 -Wall -Wno-unused -Wno-empty-body -Wno-misleading-indentation -Wno-array-bounds -ffreestanding -fno-stack-protector -fno-builtin -fno-vectorize -fno-slp-vectorize -fno-unwind-tables -fno-asynchronous-unwind-tables)
(cd "$d/$n"; "$CLANG" "${f[@]}" -fno-pie -c init.c -o "$o/$n/init.o"); "$LLD" -static --build-id=none -z noexecstack -s "$o/$n/init.o" -o "$o/$n/init"; more=()
k=(-mgeneral-regs-only -fno-pic -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -DVERMAGIC='"7.3.11-0-virt SMP preempt mod_unload modversions aarch64"' -DSIZE=0x4c0 -DINIT_AT=0x130 \
  -DCRC_LAYOUT=0x614d276d -DCRC_PRINTK=0x92997ed8 -DCRC_WAKE=0x9295af60 -DGUARD_AT=2112)
ko() { (cd "$d/$n"; "$CLANG" "${f[@]}" "${k[@]}" "${@:3}" -c "$2" -o "$o/$n/$1.ko"); more+=("$1.ko=$o/$n/$1.ko"); }
if [ "$n" = faults ]; then for w in 1 2 3 4 5; do ko fault$w fault.c -DWHICH=$w; done; elif [ "$n" = smash ]; then for w in smash smash2; do ko $w smash.c -fzero-call-used-regs=used-gpr $([ $w = smash ] || echo -DSECOND); done; fi
python3 -I "$d/mkcpio.py" "$o/$n.cpio" init="$o/$n/init" "${more[@]}"
