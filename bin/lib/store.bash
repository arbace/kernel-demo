# The demo's locations, resolved once for every script of bin/ (sourced after it sets $repo; never /root hard-coded):
#   ARBACE              Arbace's checkout (github.com/arbace/arbace). Default: the nearest directory above this clone that
#                       is an Arbace checkout (a clone kept inside Arbace's .tmp/), else ../arbace beside this clone.
#   KERNEL_DEMO_STORE   the shared store of pinned inputs and work (never committed): the kernel's tarball and tree under
#                       src/, the host packages under hosttools/, the reference VMM's build under vmm/, the builds and boots
#                       under work/. Default: $ARBACE/.tmp/kernel-demo.
#   KERNEL_DEMO_GO      the Go toolchain that builds the reference VMM: TamaGo's go1.27.1, as Arbace pins it
#                       ($ARBACE_GOROOT/bin/go, else /root/tamago-go's sibling of Arbace's checkout: $(dirname $ARBACE)/tamago-go).
#                       Never the host's go.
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
# KERNEL_DEMO_RESOLVE_ONLY=1: the locations alone, nothing made (bin/demo check, which reads only the committed records)
if [ "${KERNEL_DEMO_RESOLVE_ONLY:-}" = 1 ]; then return 0; fi
mkdir -p "$KERNEL_DEMO_STORE"
if [ -z "${TMPDIR:-}" ]; then
  export TMPDIR=$KERNEL_DEMO_STORE/tmp
fi
mkdir -p "$TMPDIR"

# edn_str FILE KEY: the string value of the first :KEY "..." in FILE.
edn_str() { sed -n "s/.*:$2 \"\\([^\"]*\\)\".*/\\1/p" "$1" | head -1; }
# edn_num FILE KEY: the number value of the first :KEY N in FILE.
edn_num() { sed -n "s/.*:$2 \\([0-9][0-9]*\\).*/\\1/p" "$1" | head -1; }
