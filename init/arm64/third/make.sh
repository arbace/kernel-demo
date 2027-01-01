#!/bin/bash
# make.sh OUT: init, again, a32 and try, by the gcc in $GCC (arm64) and the clang and lld in $LLVM (32-bit ARM). An absolute OUT.
set -e; cd "$(dirname "$0")"; o=${1:?a directory}; mkdir -p "$o"; export TMPDIR="$o"
F="-std=gnu11 -O2 -Wall -Wno-unused -Wno-main -Wno-comment -Wno-misleading-indentation -ffreestanding -idirafter /usr/include -fno-stack-protector -fno-builtin -fno-pie -mgeneral-regs-only -nostdlib -static -no-pie -Wl,--build-id=none -Wl,-z,noexecstack -s"
"$GCC" $F again.c -o $o/again
P=$(ls *.c | grep -v -e again.c -e try.c -e init.c -e a32.c -e files.c)
"$GCC" $F try.c $P -o $o/try
"$GCC" $F init.c files.c $P -o $o/init
L=${LLVM:?the directory of clang and ld.lld, 23.1.5}
"$L/clang" --target=armv7a-linux-gnueabihf -mcpu=cortex-a15 -marm -mfpu=neon -std=gnu11 -O2 -Wall -Wno-unused -Wno-inline-asm -Wno-unused-command-line-argument -fomit-frame-pointer -ffreestanding -fno-stack-protector -fno-builtin -fno-pic -fno-unwind-tables -fno-asynchronous-unwind-tables -c a32.c -o $o/a32.o
"$L/ld.lld" -static --build-id=none -z noexecstack -s $o/a32.o -o $o/a32
