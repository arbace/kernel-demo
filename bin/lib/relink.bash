# kd_link TREE OUT [OBJECT...]: TREE's vmlinux linked again by its own source's script, called with the arguments that TREE's build recorded
# (sourced after store.bash; bin/compare). OUT absolute; the objects stand behind TREE's last one. TREE is read, never written: the script
# runs in a directory of links to it, OUT.d. What is to be different is told to it by the tools it is given:
#   nm      KD_SYMS=VMLINUX: that image's names in that order at this link's own addresses (bin/lib/syms_like.py), so that the table of symbols has the same
#           size, a program that reads the names reads the same in both, and the kernel finds an address's name;
#           where the kernel asks for its system calls' names as it starts (CONFIG_FTRACE_SYSCALLS), sorted by its own addresses
#   shell   for the table of types (BTF): KD_SYMS's image's, else TREE's, as it stands there, with its numbers for .BTF_ids; no address is in either
#   cc      as, for the table of symbols, which includes nothing
# Debugging information and relocations are left out.
kd_link() {
  local t=$1 o=$2 d=$2.d f like=${KD_SYMS:-$1/vmlinux} st order=; shift 2
  ! grep -q '^CONFIG_FTRACE_SYSCALLS=y' "$t/.config" || order=by-address
  local -a cmd
  [ -f "$t/.vmlinux.unstripped.cmd" ] || { echo "relink: $t: no record of how it was linked" >&2; return 1; }
  mapfile -t cmd < <(python3 -I -c 'import shlex, sys
for w in shlex.split(open(sys.argv[1]).readline().split(":=", 1)[1].split(";")[0]): print(" ".join(x for x in w.split() if x not in ("--emit-relocs", "--discard-none")))' "$t/.vmlinux.unstripped.cmd")
  [ ${#cmd[@]} = 5 ] && [ -f "${cmd[0]}" ] || { echo "relink: $t: linked by a command this doesn't know: ${cmd[*]}" >&2; return 1; }
  rm -rf "${d:?}" && mkdir -p "$d/init" "$d/.kd" || return 1
  for f in "$t"/* "$t"/.vmlinux.export.o; do case ${f##*/} in init | vmlinux | vmlinux.unstripped | vmlinux.map | System.map) ;; *) ln -s "$f" "$d/" ;; esac; done
  ln -s "$t"/init/* "$d/init/"
  if [ $# -gt 0 ]; then rm "$d/init/version-timestamp.o" && ld -r -o "$d/init/version-timestamp.o" "$t/init/version-timestamp.o" "$@" || return 1; fi
  : > "$d/.kd/names"; [ -z "${KD_SYMS:-}" ] || nm -n "$KD_SYMS" | sed -f "${cmd[0]%/*}/mksysmap" > "$d/.kd/names"
  cat > "$d/.kd/nm" <<X
#!/bin/bash
if [ "\$1" = -n ] && [ -s .kd/names ] && [[ \$2 != *.o ]]; then
  nm -n "\$2" | sed -f "${cmd[0]%/*}/mksysmap" > .kd/own && exec python3 -I "$repo/bin/lib/syms_like.py" .kd/own .kd/names $order
fi
exec nm "\$@"
X
  cat > "$d/.kd/shell" <<X
#!/bin/bash
[[ \$1 == */gen-btf.sh ]] || exec bash "\$@"
objcopy -O binary --only-section=.BTF "$like" .kd/btf && objcopy -O binary --only-section=.BTF_ids "$like" "\$2.BTF_ids" || exit 1
printf '.section .BTF,"a",@progbits\n.incbin ".kd/btf"\n' > .kd/btf.s && exec as -o "\$2.btf.o" .kd/btf.s
X
  printf '#!/bin/bash\nexec as "${@:2}"\n' > "$d/.kd/cc"; chmod +x "$d"/.kd/{nm,shell,cc}
  st=0; (cd "$d" && env SRCARCH=x86 srctree="${cmd[0]%/scripts/*}" objtree=. KBUILD_LDS=arch/x86/kernel/vmlinux.lds KBUILD_VMLINUX_LIBS="lib/lib.a arch/x86/lib/lib.a" \
    MAKE=true NM=.kd/nm CC=.kd/cc CONFIG_SHELL=.kd/shell RESOLVE_BTFIDS=tools/bpf/resolve_btfids/resolve_btfids KBUILD_VERBOSE= WARN_ON_UNUSED_TRACEPOINTS= NOSTDINC_FLAGS= LINUXINCLUDE= \
    KBUILD_CPPFLAGS= KBUILD_AFLAGS= KBUILD_AFLAGS_KERNEL= KALLSYMS_EXTRA_PASS= bash "${cmd[0]}" "${cmd[1]}" "${cmd[2]}" "${cmd[3]} --strip-debug" vmlinux) > "$o.log" 2>&1 || st=$?
  grep '^syms_like' "$o.log" | tail -n 1
  [ $st = 0 ] && mv "$d/vmlinux" "$o" || { tail -n 3 "$o.log" >&2; echo "relink: $t: the source's link script failed" >&2; return 1; }
  rm -rf "${d:?}" "$o.log"
}
