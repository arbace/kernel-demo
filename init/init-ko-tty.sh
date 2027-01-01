#!/bin/sh
# The first program of `bin/boot-ko tty` (plan/MODULES-ALP.md): every module loaded, Alpine's files on an ext4 as the root by them, and a shell in it.
export PATH=/sbin:/bin:/usr/sbin:/usr/bin HOME=/ PS1='alpine \w # '
mount -t devtmpfs dev /dev; mount -t proc proc /proc; mount -t sysfs sys /sys
exec > /dev/console 2>&1
for m in mbcache ext2 virtio_blk $(cat /mod/more); do insmod /mod/$m.ko; done
mkdir -p /new; mount -t ext4 /dev/vda /new || { echo "no disk"; poweroff -f; }
mount -t tmpfs tmp /new/tmp; cp -r /mod /new/tmp/mod; for d in dev proc sys; do mount -o move /$d /new/$d; done
cat > /new/tmp/start <<'S'
exec < /dev/console > /dev/console 2>&1
sleep 0.3; echo; echo "$(uname -sr), $(wc -l < /proc/modules) modules in (lsmod), $(grep ' / ext4' /proc/mounts | cut -d' ' -f1-3) by them; a copy, gone at the end. To leave: exit"
(setsid cttyhack sh)
mount -o remount,ro / 2> /dev/null; sync; poweroff -f
S
exec switch_root /new /bin/sh /tmp/start
