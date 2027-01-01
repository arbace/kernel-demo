# ext4root.bash: kd_ext4root OUT MIB: Alpine's files (those of alp's own disk, bin/alpineimage) on an ext4 in the file OUT, by debugfs and mke2fs; nothing is mounted. Sourced after store.bash, by
# bin/boot-fs and bin/boot-ko tty.
kd_ext4root() {
  local t; t=$(mktemp -d "$1.XXXXXX")
  debugfs -R "rdump / $t" "$KERNEL_DEMO_WORK/alp/init/disk.img" > /dev/null 2>&1; rmdir "$t/lost+found"; [ -x "$t/bin/busybox" ] || { rm -rf "${t:?}"; echo "ext4root: no files from alp's disk" >&2; return 1; }
  rm -f "$1"; truncate -s "$2M" "$1"
  SOURCE_DATE_EPOCH=0 mke2fs -q -t ext4 -b 4096 -I 256 -m 0 -L alpine -U 6b64656d-6f00-4000-8000-000000000014 \
    -E hash_seed=6b64656d-6f00-4000-8000-000000000024,root_owner=0:0,lazy_itable_init=0,lazy_journal_init=0 -d "$t" "$1"
  rm -rf "${t:?}"
}
