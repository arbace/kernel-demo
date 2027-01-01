# The demo's locations, resolved once for every script of bin/ (sourced after it sets $repo; never /root hard-coded):
#   ARBACE              Arbace's checkout (github.com/arbace/arbace). Default: the nearest directory above this clone that
#                       is an Arbace checkout (a clone kept inside Arbace's .tmp/), else ../arbace beside this clone.
#   KERNEL_DEMO_STORE   the shared store of pinned inputs and work (never committed): the kernel's tarball and tree under
#                       src/, the reference VMM's build under vmm/, the builds and boots
#                       under work/VERSION/, VERSION the pinned kernel's. Default: $ARBACE/.tmp/kernel-demo.
#   KERNEL_DEMO_GO      the Go toolchain that builds the reference VMM: TamaGo's go1.27.1, as Arbace pins it
#                       ($ARBACE_GOROOT/bin/go, else the sibling of Arbace's checkout: $(dirname $ARBACE)/tamago-go).
#                       Never the host's go.
# Refused with one line, nothing set and nothing made, unless $repo is the absolute path of the checkout this file is in (a copy without .git counts: bin/demo
# makes one). With $repo unset the places below were //arbace/.tmp/..., and twice directories were made there (2026-12-26 and -27). test/store-test
case ${repo-} in
  '') _why="\$repo is ${repo+empty}${repo-unset}" ;;
  /*) if [ "$repo" -ef / ]; then _why="\$repo is / ($repo)"
      elif [ ! "$repo/bin/lib/store.bash" -ef "${BASH_SOURCE[0]}" ] || [ ! -f "$repo/pin/linux.edn" ]; then _why="\$repo ($repo) is not the checkout this file is in"
      else _why=; fi ;;
  *) _why="\$repo ($repo) is not absolute" ;;
esac
if [ -n "$_why" ]; then echo "store.bash: refused: $_why; set repo to the checkout's absolute path before sourcing it" >&2; unset _why; return 1; fi
unset _why
if [ -z "${ARBACE:-}" ]; then
  d=$(cd "$repo/.." && pwd)
  while [ "$d" != / ]; do
    if [ -x "$d/bin/arbace-go" ] && [ -d "$d/arbace" ] && [ -e "$d/.git" ]; then ARBACE=$d; break; fi
    d=$(dirname "$d")
  done
  [ -n "${ARBACE:-}" ] || ARBACE=$(cd "$repo/.." && pwd)/arbace
  unset d
fi
export ARBACE
export KERNEL_DEMO_STORE=${KERNEL_DEMO_STORE:-$ARBACE/.tmp/kernel-demo}
if [ -z "${KERNEL_DEMO_GO:-}" ]; then
  if [ -n "${ARBACE_GOROOT:-}" ]; then KERNEL_DEMO_GO=$ARBACE_GOROOT/bin/go
  else KERNEL_DEMO_GO=$(dirname "$ARBACE")/tamago-go/bin/go; fi
fi
export KERNEL_DEMO_GO
# edn_str FILE KEY: the string value of the first :KEY "..." in FILE.
edn_str() { sed -n "s/.*:$2 \"\\([^\"]*\\)\".*/\\1/p" "$1" | head -1; }
# edn_num FILE KEY: the number value of the first :KEY N in FILE.
edn_num() { sed -n "s/.*:$2 \\([0-9][0-9]*\\).*/\\1/p" "$1" | head -1; }
# What the pins say of the subject (pin/linux.edn, pin/alpine.edn), for every script; no script names a version:
#   KERNEL_DEMO_VERSION   the pinned Linux
#   KERNEL_DEMO_TREE      the source tree every build reads: the archive's with Alpine's patches applied (bin/fetch), in src/
#   KERNEL_DEMO_WORK      the builds and boots of that version
#   KERNEL_DEMO_STAMP     KBUILD_BUILD_TIMESTAMP: the day of the pinned release
KERNEL_DEMO_VERSION=$(edn_str "$repo/pin/linux.edn" version)
KERNEL_DEMO_STAMP=$(edn_str "$repo/pin/linux.edn" released)
KERNEL_DEMO_TREE=$KERNEL_DEMO_STORE/src/linux-$(edn_str "$repo/pin/alpine.edn" version)
KERNEL_DEMO_WORK=$KERNEL_DEMO_STORE/work/$KERNEL_DEMO_VERSION
export KERNEL_DEMO_VERSION KERNEL_DEMO_STAMP KERNEL_DEMO_TREE KERNEL_DEMO_WORK
# KERNEL_DEMO_RESOLVE_ONLY=1: the locations alone, nothing made (bin/demo check, which reads only the committed records)
if [ "${KERNEL_DEMO_RESOLVE_ONLY:-}" = 1 ]; then return 0; fi
mkdir -p "$KERNEL_DEMO_STORE"
if [ -z "${TMPDIR:-}" ]; then
  export TMPDIR=$KERNEL_DEMO_STORE/tmp
fi
mkdir -p "$TMPDIR"

# kd_cc: KERNEL_DEMO_MAKEVARS, what every make of the kernel is given: the C compiler (KERNEL_DEMO_CC), and no pahole and no rustc, whose
# versions Kconfig would else write into the configuration from whatever the host has (neither is used: no BTF, no CONFIG_RUST). The
# compiler is gcc at Arbace's pin (bin/lib/repr-c/gcc-pin.bash: the apks of tools/gcc/, extracted, never installed), refused when its
# tree is not taken. The host's own gcc, which follows apk upgrade, builds the host's tools alone (HOSTCC).
kd_cc() {
  local root=$ARBACE
  . "$ARBACE/bin/lib/repr-c/gcc-pin.bash"
  gcc_pin_taken || { echo "kernel-demo: $(gcc_pin_why)" >&2; return 1; }
  KERNEL_DEMO_CC=$(gcc_pin_home)/bin/gcc
  KERNEL_DEMO_MAKEVARS="CC=$KERNEL_DEMO_CC PAHOLE=no-pahole RUSTC=no-rustc"
  export KERNEL_DEMO_CC KERNEL_DEMO_MAKEVARS
}

# kd_disktools: the host's mke2fs and e2fsck are pin/disktools.edn's, else refused by name (bin/diskimage, bin/alpineimage)
kd_disktools() {
  local p inst bad=0
  inst=$(apk list --installed 2>"$TMPDIR/disktools.err" | cut -d' ' -f1)
  for p in $(sed -n '/:apk \[/,/\]/p' "$repo/pin/disktools.edn" | grep -o '"[^"]*"' | tr -d '"'); do
    grep -qxF "$p" <<< "$inst" || { echo "kernel-demo: $p (pin/disktools.edn) is not installed" >&2; bad=1; }
  done
  return $bad
}
