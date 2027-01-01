#!/bin/bash
# make.sh OUT: OUT/smp.cpio, the process 1 of init/smp with its module (inner/), as init/devs/make.sh and inner.sh make theirs: CLANG LLD KS KB KERNEL_DEMO_CC
set -eu; d=$(cd "$(dirname "$0")" && pwd); export PARTS_OF=$d; bash "$d/../devs/inner.sh" "$1/inner"; MODS= bash "$d/../devs/make.sh" "$1" races.ko="$1/inner/races.ko"; mv "$1/devs.cpio" "$1/smp.cpio"
