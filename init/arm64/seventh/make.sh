#!/bin/bash
# make.sh OUT [ID...]: OUT/init and OUT/seventh.cpio, by the gcc in $GCC and the ld in $LD (arm64's; x86-64's with M= in place of -mgeneral-regs-only) and the kernel's exported headers in $INC; the table by programs.py from $SEED and $N. With IDs: their logs in full too.
set -eu; d=$(cd "$(dirname "$0")" && pwd); o=$1; shift; mkdir -p "$o"; export TMPDIR=$o
$GCC -std=gnu11 -O2 -Wall -Wno-unused -Wno-main -Wno-parentheses -Wno-sequence-point -Wno-misleading-indentation -ffreestanding "-idirafter${INC:-/usr/include}" -fno-stack-protector -fno-builtin -fno-pie ${M--mgeneral-regs-only} -c "$d/init.c" -o "$o/init.o"
$LD -static --build-id=none -z noexecstack -s "$o/init.o" -o "$o/init"
[ -n "${KEEP_TABLE:-}" ] || python3 -I "$d/programs.py" "$o/table" "${SEED:-1}" "${N:-600}" > "$o/programs.txt"
more=(); if [ $# -gt 0 ]; then python3 -I -c 'import sys,struct; open(sys.argv[1],"wb").write(b"".join(struct.pack("<I",int(x)) for x in sys.argv[2:]))' "$o/dump" "$@"; more=(dump="$o/dump"); fi
python3 -I "$d/../mkcpio.py" "$o/seventh.cpio" init="$o/init" table="$o/table" "${more[@]}"
