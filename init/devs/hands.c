/* What only a hand on the machine can cause: interrupts that can't be masked, reports of a bad memory, the power button, keys, and cards, a processor and memory put in and taken out while all runs. init/devs/hands.py is the hand; without it each wait ends by itself. Ours. */
#include "devs.h"
#include <asm/termbits.h>
#define MC "/sys/devices/system/machinecheck/machinecheck0/"
#define CARD "/sys/bus/pci/devices/0000:01:00.0"
#define MEM_ "/sys/devices/system/memory/"
static long line_ = -1;
static void hand(const char *w) { if (line_ < 0) { line_ = node("/sys/class/tty/ttyS0", 0); sys(fcntl, line_, 4, 0L); static struct termios t; sys(ioctl, line_, TCGETS, &t); t.c_lflag &= ~(ICANON | ECHO); t.c_cc[VMIN] = 0; t.c_cc[VTIME] = 255; sys(ioctl, line_, TCSETS, &t); } s("hands: "); s(w); end(); char b; long r = 0; for (int i = 0; i < 40 && (r = sys(read, line_, &b, 1)) == 0; i++) ; tell("  done", r); }
static int there(const char *p) { long f = sys(openat, -100, p, 010000000, 0); if (f >= 0) sys(close, f); return f >= 0; }
static void till(const char *p, int want) { int i = 0; for (; i < 600 && there(p) != want; i++) nap(50); s("  "); s(p); s(want ? " came: " : " went: "); num(i < 600); end(); nap(150); /* its directory is still being filled */ }
static long count(const char *name) { read_all("/proc/interrupts"); for (char *p = text; *p;) { char *q = p; while (*q == ' ') q++; if (same(q, name, length(name))) { q += length(name); while (*q == ' ' || *q == ':') q++; long n = 0; while (*q >= '0' && *q <= '9') n = n * 10 + *q++ - '0'; return n; } while (*p && *p != '\n') p++; if (*p) p++; } return -1; }
static void more(const char *w, const char *name, long was) { tell(w, count(name) > was); }
void hands(void) {
  hand("nothing"); long n = count("NMI"); tell("NMIs before", n); hand("nmi"); nap(20); more("  one came", "NMI", n); path_("/proc/sys/kernel/unknown_nmi_panic", "0"); n = count("NMI"); hand("nmi"); nap(20); more("  another", "NMI", n);
  tree("/sys/devices/system/machinecheck/machinecheck0", 1, none_);
  hand("mce 0 1 0x9c00000000000135 0 0x12345000 0x86"); path_(MC "check_interval", "1"); nap(3000); path_(MC "check_interval", "0"); path_(MC "check_interval", "300");
  hand("mce 0 2 0x9400100000000e0f 0 0x2000 0"); path_(MC "ignore_ce", "1"); path_(MC "ignore_ce", "0"); path_(MC "cmci_disabled", "1"); path_(MC "cmci_disabled", "0"); path_(MC "print_all", "1"); path_(MC "bank2", "0"); path_(MC "bank2", "ffffffff"); path_(MC "trigger", "/none");
  look("/sys/firmware/acpi/interrupts/ff_pwr_btn"); hand("system_powerdown"); nap(100); look("/sys/firmware/acpi/interrupts/ff_pwr_btn");
  n = count("1:"); hand("sendkey a"); nap(300); more("a key", "1:", n); hand("sendkey shift-b"); nap(300); hand("sendkey caps_lock"); nap(300); hand("sendkey caps_lock"); nap(300); hand("sendkey alt-sysrq-h"); nap(300);
}
static void slots(const char *w) { s(w); end(); tree("/sys/bus/pci/slots", 2, none_); }
/* one slot, named 0 by ACPI's way and 1 by the port's own */
static const char *slot(const char *w) { static char b[80]; const char *d = there("/sys/bus/pci/slots/1") ? "/sys/bus/pci/slots/1/" : "/sys/bus/pci/slots/0/"; u64 n = length(d); memcpy(b, d, n); memcpy(b + n, w, length(w) + 1); return b; }
void plugged(void) {
  hand("nothing"); slots("slots"); hand("device_add virtio-rng-pci,bus=rp0,id=h0"); till(CARD, 1); look(CARD "/device"); nap(200); look(CARD "/resource"); slots("with a card"); hand("device_del h0"); till(CARD, 0); nap(1200); slots("without");
  hand("device_add virtio-net-pci,bus=rp0,id=h1,mac=52:54:00:00:00:07,romfile="); till(CARD "/driver", 1); nap(200); tree(CARD "/virtio0/net", 1, none_); hand("device_del h1"); till(CARD, 0); nap(1200);
  hand("device_add nvme,bus=rp0,id=h2,serial=ours"); till(CARD, 1); path_(CARD "/remove", "1"); till(CARD, 0); path_("/sys/bus/pci/rescan", "1"); till(CARD, 1); path_(slot("power"), "0"); till(CARD, 0); nap(1200); look(slot("power")); path_(slot("power"), "1"); nap(1500); look(slot("power")); path_(slot("attention"), "1"); path_(slot("attention"), "0");
}
void grown(void) {
  static const char P[] = "/sys/devices/system/cpu/cpu1"; hand("nothing"); look("/sys/devices/system/cpu/present"); look("/sys/devices/system/cpu/possible"); hand("device_add max-x86_64-cpu,id=c1,socket-id=1,die-id=0,module-id=0,core-id=0,thread-id=0"); till(P, 1); look("/sys/devices/system/cpu/present"); path_("/sys/devices/system/cpu/cpu1/online", "1"); look("/sys/devices/system/cpu/online");
  { u64 m = 2; tell("  on it", sys(sched_setaffinity, 0, 8, &m)); u32 c = 9; sys(getcpu, &c, 0, 0); tell("  this is processor", c); m = 1; sys(sched_setaffinity, 0, 8, &m); }
  tree("/sys/devices/system/cpu/cpu1/topology", 1, none_); path_("/sys/devices/system/cpu/cpu1/online", "0"); look("/sys/devices/system/cpu/online"); path_("/sys/devices/system/cpu/cpu1/online", "1"); hand("device_del c1"); till(P, 0); look("/sys/devices/system/cpu/present");
  look(MEM_ "block_size_bytes"); look(MEM_ "auto_online_blocks"); path_(MEM_ "auto_online_blocks", "offline"); hand("object_add memory-backend-ram,id=m1,size=256M"); hand("device_add pc-dimm,id=d1,memdev=m1"); till(MEM_ "memory32", 1);
  static const char *const no[] = { "node", 0 }; tree(MEM_ "memory32", 1, no); path_(MEM_ "memory32/state", "online_movable"); path_(MEM_ "memory33/state", "online_kernel"); path_(MEM_ "memory33/state", "online"); look(MEM_ "memory32/state"); look(MEM_ "memory33/state"); path_(MEM_ "memory32/state", "offline"); look(MEM_ "memory32/valid_zones"); path_(MEM_ "memory32/state", "online"); hand("device_del d1"); till(MEM_ "memory32", 0); hand("object_del m1");
}
void fatal(void) { hand("nothing"); s("the machine's end by a report that can't be mended"); end(); hand("mce 0 1 0xbe00000000000135 0x4 0x12345000 0x86"); nap(1000); s("  still here"); end(); }
