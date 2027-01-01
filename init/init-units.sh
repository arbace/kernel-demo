#!/bin/sh
# The first program of the boot `units` (bin/boot-units, plan/PROGRAMS.md): the modules of init-alpine.sh, the disk, and init/units.c's parts, each
# a process of its own, or those that UNITS= names on the kernel's command line, which hands it to this program: `acpi` is the shell's, below.
# A part's end is told when it isn't 0. Then the machine is turned off, or halted where it has no switch.
export PATH=/sbin:/bin:/usr/sbin:/usr/bin
mount -t devtmpfs dev /dev; mount -t proc proc /proc; mount -t sysfs sys /sys
exec > /dev/console 2>&1
say() { sleep 0.1; echo "$@"; }     # after what the kernel says of the step before
echo "u: unpacked: $(cat /seg/* | tr '\n' ' ')"
for m in mbcache ext2 virtio_blk; do insmod /mod/$m.ko && say "u: $m in"; done
if [ "$UNITS" = modules ]; then       # those of plan/alp.modules, and a disk with ext4 in place of ext2
  for m in $(cat /mod/more); do insmod /mod/$m.ko || echo "u: $m is not in"; done; echo "u: $(wc -l < /proc/modules) modules"
  mkdir -p /new; mount -t tmpfs tmp /tmp; mount -t tracefs trace /sys/kernel/tracing; mount -t cgroup2 cgroup /sys/fs/cgroup
  mount -t ext4 /dev/vda /new && say "u: the disk is mounted"; mkswap /new/swap > /dev/null
  for p in zram mapped algs ext4 latency tuns xfrm; do /units $p || echo "u: $p ended by $?"; done
  umount /new && say "u: the disk is away"; echo "u: the end"; poweroff -f
fi
if [ "$UNITS" = more ]; then          # init/more.c's parts; and a module that is signed, one that was changed since, one that is not signed
  for m in lz4_compress zram crc16 jbd2 ext4; do insmod /mod/$m.ko || echo "u: $m is not in"; done
  mkdir -p /new; mount -t tmpfs tmp /tmp; mount -t tracefs trace /sys/kernel/tracing; mount -t cgroup2 cgroup /sys/fs/cgroup
  t=/sys/kernel/tracing d=/sys/bus/platform/drivers/virtio-mmio; echo 1 > $t/events/dev/enable; echo virtio-mmio.0 > $d/unbind; ls /dev/vda; echo virtio-mmio.0 > $d/bind; echo 0 > $t/events/dev/enable
  say "u: what the disk's driver holds: given back $(grep -c 'virtio-mmio.0 RE[LM]' $t/trace) taken $(grep -c 'virtio-mmio.0 ADD' $t/trace)"; echo > $t/trace
  mount -t ext4 /dev/vda /new && say "u: the disk is mounted"
  for m in changed/tun signed/tun; do insmod /mod/$m.ko && say "u: $m is in, its marks: $(cat /sys/module/tun/taint)"; done; echo "u: zram's marks: $(cat /sys/module/zram/taint)"
  echo "u: a crash's head: $(cat /sys/kernel/crash_elfcorehdr_size /sys/kernel/kexec/crash_elfcorehdr_size 2> /dev/null | tr '\n' ' ')"
  for p in blocks texts letters book threads rings counts lost verdicts frames certs askings spaces paths tables sleeps; do /units $p || echo "u: $p ended by $?"; done
  umount /new && say "u: the disk is away"; echo "u: the end"; poweroff -f
fi
mkdir -p /new; mount -t tmpfs tmp /tmp; mount -t ext2 -o rw /dev/vda /new && say "u: the disk is mounted"
acpi() { # what the kernel made of kdvmm's tables (vmm/acpi.go): the devices, the test device's answers, its resources, the event it rang
  echo "units: acpi"
  cd /sys/bus/acpi/devices
  for d in *; do echo "$d: $(cat $d/path 2> /dev/null) hid $(cat $d/hid 2> /dev/null) uid $(cat $d/uid 2> /dev/null) status $(cat $d/status 2> /dev/null) $(cat $d/description 2> /dev/null)"; done
  cd /sys/bus/pnp/devices
  for d in *; do echo "$d: $(cat $d/id) $(cat $d/resources | tr '\n' ' ') options $(cat $d/options | wc -c)"; done
  cd /sys/firmware/acpi
  echo "tables: $(for t in tables/*; do [ ! -f $t ] || echo "${t#tables/} $(wc -c < $t)"; done | tr '\n' ' ')"
  echo "the event 1: $(cat interrupts/gpe01)"
  echo disable > interrupts/gpe01; echo "off: $(cat interrupts/gpe01)"; echo enable > interrupts/gpe01; echo "on: $(cat interrupts/gpe01)"; echo clear > interrupts/gpe01 || echo "clear is refused"; echo 0 > interrupts/gpe01 || echo "0 is refused"; echo "none: $(cat interrupts/gpe01)"
  echo "sci: $(cat interrupts/sci) not: $(cat interrupts/sci_not) error: $(cat interrupts/error)"
  grep -h . /sys/devices/system/cpu/cpu0/cpuidle/state*/name /sys/power/state /sys/power/mem_sleep 2> /dev/null | tr '\n' ' '; echo
  cat /proc/iomem | grep -iE 'KDEM|acpi|pnp' ; cat /proc/ioports | grep -iE 'acpi|pnp'
  cd /
}
mount -t tracefs trace /sys/kernel/tracing; mount -t cgroup2 cgroup /sys/fs/cgroup
mkswap /new/swap > /dev/null
for p in ${UNITS:-net netlink int80 files memory process keys landlock uring bpf trace kexec}; do [ $p = acpi ] && { acpi; continue; }; /units $p || echo "u: $p ended by $?"; done
rm -f /new/swap; umount /new && say "u: the disk is away"
echo "u: the end"; poweroff -f
