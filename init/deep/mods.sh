#!/bin/bash
# mods.sh DIR [MODULE..]: C's own modules that the parts load (mods.list, or those named), stripped, into DIR; boot-deep's MODULES is DIR. Each folder is copied to DIR.work and built there against tree a's
# build directory (make M=): nothing is mounted, the store is only read. CONFIG_ is Alpine's, so a module that Alpine does not build is not made. Ends badly when one is missing.
set -uo pipefail
repo=$(cd "$(dirname "$0")/../.." && pwd); . "$repo/bin/lib/store.bash"; kd_cc || exit 1
O=$KERNEL_DEMO_WORK/alp/a/out; mkdir -p "${1:?a folder}" "$1.work" || exit 1; o=$(cd "$1" && pwd); B=$o.work; shift
if [ $# = 0 ]; then mapfile -t l < "$repo/init/deep/mods.list"; else l=("$@"); fi
[ "${#l[@]}" -gt 0 ] || { echo "mods: nothing to make" >&2; exit 1; }
for d in $(printf '%s\n' "${l[@]%/*}" | sort -u); do
  rm -rf "${B:?}/$d"; mkdir -p "$B/$(dirname "$d")"; cp -r "$KERNEL_DEMO_TREE/$d" "$B/$d" || exit 1
  find "$B/$d" -maxdepth 1 -name Makefile -exec sed -i '/+= *[a-z0-9_-]*\/ *$/d' {} +   # (its own modules alone: fs/ would build every file system)
  nice -n 10 make -C "$O" M="$B/$d" ARCH=x86_64 CC="$KERNEL_DEMO_CC" RUSTC=no-rustc AWK=awk KBUILD_BUILD_USER=kd KBUILD_BUILD_HOST=kd KBUILD_MODPOST_WARN=1 -j4 modules > "$B/log.${d//\//-}" 2>&1 || { echo "mods: $d was not built, $B/log.${d//\//-}" >&2; exit 1; }
done
for m in "${l[@]}"; do f=$(find "$B/${m%/*}" -name "${m##*/}" | head -1); [ -n "$f" ] || { echo "mods: no $m" >&2; exit 1; }; strip -g -o "$o/${m##*/}" "$f" || exit 1; done
echo "mods: ${#l[@]} modules in $o"
