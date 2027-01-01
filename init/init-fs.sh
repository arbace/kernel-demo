#!/bin/sh
# The first program of the boot `fs` (bin/boot-fs): ext4 and jbd2 on a day's work. The kernel's line says FS=IMAGE STEP=1|2 and, for the count of the functions entered, COUNT=1. Step 1: init/fs.c's
# parts on the disk, all of it summed, mounted again and summed, then files held without a name when the power goes. Step 2, on what was left: the journal is replayed, all of it summed, much of it
# deleted. A line says nothing of times or places on the disk.
export PATH=/sbin:/bin:/usr/sbin:/usr/bin
mount -t devtmpfs dev /dev; mount -t proc proc /proc; mount -t sysfs sys /sys; mount -t tracefs trace /sys/kernel/tracing; mkdir -p /tmp /new; mount -t tmpfs tmp /tmp
exec > /dev/console 2>&1
T=/sys/kernel/tracing
for m in virtio_blk mbcache crc16 jbd2 ext4; do insmod /mod/$m.ko || echo "f: $m is not in"; done
if [ -n "$COUNT" ]; then
  grep ' [tT] .*\[\(ext4\|jbd2\)\]$' /proc/kallsyms | grep -v ' __pfx_\|\.cold\| \.\|init_module\|cleanup_module' | awk '{ m = substr($4, 2, length($4) - 2); if (!($1 in s)) { s[$1] = 1; n++; print n, $1, m, $3 } }' > /tmp/fn
  while read -r n a m f; do echo "p:e/f$n 0x$a" >> $T/kprobe_events || echo "c: unwatched $m $f"; done < /tmp/fn 2> /dev/null
  echo 1 > $T/events/e/enable; echo "c: watched $(grep -c . $T/kprobe_events) of $(grep -c . /tmp/fn)"
fi
sums() { # what every file holds, and what it is, by the first directory
  cd /new; for d in $(ls -A | sort | grep -v '^locked$'); do echo "f: $d: $(find $d | sort | while read -r x; do [ -d "$x" ] && stat -c '%n %F %a %u %g %h' "$x" || stat -c '%n %F %a %u %g %h %s %t %T' "$x"; done | sha256sum | cut -c1-16) $(find $d -type f | sort | xargs -r sha256sum | sha256sum | cut -c1-16) $(find $d -type l | sort | xargs -r -n 1 readlink | sha256sum | cut -c1-16)"; done; cd /
}
said() { dmesg | grep -i 'ext4\|jbd2\|vda\|BUG\|WARNING\|Oops\|cut here\|hung\|fortify' | grep -v 'Command line\|crng\|kprobe\|MMP interval' | sed 's/^\[ *[0-9.]*\] /f: kernel: /'; dmesg -c > /dev/null; }
at() { mount -t ext4 -o "$1" /dev/vda /new && echo 0 > /sys/fs/ext4/vda/msg_ratelimit_interval_ms && echo "f: mounted: $1" || echo "f: not mounted: $1"; }
again() { mount -o "remount,$1" /new 2> /dev/null && echo "f: now $1: $(grep ' /new ' /proc/mounts)" || echo "f: refused: $1"; }
run() { cd /new; /fs "$@" || echo "f: $1 ended by $?"; cd /; }
case $FS in
  day) E=again O=user_xattr,acl N=6000 B=4096 F=2000000 M=2500 L=320 G=131072 ;;
  old) O=data=journal N=5000 B=1024 F=5000 M=1200 L=24 G=65536 ;;
  odd) R=1 O=nodelalloc,user_xattr N=2000 B=4096 F=2000 M=900 L=24 G=32768 ;;
  bare) R=1 E=none O=user_xattr N=2000 B=4096 F=2000 M=900 L=24 G=32768 ;;
  fast) E=quick O=user_xattr N=2000 B=4096 F=2000 M=1500 L=40 G=32768 ;;
  wide) O=nodelalloc,journal_checksum N=3000 B=4096 F=2000000 M=1500 L=60 G=65536 ;;
