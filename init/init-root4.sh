#!/bin/sh
# The first program of the boot `root` (bin/boot-fs): Alpine with its root on an ext4, whose modules are loaded first; then over to its /sbin/init, as init-alpine.sh does with an ext2.
export PATH=/sbin:/bin:/usr/sbin:/usr/bin
mount -t devtmpfs dev /dev; mount -t proc proc /proc; mount -t sysfs sys /sys
exec > /dev/console 2>&1
for m in mbcache crc16 jbd2 ext4 virtio_blk; do insmod /mod/$m.ko && echo "i: $m in"; done
mkdir -p /new; mount -t ext4 -o rw /dev/vda /new && { grep ' /new ' /proc/mounts; umount /proc /sys; exec switch_root /new /sbin/init; }
echo "i: no disk"; poweroff -f
