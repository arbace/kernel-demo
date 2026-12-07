# The host packages of pin/hosttools.edn on the kernel build's paths (sourced after bin/lib/store.bash). Sets PATH,
# BISON_PKGDATADIR and KD_HOSTFLAGS (make's HOSTCFLAGS and HOSTLDFLAGS) from the store's hosttools/root, which bin/fetch
# unpacks. Nothing is installed.
ht=$KERNEL_DEMO_STORE/hosttools/root
[ -x "$ht/usr/bin/flex" ] && [ -x "$ht/usr/bin/bison" ] && [ -f "$ht/usr/include/libelf.h" ] \
  || { echo "hosttools: $ht is not unpacked (bin/fetch)" >&2; exit 1; }
export PATH=$ht/usr/bin:$PATH
export BISON_PKGDATADIR=$ht/usr/share/bison
KD_HOSTFLAGS=("HOSTCFLAGS=-I$ht/usr/include" "HOSTLDFLAGS=-L$ht/usr/lib")
unset ht