esac
dmesg -c > /dev/null; dmesg -n 1
if [ "$STEP" = 1 ]; then
  at $O; echo 0 > /sys/fs/ext4/vda/msg_ratelimit_interval_ms     # (what is left out for its number goes by the clock)
  run names $N; run links; run words; run holes $B $F; run small; run many $M; run both; run marks; run large $L; run grow $G; said
  sync; sums
  for o in ro rw,commit=1 nobarrier barrier=1 noauto_da_alloc,auto_da_alloc=0 stripe=16 max_batch_time=1,min_batch_time=0 delalloc nodelalloc dioread_lock dioread_nolock data=ordered data=journal journal_ioprio=2 inode_readahead_blks=8 inode_readahead_blks=7 errors=continue errors=remount-ro nodiscard discard block_validity noblock_validity grpid nogrpid debug usrquota resuid=5 no_mbcache i_version nosuch=1 abort; do [ $o = abort ] || again $o; done
  for f in /proc/fs/ext4/vda/* /proc/fs/jbd2/*/* /sys/fs/ext4/vda/* /sys/fs/ext4/features/*; do cat $f > /tmp/o 2> /dev/null && [ -s /tmp/o ] && echo "f: told by ${f##*/}"; done | sort | uniq -c | sha256sum | cut -c1-16
  for w in mb_max_to_scan=100 mb_group_prealloc=64 inode_goal=20 reserved_clusters=100 max_writeback_mb_bump=64 msg_ratelimit_burst=11 nosuch=1; do (echo ${w#*=} > /sys/fs/ext4/vda/${w%%=*}) 2> /dev/null && echo "f: $w" || echo "f: refused: $w"; done
  said; umount /new && echo "f: away"
  at ro,noload; sums; umount /new; at $O,data_err=abort; sums; said
  if [ -n "$R" ]; then
    run odd $((G + 5000)); run sealed; run locked
    (cd /new; for n in 1 0; do dd if=/dev/zero of=swap$n bs=4096 count=512 seek=$((n * 512)) 2> /dev/null; chmod 600 swap$n; mkswap swap$n > /dev/null; swapon swap$n && { grep -c swap$n /proc/swaps; swapoff swap$n && echo "f: swapped on $n"; } || echo "f: no swap on $n"; done; rm swap0 swap1)
    [ $FS = bare ] || for n in 1 0 2; do run down $n; umount /new; at $O; cat /new/before; echo; rm /new/before; done
    said; umount /new; at $O; sums
  fi
  if [ -n "$COUNT" ]; then grep -c . /tmp/fn; umount /new; at $O; awk 'NR == FNR { f[$1] = $3 " " $4; next } $2 > 0 { sub(/^f/, "", $1); print "c: entered", f[$1] }' /tmp/fn $T/kprobe_profile; echo "c: the end"; fi
  [ "$E" != none ] || { umount /new; said; poweroff -f; }
  [ "$E" != again ] || echo 0 > /sys/fs/ext4/vda/reserved_clusters     # (so that the disk is full but for what is freed)
  run ${E:-open}
fi
at $O; said; sums; [ -z "$R" ] || run locked; [ ! -f /new/last ] || cat /new/last
cd /new; rm -rf fill many other files both held* quick/*1 never; find small links words -type f | sort | awk 'NR % 3 == 0' | xargs rm -f; echo "after" > after; cd /; sync; sums
umount /new && echo "f: away"; said
[ -z "$COUNT" ] || { at $O; echo test > /sys/fs/ext4/vda/trigger_fs_error; run links; umount /new; said; }       # (an error of the disk's: the last thing, for e2fsck would tell of it)
[ -z "$COUNT" ] || awk 'NR == FNR { f[$1] = $3 " " $4; next } $2 > 0 { sub(/^f/, "", $1); print "c: entered", f[$1] }' /tmp/fn $T/kprobe_profile
echo "f: the end"; poweroff -f
