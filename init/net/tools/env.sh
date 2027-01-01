# The places that run.sh, faults.sh and mods.sh use, all given by name; nothing is looked for elsewhere.
#   S      a scratch folder: the starts' transcripts, mods.sh's build, the faults
#   RUNG   a kernel of ours as bin/ladder leaves it: bzImage, vmlinux, System.map
#   QEMU   a qemu-system-x86_64 (11.1.4 made the records)
#   KS, KB the kernel's sources and C's build of it; the store's when not given (bin/lib/store.bash). CLANG and LLD, for ../make.sh, are asked for there
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); repo=$(cd "$here/../../.." && pwd); . "$repo/bin/lib/store.bash" || exit 1
: "${S:?a scratch folder}"; mkdir -p "$S"; S=$(cd "$S" && pwd)
[ -z "${RUNG:-}" ] || RUNG=$(cd "$RUNG" && pwd) || exit 1
export S RUNG PYTHONDONTWRITEBYTECODE=1 KS=${KS:-$KERNEL_DEMO_TREE} KB=${KB:-$KERNEL_DEMO_WORK/alp/a/out}
KC=$KB/arch/x86/boot/bzImage KR=${RUNG:+$RUNG/bzImage}
