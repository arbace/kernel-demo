#!/bin/sh
# The first program of the boot `ko` (bin/boot-ko): the modules mbcache, ext2 and virtio_blk loaded, used by init/ko.c on two disks, refused to go while they are used, taken out and loaded again; all of it
# twice. A module's size is not said (the Rust's is another), nor how many a slab holds.
export PATH=/sbin:/bin:/usr/sbin:/usr/bin
mount -t devtmpfs dev /dev; mount -t proc proc /proc; mount -t sysfs sys /sys; mount -t tmpfs tmp /tmp
exec > /dev/console 2>&1
say() { sleep 0.1; echo "$@"; }     # after what the kernel says of the step before
mods() { echo "k: loaded:$(sort /proc/modules | while read -r n s u by state rest; do echo -n " $n used $u by $by $state;"; done)"; }
out() { rmmod $1 2> /tmp/e && say "k: $1 out" || say "k: $1 stays: $(cat /tmp/e)"; }
mkdir -p /new /two
for round in 1 2; do
  echo "k: round $round"
  insmod /mod/ext2.ko 2> /tmp/e || say "k: ext2 before mbcache: $(cat /tmp/e)"
  for m in mbcache ext2 virtio_blk; do insmod /mod/$m.ko && say "k: $m in"; done
  insmod /mod/ext2.ko 2> /tmp/e || say "k: ext2 again: $(cat /tmp/e)"
  mods; echo "k: disks: $(cd /sys/block && for d in vd*; do echo -n "$d $(cat $d/size) $(cat $d/ro) $(cat $d/queue/rotational) $(cat $d/queue/max_segments) $(cat $d/cache_type) [$(cat $d/serial 2> /dev/null)]; "; done)"
  echo "k: filesystems: $(grep -c ext2 /proc/filesystems) parameters: $(cd /sys/module/virtio_blk/parameters && grep . * | tr '\n' ' ')"
  (echo 'write through' > /sys/block/vda/cache_type) 2> /dev/null || echo "k: vda's cache stays as it is"
  /ko disk /dev/vda || echo "k: disk ended by $?"
  mount -t ext2 /dev/vda /new && say "k: vda is mounted"; mount -t ext2 -o ro /dev/vdb /two && say "k: vdb is mounted"
  mount -t ext2 /dev/vdb /two 2> /dev/null && say "k: twice"; mount -o remount,rw /two 2> /dev/null && say "k: vdb can be written" || say "k: vdb can't be written"
  mods; for m in mbcache ext2 virtio_blk; do out $m; done
  /ko files /new || echo "k: files ended by $?"
  (cd /two && echo "k: vdb: $(find . -type f | wc -l) files, $(find . -xdev -type f | sort | xargs sha256sum | sha256sum | cut -c1-16)")
  mount -o remount,ro /new && say "k: vda is read only"; touch /new/x 2> /dev/null || say "k: nothing written"; mount -o remount,rw,noatime,errors=remount-ro /new && say "k: $(grep /new /proc/mounts)"
  echo "round $round" > /new/kept.$round; mkdir /new/dir.$round
  umount /two && say "k: vdb is away"; umount /new && say "k: vda is away"; mods
  out mbcache; for m in ext2 mbcache virtio_blk; do out $m; done
  mods; echo "k: left: $(ls /dev/vd* 2> /dev/null | wc -l) disks, $(grep -c 'ext2\|virtio_blk' /proc/slabinfo) slabs, $(grep -c ext2 /proc/filesystems) filesystems, $(cat /proc/kallsyms | grep -c '\[ext2\]\|\[mbcache\]\|\[virtio_blk\]') names"
done
insmod /mod/virtio_blk.ko; insmod /mod/mbcache.ko; insmod /mod/ext2.ko; mount -t ext2 /dev/vda /new && say "k: kept: $(cat /new/kept.* | tr '\n' ' ') $(ls /new | tr '\n' ' ')"; umount /new && say "k: vda is away"
echo "k: a stop or a warning: $(dmesg | grep -c 'BUG\|WARNING\|Oops\|cut here')"
echo "k: the end"; poweroff -f
