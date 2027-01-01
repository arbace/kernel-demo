#!/bin/bash
# later-make.sh small | fifth | sixth | devices | network | guest | protected OUT: OUT/NAME.cpio, a program for bin/arm64-round (pin/arm64-round.tsv).
# devices (with its ACPI tables and flash bank, tables.py), network, guest and protected: by the clang in $CLANG and the ld.lld in $LLD; with 23.1.5 they are the pinned archives byte for byte. small, fifth and sixth: by a gcc for arm64 in $GCC
# (the pinned archives: Alpine's 15.2.0 on arm64, with that system's own headers; not made again on x86-64). $INC: the kernel's exported headers, `make ARCH=arm64 headers_install INSTALL_HDR_PATH=DIR` in the tree that bin/fetch brings, then DIR/include.
set -eu; export LC_ALL=C; d=$(cd "$(dirname "$0")" && pwd); n=$1 o=$(realpath -m "$2"); w=$o/$n; mkdir -p "$w"; export TMPDIR="$w"; more=()
g=(-std=gnu11 -O2 -Wall -Wno-unused -Wno-main -Wno-comment -Wno-misleading-indentation -ffreestanding -idirafter "${INC:-/usr/include}" -fno-stack-protector -fno-builtin -fno-pie -mgeneral-regs-only -nostdlib -static -no-pie -Wl,--build-id=none -Wl,-z,noexecstack -s)
f=(-std=gnu11 -Wall -Wno-unused -Wno-unsequenced -Wno-misleading-indentation -Wno-c23-extensions -Wno-int-conversion -ffreestanding -fno-stack-protector -fno-builtin -fno-pie -fno-vectorize -fno-slp-vectorize -fno-unwind-tables -fno-asynchronous-unwind-tables)
quiet=(); for x in gnu missing-braces address-of-packed-member empty-body incompatible-pointer-types-discards-qualifiers cpp '#warnings'; do quiet+=("-Wno-$x"); done
cd "$d/$n"
case $n in
  small) "$GCC" -std=gnu11 -O2 -ffreestanding -fno-stack-protector -fno-builtin -mgeneral-regs-only -nostdlib -static -no-pie -Wl,--build-id=none -s init.c -o "$w/init" ;;
  fifth) "$GCC" -mno-outline-atomics "${g[@]}" say.c -o "$w/say"; more=(say="$w/say")
    "$GCC" -mno-outline-atomics "${g[@]}" init.c logs.c $(ls *.c | grep -v -e '^say.c' -e try.c -e init.c -e logs.c) -o "$w/init" ;;
  sixth) "$GCC" -mno-outline-atomics "${g[@]}" say.c -o "$w/say"; more=(say="$w/say"); "$GCC" -mno-outline-atomics "${g[@]}" $(ls *.c | grep -v '^say.c') -o "$w/init" ;;
  devices) python3 -I tables.py "$w"; "$CLANG" --target=aarch64-linux-gnu "${f[@]}" -O2 -mgeneral-regs-only -iquote "$d/fourth" --embed-dir="$w" -c init.c -o "$w/init.o"; "$LLD" -static --build-id=none -z noexecstack -s "$w/init.o" -o "$w/init" ;;
  network | guest | protected) p=(); for u in *.c; do p+=("$w/$u.o")
      "$CLANG" --target=aarch64-linux-gnu "${f[@]}" "${quiet[@]}" -O1 -mgeneral-regs-only -nostdinc -iquote "$d/inc" -isystem "$d/inc" -isystem "${INC:?the exported headers of the kernel}" -D__user= -D__force= -D__bitwise= -c "$u" -o "$w/$u.o"; done
    "$LLD" -static --build-id=none -z noexecstack -s "${p[@]}" -o "$w/init"
    if [ "$n" = network ]; then more=(arm="$w/arm"); "$CLANG" --target=armv7a-linux-gnueabi -marm -O1 -ffreestanding -fno-builtin -nostdinc -fno-stack-protector -fno-pie -c arm/arm.c -o "$w/arm.o"; "$LLD" -static --build-id=none -s "$w/arm.o" -o "$w/arm"; fi ;;
  *) sed -n 2p "$0" >&2; exit 2 ;;
esac
python3 -I "$d/mkcpio.py" "$o/$n.cpio" init="$w/init" "${more[@]}"
