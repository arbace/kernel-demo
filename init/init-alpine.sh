#!/bin/sh
# The first program of Alpine's own kernel (bin/emulate-alpine), from an initramfs of Alpine's busybox: the three modules without which that kernel
# has no disk and no ext2, the disk mounted, and over to its /sbin/init.
export PATH=/sbin:/bin:/usr/sbin:/usr/bin
mount -t devtmpfs dev /dev; mount -t proc proc /proc; mount -t sysfs sys /sys
exec > /dev/console 2>&1
echo "i: $(busybox | head -n 1 | cut -d' ' -f1,2) on $(uname -r)"
for m in mbcache ext2 virtio_blk; do insmod /mod/$m.ko && echo "i: $m in"; done
mkdir -p /new; mount -t ext2 -o rw /dev/vda /new && { echo "i: the disk is mounted"; umount /proc /sys; exec switch_root /new /sbin/init; }
echo "i: no disk"; echo "i: the end"; poweroff -f
