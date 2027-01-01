#!/bin/bash
# make.sh OUT: init and try, by the gcc in $GCC
set -eu; d=$(cd "$(dirname "$0")" && pwd); o=$1; mkdir -p "$o"
f="-std=gnu11 -O2 -Wall -Wno-unused -Wno-main -Wno-comment -ffreestanding -idirafter /usr/include -fno-stack-protector -fno-builtin -fno-pie -mgeneral-regs-only -nostdlib -static -no-pie -Wl,--build-id=none -Wl,-z,noexecstack -s"
p="$d/signals.c $d/futexes.c $d/polls.c $d/sockets.c"
"$GCC" $f "$d/try.c" $p -o "$o/try"
"$GCC" $f "$d/init.c" "$d/children.c" $p -o "$o/init"
