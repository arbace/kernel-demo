#!/bin/sh
# The first program of bin/boot-disk2's boot, on B4's kernel: what the guest sees of the second disk, and that it can't be written.
export PATH=/sbin:/bin:/usr/sbin:/usr/bin
mount -t devtmpfs dev /dev; mount -t proc proc /proc; mount -t sysfs sys /sys
exec > /dev/console 2>&1
mkdir -p /new /two
for d in vda vdb; do echo "d: $d sectors $(cat /sys/block/$d/size) only read $(cat /sys/block/$d/ro)"; done
echo "d: digest $(sha256sum < /dev/vdb)"
mount -t ext2 -o rw /dev/vdb /two && echo "d: asked for writing, mounted $(sed -n 's,^/dev/vdb /two ext2 \(r[ow]\).*,\1,p' /proc/mounts), $(cat /two/word)"     # busybox takes ro when rw is refused
echo word > /two/word || echo "d: a file is refused"
echo word > /dev/vdb || echo "d: the device is refused"
umount /two; echo "d: digest again $(sha256sum < /dev/vdb)"
mount -t ext2 -o rw /dev/vda /new && echo word > /new/new && umount /new && echo "d: the first is written"
echo "d: the end"; poweroff -f
