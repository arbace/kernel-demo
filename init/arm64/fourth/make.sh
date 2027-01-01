#!/bin/bash
# make.sh OUT: OUT/init (64 bits) and OUT/fourth.cpio, by the clang in $CLANG and the ld.lld in $LLD (23.1.5 here)
set -eu; d=$(cd "$(dirname "$0")" && pwd); o=$1; mkdir -p "$o/o"
f="-std=gnu11 -O2 -Wall -Wno-unused -Wno-unsequenced -Wno-misleading-indentation -ffreestanding -fno-stack-protector -fno-builtin -fno-pie -fno-vectorize -fno-slp-vectorize -fno-unwind-tables -fno-asynchronous-unwind-tables"
for u in init timers futexes unix system beyond; do (cd "$d"; "$CLANG" --target=aarch64-linux-gnu $f -c $u.c -o "$o/o/$u.o"); done
"$LLD" -static --build-id=none -z noexecstack -s "$o"/o/{init,timers,futexes,unix,system,beyond}.o -o "$o/init"
python3 -I "$d/../mkcpio.py" "$o/fourth.cpio" init="$o/init"
