/* A seventh process 1 for an arm64 kernel, for machines with devices: the hot-plug slot, a device taken out and found again, its ROM, /dev/iommu, other drivers on one serial card, a second console, memory that is taken out,
   what the firmware's tables and the device tree brought, the machine's own monitor behind a serial port (a card put in while we run, errors reported by the firmware). Any other process than 1 says so and ends: it touches nothing.
   No line holds an address, a time or a count that varies. A refusal is printed as its number (-22 is EINVAL). Ours; the interfaces are those of the uapi headers, the manual pages and Documentation/ABI. */
#include "abi.h"
#define LIMIT 60000
enum { N_getdents64 = 61, N_lseek = 62, N_pread64 = 67, N_symlinkat = 36, N_readlinkat = 78, N_faccessat = 48, N_sync = 81, N_fsync = 82 };
u64 hwcap, hwcap2;
static u8 page[8 * 4096] __attribute__((aligned(65536)));                 /* memory to map, always at the same place */

/* names of a directory in order, one line */
static char names[512][64]; static int count;
static int before(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (u8)*a < (u8)*b; }
static int starts(const char *a, const char *w) { while (*w) if (*a++ != *w++) return 0; return 1; }
static long ls(const char *d) {
  static u8 b[32768]; long f = file(d, 040000), n; count = 0; if (f < 0) return f;
  while ((n = sys(getdents64, f, b, sizeof b)) > 0) for (long i = 0; i < n;) { u16 l = *(u16 *)(b + i + 16); char *w = (char *)b + i + 19; i += l; if (*w == '.' || count == 512 || length(w) > 63) continue;
    int k = count++; while (k && before(w, names[k - 1])) { memcpy(names[k], names[k - 1], 64); k--; } memcpy(names[k], w, length(w) + 1); }
  sys(close, f); return count;
}
static void list(const char *d) { long n = ls(d); s(d); s(":"); if (n < 0) put(' '), num(n); for (int i = 0; i < n; i++) put(' '), s(names[i]); end(); }
/* a file's text, its lines joined by " | "; at most 900 bytes */
static void shown(const char *p) { long n = read_all(p); s(p); s(": "); if (n < 0) num(n); else for (long i = 0; i < n && i < 900; i++) if (text[i] == '\n') { if (i + 1 < n) s(" | "); } else put(text[i] < 32 ? ' ' : text[i]); end(); }
static char path[8][256];
static const char *join_(int k, const char **a) { char *o = path[k]; while (*a) { const char *w = *a++; while (*w) *o++ = *w++; } *o = 0; return path[k]; }
#define J(k, ...) join_(k, (const char *[]){ __VA_ARGS__, 0 })
static void show_all(const char *d, ...) { __builtin_va_list a; __builtin_va_start(a, d); const char *w; while ((w = __builtin_va_arg(a, const char *))) shown(J(7, d, "/", w)); __builtin_va_end(a); }
static int there(const char *p) { return !sys(faccessat, -100, p, 0, 0); }
static long write_to(const char *p, const char *w) { long r = say(p, w); nap(30); s("write "); s(w); s(" to "); s(p); s(": "); if (r >= 0) s("through"); else num(r); end(); return r; }
static const char *driver_of(const char *bus, const char *dev) { static char b[256]; long n = sys(readlinkat, -100, J(6, "/sys/bus/", bus, "/devices/", dev, "/driver"), b, 255); if (n < 0) return "none"; b[n] = 0; char *w = b; for (char *q = b; *q; q++) if (*q == '/') w = q + 1; return w; }
static void devices(const char *bus) { static char keep[128][64]; long n = ls(J(5, "/sys/bus/", bus, "/devices")); if (n > 128) n = 128; for (int i = 0; i < n; i++) memcpy(keep[i], names[i], 64);
  s("devices on "); s(bus); s(": "); num(n); end(); for (int i = 0; i < n; i++) { const char *w = driver_of(bus, keep[i]); if (same(w, "none", 5)) continue; s("  "); s(keep[i]); s(" "); s(w); end(); } }
/* the PCI device with this vendor and device, "0x1b36 0x0002" */
static char slot_[64]; static const char *card(const char *v, const char *d) { long n = ls("/sys/bus/pci/devices"); slot_[0] = 0; for (int i = 0; i < n; i++) { const char *b = "/sys/bus/pci/devices/"; if (read_all(J(6, b, names[i], "/vendor")) < 1 || !starts(text, v)) continue; if (read_all(J(6, b, names[i], "/device")) < 1 || !starts(text, d)) continue; memcpy(slot_, names[i], 64); break; } return slot_; }

static void begin(void) {
  tell("devtmpfs, tracefs, debugfs, pstore", sys(mount, "dev", "/dev", "devtmpfs", 0, 0), sys(mount, "tracefs", "/sys/kernel/tracing", "tracefs", 0, 0), sys(mount, "debugfs", "/sys/kernel/debug", "debugfs", 0, 0), sys(mount, "pstore", "/sys/fs/pstore", "pstore", 0, 0));
  list("/sys/kernel/tracing/events/dev"); list("/sys/kernel/tracing/events/iommu");
  if (there("/sys/kernel/tracing/events/dev")) write_to("/sys/kernel/tracing/events/dev/enable", "1"); if (there("/sys/kernel/tracing/events/iommu")) write_to("/sys/kernel/tracing/events/iommu/enable", "1");
  shown("/sys/module/devres/parameters/log"); list("/sys/fs/pstore"); shown("/sys/fs/pstore/dmesg-erst-7");
  { /* two wishes for a short sleep of the processors, and what the kernel then holds to: the smaller, and the other again when that one goes */
    long a = file("/dev/cpu_dma_latency", 02), b = file("/dev/cpu_dma_latency", 02); int v[4] = { -1, -1, -1, -1 }, x = 400, y = 90; if (a >= 0 && b >= 0) { sys(pread64, a, &v[0], 4, 0); sys(write, a, &x, 4); sys(pread64, a, &v[1], 4, 0); sys(write, b, &y, 4); sys(pread64, a, &v[2], 4, 0); sys(close, b); sys(pread64, a, &v[3], 4, 0); }
    tell("latency: files, none asked, 400, 90 too, 90 gone", L(a < 0 ? a : 0), L(b < 0 ? b : 0), L(v[0]), L(v[1]), L(v[2]), L(v[3])); if (a >= 0) sys(close, a); }
}
static void brought(void) {
  list("/sys/firmware/acpi/tables"); list("/sys/bus/acpi/devices"); devices("platform"); devices("pnp"); devices("pci"); devices("pci_express"); devices("virtio"); devices("serial"); devices("serial-base"); devices("nd");
  list("/sys/bus/pci/slots"); list("/sys/class/tty"); list("/sys/class/iommu"); list("/sys/class/misc"); list("/sys/class/edac"); list("/sys/class/gpio"); list("/sys/class/regulator"); list("/sys/class/thermal"); list("/sys/class/block"); list("/sys/class/graphics"); list("/sys/class/drm"); list("/sys/class/rtc"); list("/sys/class/watchdog"); list("/sys/class/bdi");
  list("/sys/kernel/debug"); list("/sys/kernel/debug/apei"); list("/sys/kernel/debug/clk"); shown("/sys/kernel/debug/clk/clk_summary"); list("/sys/kernel/debug/pinctrl"); list("/sys/kernel/debug/irq/domains"); list("/sys/kernel/debug/regulator"); shown("/proc/mdstat"); shown("/proc/fb");
}
static void power(void) {
  static char w[8][64]; long n = ls("/sys/class/power_supply"); tell("power supplies", n); if (n > 8) n = 8; for (int i = 0; i < n; i++) memcpy(w[i], names[i], 64);
  for (int i = 0; i < n; i++) { const char *d = J(0, "/sys/class/power_supply/", w[i]); shown(J(1, d, "/uevent")); show_all(d, "type", "online", "status", "capacity", "energy_now", "power_now", "voltage_now", "technology", "manufacturer", "alarm", 0L); if (there(J(1, d, "/alarm"))) { write_to(path[1], "250000"); shown(path[1]); write_to(path[1], "words"); } }
}
static void speeds(void) {
  const char *c = "/sys/devices/system/cpu/cpu0/cpufreq", *a = "/sys/devices/system/cpu/cpu0/acpi_cppc"; list(a); show_all(a, "highest_perf", "nominal_perf", "lowest_perf", "lowest_nonlinear_perf", "lowest_freq", "nominal_freq", "reference_perf", "wraparound_time", "feedback_ctrs", 0L);
  list(c); show_all(c, "scaling_driver", "scaling_governor", "scaling_available_governors", "scaling_min_freq", "scaling_max_freq", "cpuinfo_min_freq", "cpuinfo_max_freq", "cpuinfo_transition_latency", "freqdomain_cpus", "related_cpus", "auto_select", 0L);
  if (there(c)) { shown(J(1, c, "/cpuinfo_cur_freq")); write_to(J(0, c, "/scaling_max_freq"), "900000"); shown(path[0]); write_to(J(0, c, "/scaling_governor"), "powersave"); shown(path[0]); write_to(path[0], "performance"); shown(path[0]); write_to(path[0], "no such"); }
  shown("/sys/devices/system/cpu/cpufreq/boost"); list("/sys/devices/system/cpu/cpu0/cpuidle"); shown("/sys/devices/system/cpu/cpuidle/current_driver"); shown("/sys/devices/virtual/dmi/id/modalias"); shown("/sys/class/dmi/id/product_name"); shown("/sys/class/dmi/id/chassis_type");
}
static u32 kind(u32 n) { return 0x3b00 | n; }
static long io(long f, u32 n, void *p) { return sys(ioctl, f, kind(n), p); }
struct map_ { u32 size, flags, ioas, zero; u64 va, len, iova; }; struct unmap_ { u32 size, ioas; u64 iova, len; }; struct copy_ { u32 size, flags, dst, src; u64 len, to, from; }; struct range { u64 first, last; };
static void iommu(void) {
  long f = file("/dev/iommu", 02); tell("open /dev/iommu", L(f < 0 ? f : 0)); if (f < 0) return; long r; u8 *p = page;
  struct { u32 size, id, pad; u16 op, zero; u64 v; } dummy; struct opt { u32 size, what; u16 op, zero; u32 id; u64 v; } o = { sizeof o, 0, 1, 0, 0, 9 };
  r = io(f, 0x87, &o); tell("how pages are counted, asked", r, L(o.v)); o.op = 0; o.v = 1; r = io(f, 0x87, &o); tell("counted by process", r); o.v = 7; r = io(f, 0x87, &o); tell("counted by 7", r); o.v = 0; io(f, 0x87, &o);
  struct { u32 size, flags, id; } al = { 12, 0, 0 }; r = io(f, 0x81, &al); u32 a = al.id; tell("a space", r, a); al.flags = 1; r = io(f, 0x81, &al); tell("a space with flags", r); al.flags = 0; r = io(f, 0x81, &al); u32 b = al.id; tell("a second space", r, b);
  al.size = 8; tell("a space, struct too short", io(f, 0x81, &al)); struct { u32 size, flags, id; u32 more; } big = { 16, 0, 0, 5 }; tell("a space, more than it knows", io(f, 0x81, &big)); tell("a space, no memory", io(f, 0x81, 8));
  o.op = 0; o.v = 1; tell("the way of counting, too late", io(f, 0x87, &o)); o.what = 9; tell("an option nobody knows", io(f, 0x87, &o));
  static struct range rs[8]; struct { u32 size, id, n, zero; u64 to, align; } q = { sizeof q, a, 0, 0, L(rs), 0 }; r = io(f, 0x84, &q); tell("ranges, no room", r, q.n); q.n = 8; r = io(f, 0x84, &q); tell("ranges", r, q.n, L(q.align)); s("the first: "); hex(rs[0].first); put(' '); hex(rs[0].last); end(); q.id = 99; tell("ranges of no space", io(f, 0x84, &q));
  for (int i = 0; i < 8; i++) p[i * 4096] = i + 1;
  struct map_ m = { sizeof m, 6, a, 0, L(p), 4096, 0 }; r = io(f, 0x85, &m); s("a page mapped: "); num(r); s(", at "); hex(m.iova); end(); u64 first = m.iova;
  m.len = 4 * 4096; m.va = L(p) + 4096; r = io(f, 0x85, &m); s("four pages: "); num(r); s(", at "); hex(m.iova); end();
  m.flags = 7; m.iova = 0x100000; m.va = L(p); m.len = 8 * 4096; tell("eight at a place of ours", io(f, 0x85, &m)); tell("the same again", io(f, 0x85, &m)); m.iova = 0x100800; tell("not at a page", io(f, 0x85, &m)); m.iova = 0x200000; m.va = L(p) + 100; m.len = 5000; tell("part of a page", io(f, 0x85, &m));
  m.flags = 1; tell("neither read nor written", io(f, 0x85, &m)); m.flags = 8; tell("a flag nobody knows", io(f, 0x85, &m)); m.flags = 7; m.len = 0; tell("nothing", io(f, 0x85, &m)); m.len = -1UL; tell("too much", io(f, 0x85, &m)); m.len = 4096; m.va = -4096UL; m.iova = 0x400000; tell("beyond memory's end", io(f, 0x85, &m)); m.va = L(p); m.ioas = 77; tell("in no space", io(f, 0x85, &m)); m.zero = 1; m.ioas = a; tell("the empty field not empty", io(f, 0x85, &m)); m.zero = 0;
  struct copy_ c = { sizeof c, 7, b, a, 2 * 4096, 0x300000, 0x101000 }; tell("two pages copied to the second", io(f, 0x83, &c)); c.flags = 6; c.to = 0; c.len = 4096; c.from = first; r = io(f, 0x83, &c); s("one more, anywhere: "); num(r); s(", at "); hex(c.to); end(); c.from = 0x900000; tell("copied from nothing", io(f, 0x83, &c)); c.src = 55; tell("copied from no space", io(f, 0x83, &c)); c.src = a; c.from = 0x101000; c.dst = 56; tell("copied to no space", io(f, 0x83, &c));
  struct { u32 size, flags, ioas; int fd; u64 start, len, iova; } mf = { sizeof mf, 7, a, 0, 0, 4 * 4096, 0x500000 }; long mem = sys(memfd_create, "seventh", 0); sys(ftruncate, mem, 65536); mf.fd = mem; tell("four pages of a file", io(f, 0x8f, &mf)); mf.iova = 0x600000; mf.start = 65536; tell("of a file, beyond its end", io(f, 0x8f, &mf)); mf.start = 0; mf.fd = f; tell("of a file that is none", io(f, 0x8f, &mf));
  static struct range want[2] = { { 0x100000, 0x7fffff }, { 0x10000000, 0x1fffffff } }; struct { u32 size, id, n, zero; u64 from; } aw = { sizeof aw, b, 2, 0, L(want) }; tell("only these places in the second", io(f, 0x82, &aw)); aw.id = a; tell("in the first, which has others", io(f, 0x82, &aw)); want[1].first = 0x200000; aw.id = b; tell("places one over the other", io(f, 0x82, &aw));
  m.ioas = b; m.flags = 6; m.va = L(p); m.len = 4096; m.iova = 0; r = io(f, 0x85, &m); s("in the second, where it may: "); num(r); s(", at "); hex(m.iova); end(); m.flags = 7; m.iova = 0x900000; tell("in the second, where it may not", io(f, 0x85, &m));
  struct opt h = { sizeof h, 1, 1, 0, a, 9 }; r = io(f, 0x87, &h); tell("large pages, asked", r, L(h.v)); h.op = 0; h.v = 0; tell("large pages off, with pages there", io(f, 0x87, &h)); h.v = 1; tell("large pages on", io(f, 0x87, &h)); h.v = 3; tell("large pages 3", io(f, 0x87, &h));
  struct unmap_ u = { sizeof u, a, 0x101000, 4096 }; tell("a part taken out", io(f, 0x86, &u)); u.iova = 0x100000; u.len = 8 * 4096; r = io(f, 0x86, &u); tell("the whole", r, L(u.len)); r = io(f, 0x86, &u); tell("again", r); u.iova = 0; u.len = -1UL; r = io(f, 0x86, &u); tell("all of the first", r, L(u.len)); u.ioas = 66; tell("of no space", io(f, 0x86, &u));
  struct { u32 size, zero; } cp = { 8, 0 }; tell("the pages to this process", io(f, 0x92, &cp));
  struct { u32 size, flags, id, fd; } q1 = { 16, 0, 0, 0 }; r = io(f, 0x8e, &q1); tell("a queue for faults", r, q1.id); if (!r) { static u8 e[256]; sys(fcntl, q1.fd, 4, 04000); tell("  read, too little room", sys(read, q1.fd, e, 7)); tell("  read", sys(read, q1.fd, e, 200)); struct { int fd; short want, got; } pf = { q1.fd, 5, 0 }; ts_t z = ms(0); r = sys(ppoll, &pf, 1, &z, 0, 8); tell("  asked if there's something", r, pf.got); e[0] = 1; e[4] = 0; tell("  an answer nobody waits for", sys(write, q1.fd, e, 8)); tell("  half an answer", sys(write, q1.fd, e, 5)); struct { u32 size, id; } d1 = { 8, q1.id }; tell("  destroyed while open", io(f, 0x80, &d1)); sys(close, q1.fd); tell("  destroyed", io(f, 0x80, &d1)); }
  q1.flags = 4; tell("a queue with flags", io(f, 0x8e, &q1));
  /* what needs a device: each refused by its own unit */
  static u8 ans[256]; struct { u32 size, flags, dev, len; u64 to; u32 t; u8 l, z[3]; u64 caps; } hi = { sizeof hi, 0, 44, 64, L(ans), 0 }; tell("a device's hardware, of none", io(f, 0x8a, &hi)); hi.flags = 8; tell("  with flags", io(f, 0x8a, &hi)); hi.flags = 0; hi.dev = a; tell("  of a space", io(f, 0x8a, &hi));
  struct { u32 size, flags, dev, pt, out, z, type, len; u64 data; u32 fault, z2; } ha = { sizeof ha, 0, 44, a, 0, 0, 0, 0, 0, 0, 0 }; tell("a page table for no device", io(f, 0x89, &ha)); ha.flags = 64; tell("  with flags", io(f, 0x89, &ha)); ha.flags = 0; ha.type = 2; tell("  with a type and no data", io(f, 0x89, &ha));
  struct { u32 size, flags, id, z; } sd = { 16, 1, a, 0 }; tell("dirty pages followed in what is no page table", io(f, 0x8b, &sd)); sd.flags = 6; tell("  with flags", io(f, 0x8b, &sd)); struct { u32 size, id, flags, z; u64 iova, len, ps, data; } gd = { sizeof gd, a, 0, 0, 0, 4096, 4096, L(ans) }; tell("  read", io(f, 0x8c, &gd)); gd.flags = 6; tell("  read with flags", io(f, 0x8c, &gd));
  struct { u32 size, id; u64 data; u32 type, el, en, z; } iv = { sizeof iv, 44, L(ans), 0, 16, 1, 0 }; tell("made invalid, of none", io(f, 0x8d, &iv)); iv.id = a; tell("  of a space", io(f, 0x8d, &iv));
  struct { u32 size, flags, type, dev, pt, out, len, z; u64 data; } va = { sizeof va, 0, 1, 44, 45, 0, 0, 0, 0 }; tell("a guest's own, no device", io(f, 0x90, &va)); va.flags = 1; tell("  with flags", io(f, 0x90, &va)); va.flags = 0; va.type = 0; tell("  of no type", io(f, 0x90, &va)); struct { u32 size, v, dev, out; u64 id; } vd = { sizeof vd, 44, 45, 0, 1 }; tell("a guest's device, of none", io(f, 0x91, &vd)); vd.id = 1UL << 40; tell("  a number too large", io(f, 0x91, &vd));
  struct { u32 size, flags, v, type, deep, id, fd, z; } ve = { sizeof ve, 0, 44, 1, 16, 0, 0, 0 }; tell("a guest's events, of none", io(f, 0x93, &ve)); ve.type = 0; tell("  of no type", io(f, 0x93, &ve)); struct { u32 size, flags, v, type, index, out; u64 iova, len; } hq = { sizeof hq, 0, 44, 1, 0, 0, 0x1000, 4096 }; tell("a guest's queue, of none", io(f, 0x94, &hq)); hq.len = 0; tell("  with nothing in it", io(f, 0x94, &hq));
  struct { u32 size, flags, id, z; u64 iova, len, out; } np = { sizeof np, 0, a, 0, 0x1000, 0, 0 }; tell("where a page really lies", io(f, 0x95, &np)); r = sys(mmap, 0, 4096, 3, 1, f, 0); tell("the file mapped", L(r < 0 && r > -4096 ? r : 0)); tell("a call after the last", io(f, 0x9f, &np)); tell("the wrong direction", sys(ioctl, f, 0xc0003b81u, &np)); tell("read, write on it", sys(read, f, ans, 8), sys(write, f, ans, 8));
  /* the old calls of VFIO on the same file */
  tell("vfio: version", io(f, 100, 0)); for (int i = 0; i < 12; i++) tell("vfio: extension", i, io(f, 101, (void *)L(i))); tell("vfio: a kind before there's a space", io(f, 102, (void *)3)); struct { u32 size, id; u16 op, z; } vs = { 12, 0, 0, 0 }; tell("vfio: its space asked, none yet", io(f, 0x88, &vs)); vs.op = 1; vs.id = b; tell("vfio: the second is its space", io(f, 0x88, &vs)); vs.id = 99; tell("vfio: no space", io(f, 0x88, &vs)); vs.op = 0; r = io(f, 0x88, &vs); tell("vfio: asked", r, vs.id == b); vs.op = 5; tell("vfio: a wish nobody knows", io(f, 0x88, &vs));
  tell("vfio: coherent", io(f, 101, (void *)4)); struct { u32 argsz, flags; u64 va, iova, size; } vm = { 32, 3, L(p), 0x400000, 4 * 4096 }; tell("vfio: mapped", io(f, 113, &vm)); tell("vfio: mapped again", io(f, 113, &vm)); vm.flags = 32; tell("vfio: mapped, a flag nobody knows", io(f, 113, &vm)); vm.flags = 3; vm.argsz = 8; tell("vfio: mapped, too short", io(f, 113, &vm)); tell("vfio: mapped from nowhere", io(f, 113, 8));
  static struct { u32 argsz, flags; u64 ps; u32 caps, z; u8 more[1024]; } vi; vi.argsz = 24; r = io(f, 112, &vi); tell("vfio: told, no room", r, vi.argsz, vi.flags, vi.caps); s("  pages of "); hex(vi.ps); end(); vi.argsz = sizeof vi; r = io(f, 112, &vi); tell("vfio: told", r, vi.argsz, vi.flags, vi.caps); for (u32 at_ = vi.caps, i = 0; at_ && at_ < 900 && i < 4; i++) { u8 *k = (u8 *)&vi + at_; tell("  a part: kind, version, first number", *(u16 *)k, *(u16 *)(k + 2), *(u32 *)(k + 8)); at_ = *(u32 *)(k + 4); }
  tell("vfio: the old kind", io(f, 102, (void *)1)); tell("vfio: the second kind", io(f, 102, (void *)3)); tell("vfio: kind 9", io(f, 102, (void *)9)); struct { u32 argsz, flags; u64 iova, size; } vu = { 24, 0, 0x401000, 4096 }; r = io(f, 114, &vu); tell("vfio: the middle taken out", r, L(vu.size)); vu.iova = 0x400000; vu.size = 4 * 4096; r = io(f, 114, &vu); tell("vfio: the rest", r, L(vu.size)); vu.flags = 2; vu.iova = 0; vu.size = 0; r = io(f, 114, &vu); tell("vfio: all", r, L(vu.size)); vu.iova = 1; tell("vfio: all, with a place", io(f, 114, &vu)); vu.flags = 1; tell("vfio: with dirty pages", io(f, 114, &vu)); tell("vfio: dirty pages", io(f, 117, &vu)); tell("vfio: a call nobody knows", io(f, 120, &vu)); vs.op = 2; tell("vfio: its space forgotten", io(f, 0x88, &vs));
  struct { u32 size, id; } d = { 8, a }; tell("the first destroyed", io(f, 0x80, &d)); tell("again", io(f, 0x80, &d)); d.id = b; tell("the second", io(f, 0x80, &d)); d.id = 0; tell("number 0", io(f, 0x80, &d));
  al.size = 12; al.flags = 0; io(f, 0x81, &al); m.ioas = al.id; m.flags = 7; m.iova = 0x1000; m.len = 4096; m.va = L(p); tell("a third with a page, left open", io(f, 0x85, &m)); tell("closed", sys(close, f)); long sum = 0; for (int i = 0; i < 8; i++) sum += p[i * 4096]; tell("our pages after all that", sum);
}
static void rom(void) {
  const char *c = card("0x1af4", "0x1000"); s("the net card: "); s(c); end(); if (!*c) return; const char *p = J(0, "/sys/bus/pci/devices/", c, "/rom"); static u8 b[4096]; long f = file(p, 02); tell("its ROM opened", L(f < 0 ? f : 0)); if (f < 0) return;
  tell("read, not allowed yet", sys(read, f, b, 64)); tell("allowed", sys(write, f, "1", 1)); long n = 0, k; u32 sum = 0; int first[3] = { 0 }; long at_ = 0; while ((k = sys(pread64, f, b, 4096, at_)) > 0) { if (!at_) first[0] = b[0], first[1] = b[1], first[2] = b[2]; for (long i = 0; i < k; i++) sum = sum * 31 + b[i]; at_ += k; }
  tell("read: the end, bytes, first two, a sum", k, at_, first[0], first[1], sum); tell("forbidden again", sys(write, f, "0", 1)); tell("read", sys(pread64, f, b, 64, 0)); sys(close, f);
  shown(J(1, "/sys/bus/pci/devices/", c, "/class")); shown(J(1, "/sys/bus/pci/devices/", c, "/current_link_speed")); n = read_all(J(1, "/sys/bus/pci/devices/", c, "/config")); tell("its configuration, bytes", n);
}
static void slots(void) {
  const char *d = "/sys/bus/pci/slots/1", *c = card("0x1af4", "0x1044"); static char w[64]; memcpy(w, c, 64); list(d); show_all(d, "address", "power", "attention", "latch", "adapter", "max_bus_speed", "cur_bus_speed", 0L); s("the card in it: "); s(w); end(); if (!there(d)) return;
  const char *p = J(0, d, "/power"); static char port[64]; memcpy(port, card("0x1b36", "0x000c"), 64); show_all(J(2, "/sys/bus/pci/devices/", port), "current_link_speed", "max_link_speed", "current_link_width", "secondary_bus_number", "reset_method", "power_state", 0L);
  write_to(J(2, "/sys/bus/pci/devices/", port, "/power/control"), "on");                  /* a sleeping port tells nobody that a card came */
  write_to(J(1, d, "/attention"), "1"); shown(path[1]); write_to(path[1], "0"); write_to(p, "7"); write_to(p, "1");
  write_to(p, "0"); int gone_ = UNTIL(!there(J(3, "/sys/bus/pci/devices/", w)), 10000); tell("the card is gone", gone_); show_all(d, "power", "adapter", 0L); write_to(p, "0"); write_to(p, "1"); shown(p); list("/sys/bus/pci/devices"); devices("virtio");
}
/* the machine's monitor at the other end of a serial port: one line, and the first answer that isn't an event */
static long mon = -1; static char got[8192];
static int ask(const char *what, const char *line_) {
  if (mon < 0) return -1; u64 n = length(line_), at_ = 0; while (at_ < n) { long k = sys(write, mon, line_ + at_, n - at_); if (k > 0) at_ += k; else nap(10); }
  sys(write, mon, "\n", 1); long lim = now_ms() + 15000; long m = 0; int r = -1;
  while (now_ms() < lim && r < 0) { long k = sys(read, mon, got + m, 1); if (k <= 0) { nap(10); continue; } if (got[m] == '\n' || m > 8000) { got[m] = 0; if (starts(got, "{\"return\"")) r = 1; else if (starts(got, "{\"error\"")) r = 0; m = 0; } else m++; }
  nap(300); s("monitor, "); s(what); s(": "); s(r == 1 ? "through" : r == 0 ? got : "no answer"); end(); return r;
}
static const u8 proc_[] = {
#embed "proc.cper"
}, mem_[] = {
#embed "mem.cper"
};
static char cmd[4096]; static void error_(const char *w, const u8 *b, u64 n) {
  char *o = cmd; const char *h = "{\"execute\":\"inject-ghes-v2-error\",\"arguments\":{\"cper\":\""; while (*h) *o++ = *h++; static const char a[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  for (u64 i = 0; i < n; i += 3) { u32 v = b[i] << 16 | (i + 1 < n ? b[i + 1] << 8 : 0) | (i + 2 < n ? b[i + 2] : 0); *o++ = a[v >> 18]; *o++ = a[v >> 12 & 63]; *o++ = i + 1 < n ? a[v >> 6 & 63] : '='; *o++ = i + 2 < n ? a[v & 63] : '='; } h = "\"}}"; while (*h) *o++ = *h++; *o = 0; ask(w, cmd); nap(500);
}
static void monitor(void) {
  static char w[64] = ""; long n = ls("/sys/class/virtio-ports"); for (int i = 0; i < n; i++) if (read_all(J(1, "/sys/class/virtio-ports/", names[i], "/name")) > 0 && starts(text, "monitor")) memcpy(w, names[i], 64);
  s("a port called monitor: "); s(*w ? w : "none"); end(); if (!*w) return; mon = file(J(0, "/dev/", w), 04002); tell("opened", L(mon < 0 ? mon : 0));
  ask("begins", "{\"execute\":\"qmp_capabilities\"}");
  if (ask("a card into the slot", "{\"execute\":\"device_add\",\"arguments\":{\"driver\":\"virtio-rng-pci\",\"bus\":\"rp1\",\"id\":\"card2\"}}") == 1) {
    int c = UNTIL(*card("0x1af4", "0x1044"), 20000); tell("the card is found", c); UNTIL(0, 500); show_all("/sys/bus/pci/slots/1", "power", "adapter", 0L); s("its driver: "); s(driver_of("pci", slot_)); end();
    static char was[64]; memcpy(was, slot_, 64); write_to(J(0, "/sys/bus/pci/devices/", was, "/remove"), "1"); tell("taken out", !there(J(1, "/sys/bus/pci/devices/", was))); write_to("/sys/bus/pci/rescan", "1"); tell("found again", there(J(1, "/sys/bus/pci/devices/", was))); s("its driver: "); s(driver_of("pci", was)); end();
    ask("the card out again, by its button", "{\"execute\":\"device_del\",\"arguments\":{\"id\":\"card2\"}}"); c = UNTIL(!there(J(1, "/sys/bus/pci/devices/", was)), 20000); tell("the card is gone", c); }
  ask("room for memory", "{\"execute\":\"object-add\",\"arguments\":{\"qom-type\":\"memory-backend-ram\",\"id\":\"m2\",\"size\":134217728}}"); long had = ls("/sys/devices/system/memory");
  if (ask("memory put in", "{\"execute\":\"device_add\",\"arguments\":{\"driver\":\"pc-dimm\",\"memdev\":\"m2\",\"id\":\"dimm2\"}}") == 1) { int c = UNTIL(ls("/sys/devices/system/memory") > had, 10000); tell("the memory is found", c); list("/sys/bus/memory/devices"); }
  if (there("/sys/bus/platform/drivers/GHES")) { error_("an error of memory and of a card", mem_, sizeof mem_); error_("an error of a processor", proc_, sizeof proc_); }
  sys(close, mon);
}
static void memory(void) {
  static char w[64][64]; long n = ls("/sys/bus/memory/devices"); if (n > 64) n = 64; for (int i = 0; i < n; i++) memcpy(w[i], names[i], 64); tell("pieces of memory", n);
  for (int i = 0; i < n; i++) if (read_all(J(0, "/sys/bus/memory/devices/", w[i], "/state")) > 0 && starts(text, "offline")) { shown(J(1, "/sys/bus/memory/devices/", w[i], "/valid_zones")); write_to(path[0], "online_movable"); shown(path[0]); write_to(path[0], "offline"); shown(path[0]); }
  n = ls("/sys/bus/acpi/devices"); static char d[8][64]; int k = 0; for (int i = 0; i < n && k < 8; i++) if (starts(names[i], "PNP0C80")) memcpy(d[k++], names[i], 64);
  for (int i = 0; i < k; i++) { show_all(J(0, "/sys/bus/acpi/devices/", d[i]), "status", "path", "hid", 0L); write_to(J(1, path[0], "/eject"), "1"); nap(1000); shown(J(1, path[0], "/status")); } list("/sys/bus/memory/devices");
}
static void again(void) {
  const char *c = card("0x1af4", "0x1002"); static char w[64]; memcpy(w, c, 64); s("the balloon: "); s(w); end(); if (!*w) return; const char *p = J(0, "/sys/bus/pci/devices/", w);
  write_to(J(1, p, "/enable"), "1"); shown(J(1, p, "/enable")); write_to(J(1, p, "/reset"), "1"); shown(J(1, p, "/reset_method")); write_to(J(1, p, "/remove"), "1"); tell("still there", there(p)); write_to("/sys/bus/pci/rescan", "1"); tell("there again", there(p)); write_to("/sys/bus/pci/rescan", "2"); s("its driver: "); s(driver_of("pci", w)); end();
}
/* one card, driver after driver: each asks what it is given and refuses in its own way, or takes it */
static void line_(const char *w) {
  long f = file("/dev/ttyS0", 04402); tell("ttyS0", L(f < 0 ? f : 0)); if (f >= 0) { static struct { u32 in, out, con, loc; u8 rest[44]; } t; tell("  its settings", sys(ioctl, f, 0x5401, &t)); t.out &= ~1; t.con = 0x18b2; tell("  115200, eight bits", sys(ioctl, f, 0x5402, &t)); long k = 0; for (int i = 0; i < 20; i++) k += sys(write, f, w, length(w)); tell("  written", k); tell("  all out", sys(ioctl, f, 0x5409, 1)); int ml = 0; long r = sys(ioctl, f, 0x5415, &ml); tell("  its lines", r, ml); static struct { int type, line; u32 port; int irq, flags; u8 rest[128]; } se; r = sys(ioctl, f, 0x541e, &se); tell("  its kind", r, se.type, se.line); tell("  closed", sys(close, f)); }
}
static void serials(void) {
  if (there("/sys/bus/platform/drivers/of_serial") && same(driver_of("platform", "6150000.serial"), "of_serial", 10)) line_("uuuuuuuu");                /* registers in flash: a letter is a command there, u a harmless one */
  const char *c = card("0x1b36", "0x0002"); static char w[64]; memcpy(w, c, 64); s("the serial card: "); s(w); s(" "); s(driver_of("pci", w)); end(); if (!*w) return;
  line_("seventh on pci-serial\n");
  static const char *const other[] = { "exar_serial", "mxpcie8250", "8250_mxpcie", "pericom8250", "8250_pericom", "serial" }; const char *dev = J(0, "/sys/bus/pci/devices/", w); list("/sys/bus/pci/drivers");
  for (u64 i = 0; i < sizeof other / sizeof *other; i++) { if (!there(J(1, "/sys/bus/pci/drivers/", other[i]))) continue; if (there(J(2, dev, "/driver"))) write_to(J(2, dev, "/driver/unbind"), w); say(J(2, dev, "/driver_override"), other[i]); write_to(J(2, "/sys/bus/pci/drivers/", other[i], "/bind"), w); s("  now "); s(driver_of("pci", w)); end(); }
  devices("serial-base");
}
static void consoles(void) {
  static const char *const p[] = { "/dev/hvc0", "/dev/hvc1" }; for (int i = 0; i < 2; i++) { long f = file(p[i], 0402); s(p[i]); s(": "); num(f < 0 ? f : 0); end(); if (f < 0) continue; long k = 0, r; for (int j = 0; j < 100; j++) k += (r = sys(write, f, "seventh behind the console\n", 27)) > 0 ? r : 0; tell("  written", k); struct { u16 r, c, x, y; } ws = { 0 }; r = sys(ioctl, f, 0x5413, &ws); tell("  its window", r, ws.r, ws.c); tell("  all out", sys(ioctl, f, 0x5409, 1)); tell("  closed", sys(close, f)); }
  shown("/proc/consoles");
}
/* memory that stays, from the device tree: libnvdimm's regions, then the same memory by the driver with labels */
static void nd(const char *d, const char *w, ...) { __builtin_va_list a; __builtin_va_start(a, w); do shown(J(7, "/sys/bus/nd/devices/", d, "/", w)); while ((w = __builtin_va_arg(a, const char *))); __builtin_va_end(a); }
static long ndw(const char *d, const char *w, const char *v) { return write_to(J(7, "/sys/bus/nd/devices/", d, "/", w), v); }
/* What libnvdimm's workers bring after a bind. Two of its answers are chance and stay as they fell: namespace0.1, the next namespace's seed, is made only if region0 knew its first seed before namespace0.0 was through its probe, and the seed of the
   block tables is btt0.1 if that probe had borrowed number 0 just then. So the names as they are and the seeds' names go out behind the word "chance: "; what must hold in every kernel stands without it: the names that are no seeds, and that each seed is in the list. */
enum { KEPT = 700 }; static char at_once[KEPT], soon[KEPT], late[KEPT], seed_[2][64];
static void keep(char *to) { long n = ls("/sys/bus/nd/devices"); int k = 0; for (int i = 0; i < n; i++) { u64 l = length(names[i]); if (k + l + 2 > KEPT) break; to[k++] = ' '; memcpy(to + k, names[i], l); k += l; } to[k] = 0; }
/* is the word W one of LIST's, " a b c" */
static int among(const char *list, const char *w) { u64 l = length(w); for (; *list; list++) if (*list == ' ' && starts(list + 1, w) && (list[l + 1] == ' ' || !list[l + 1])) return 1; return 0; }
/* first the seeds, then the list: a seed is named before a worker brings it */
static void look(void) { static const char *const w[] = { "namespace_seed", "btt_seed" }; for (int i = 0; i < 2; i++) { long n = read_all(J(7, "/sys/bus/nd/devices/region0/", w[i])); int k = 0; if (n > 0) while (k < 63 && text[k] > ' ') { seed_[i][k] = text[k]; k++; } seed_[i][k] = 0; } keep(late); }
static int brought_(void) { return *seed_[0] && *seed_[1] && among(late, seed_[0]) && among(late, seed_[1]); }
static void chance(const char *w, int turn, const char *when, const char *what) { s("chance: "); s(w); if (turn) num(turn); s(when); s(":"); s(what); end(); }
static void told(const char *w, int turn, const char *when) {
  chance(w, turn, when, late); s("chance: "); s(w); if (turn) num(turn); s(when); s(", the seeds: "); s(seed_[0]); put(' '); s(seed_[1]); end();
  s(w); if (turn) num(turn); s(when); s(", no seeds:"); for (const char *q = late; *q;) { const char *e = q + 1; while (*e && *e != ' ') e++; if (!starts(q, " btt0.") && !(starts(q, " namespace0.") && !(q[12] == '0' && e == q + 13))) while (q < e) put(*q++); q = e; }
  s("; both seeds are in the list: "); s(brought_() ? "yes" : "NO"); s("; pmem0 is a disk: "); s(there("/sys/class/block/pmem0") ? "yes" : "NO"); end();
}
static void again_and_again(const char *w) {
  nap(100); look(); told("the list", 0, " after 100 ms"); nap(900); look(); told("the list", 0, " after 1 s"); nd("region0", "pfn_seed", "dax_seed", 0L);
  for (int turn = 1; turn <= 10; turn++) {                                /* nothing is said before the last look, so that the console takes no time from it */
    long a = say("/sys/bus/platform/drivers/ramdax/unbind", w); nap(30); long left = ls("/sys/bus/nd/devices"), b = say("/sys/bus/platform/drivers/ramdax/bind", w); keep(at_once); nap(30); keep(soon); nap(70); look();
    s("round "); num(turn); s(", unbound, names left, bound: "); num(a < 0 ? a : 0); put(' '); num(left); put(' '); num(b < 0 ? b : 0); end();
    chance("round ", turn, " at once", at_once); chance("round ", turn, " after 30 ms", soon); told("round ", turn, " after 100 ms"); if (!brought_()) { nap(900); look(); told("round ", turn, " after 1 s"); }
  }
  /* last, for it waits for libnvdimm's workers and would wait for one that never comes */
  nd("ndbus0", "wait_probe", 0L); look(); told("the list", 0, " after wait_probe");
}
/* The word trace-binds on the command line: three rounds more, with the workqueues' and the scheduler's events in a trace of their own (an instance: the boot's trace, which the part "ended" reads, isn't touched).
   Read here and told as spans of microseconds. Every line begins "chance: trace", for no two boots have the same times. */
enum { EVENTS = 60000, TASKS = 400, WORKS = 64, CPUS = 8, HOLD = 1 << 16 };
enum { QUEUE = 1, ACTIVATE, START, FINISH, WAKING, WAKEUP, SWITCH, MARK };
static struct event { long t; u64 key; int pid, other; u8 what, cpu, irq, more; } event[EVENTS]; static int events, lost_, cpus_; static long kept_, written_;
static struct task { int pid, seen, awake0, work0, awake, on, busy, pending; char name[16]; } task[TASKS]; static int tasks;
static int task_of(int pid) { for (int i = 0; i < tasks; i++) if (task[i].pid == pid) return i; if (tasks == TASKS) return 0; memset(&task[tasks], 0, sizeof *task); task[tasks].pid = pid; return tasks++; }
static const char *after(const char *p, const char *w) { u64 n = length(w); for (; *p; p++) if (*p == *w && starts(p, w)) return p + n; return 0; }
static long decimal(const char *p) { long v = 0; int m = *p == '-'; p += m; while (*p >= '0' && *p <= '9') v = v * 10 + *p++ - '0'; return m ? -v : v; }
/* a name that ends at the word W */
static void named_(int k, const char *p, const char *w) { int i = 0; if (!p || task[k].name[0]) return; while (p[i] && i < 15 && !starts(p + i, w)) { task[k].name[i] = p[i]; i++; } task[k].name[i] = 0; }
/* how a task stood when the trace began, by the first that is said of it */
static void first_(int k, int awake, int busy) { if (task[k].seen) return; task[k].seen = 1; task[k].awake0 = awake; task[k].work0 = busy; }
/* one line of the trace: "  NAME-PID  [CPU] flags  SECONDS.MICROS: EVENT: ..." */
static void take(const char *l) {
  const char *p, *q; if ((p = after(l, "entries-in-buffer/entries-written: "))) { kept_ = decimal(p); if ((q = after(p, "/"))) written_ = decimal(q); if ((q = after(p, "#P:"))) cpus_ = decimal(q); return; }
  if (*l == '#') return; if (starts(l, "CPU:") && after(l, "LOST")) { lost_++; return; }
  for (p = l; *p && !(p[0] == ' ' && p[1] == '[' && p[2] >= '0' && p[2] <= '9' && p[5] == ']');) p++; if (!*p) return;
  q = p; while (q > l && *q == ' ') q--; while (q > l && *q != '-') q--; const char *dash = q; struct event e = { .pid = decimal(q + 1), .cpu = decimal(p + 2) & (CPUS - 1) };
  p += 6; while (*p == ' ') p++; if (*p < '0' || *p > '9') { e.irq = p[2] != '.'; while (*p && *p != ' ') p++; while (*p == ' ') p++; } if (!(q = after(p, "."))) return; e.t = decimal(p) * 1000000 + decimal(q); if (!(p = after(q, ": "))) return;
  int me_ = task_of(e.pid); if (!task[me_].name[0]) { const char *a = l; while (*a == ' ') a++; if (*a != '<') { int i = 0; while (a + i < dash && i < 15) { task[me_].name[i] = a[i]; i++; } task[me_].name[i] = 0; } }
  if (starts(p, "workqueue_")) {
    e.what = starts(p, "workqueue_queue_work:") ? QUEUE : starts(p, "workqueue_activate_work:") ? ACTIVATE : starts(p, "workqueue_execute_start:") ? START : starts(p, "workqueue_execute_end:") ? FINISH : 0;
    if (e.what == START || e.what == FINISH) first_(me_, 1, e.what == FINISH); e.more = !!after(p, "async_run_entry_fn"); if ((q = after(p, "work struct"))) for (q++; (*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'f'); q++) e.key = e.key << 4 | (*q <= '9' ? *q - '0' : *q - 'a' + 10);
  } else if (starts(p, "sched_waking:") || starts(p, "sched_wakeup:")) {
    e.what = p[9] == 'i' ? WAKING : WAKEUP; q = after(p, " pid="); if (!q) return; e.other = decimal(q); int k = task_of(e.other); named_(k, after(p, "comm="), " pid="); first_(k, 0, 0); if ((q = after(q, "target_cpu="))) e.more = decimal(q) & (CPUS - 1);
  } else if (starts(p, "sched_switch:")) {
    e.what = SWITCH; const char *a = after(p, " prev_pid="), *b = after(p, " next_pid="); if (!a || !b) return; e.pid = decimal(a); e.other = decimal(b); int k = task_of(e.pid); named_(k, after(p, "prev_comm="), " prev_pid="); first_(k, 1, 0); k = task_of(e.other); named_(k, after(p, "next_comm="), " next_pid="); first_(k, 1, 0);
    if ((q = after(p, " prev_state="))) e.more = *q == 'R';
  } else if ((q = after(p, "a64: "))) { e.what = MARK; e.more = *q; }
  if (!e.what) return; if (events == EVENTS) { lost_++; return; } event[events++] = e;
}
static long taken(const char *p) { static char b[HOLD + 1]; long f = file(p, 0), n = 0, k; if (f < 0) return f; while ((k = sys(read, f, b + n, HOLD - n)) > 0) { n += k; long from = 0; for (long i = 0; i < n; i++) if (b[i] == '\n') { b[i] = 0; take(b + from); from = i + 1; } if (!from && n == HOLD) from = n; n -= from; if (from) for (long i = 0; i < n; i++) b[i] = b[from + i]; } sys(close, f); return k; }

/* Why a work lies: HELD, the pool is at its limit, it isn't activated; UNWOKEN, activated, and no worker of its pool that has nothing to do is awake or being woken; WOKEN, such a worker is woken and not yet on a processor; COMING, it is on one */
enum { HELD, UNWOKEN, WOKEN, COMING, WAYS };
static struct work { u64 key; long queued, active, start, end, since; int by, cpu, mark; long lay[WAYS], idle[WAYS], cpu_idle[CPUS]; long waking, wakeup, on; int waker, waker_cpu, waker_irq, target; long ran, ready, slept, longest, asleep_at; int sleeps, stir, stir_irq; } work[WORKS]; static int works, more_;
/* the pool of a worker, "kworker/u9:" of "kworker/u9:2"; ONE: is K of the pool of worker BY, or of any for all processors if nobody knows */
static int one(int k, int by) { const char *a = task[k].name, *b = by < 0 ? 0 : task[by].name; if (!starts(a, "kworker/u")) return 0; if (!b || !starts(b, "kworker/")) return 1; for (;; a++, b++) { if (*a != *b) return 0; if (*a == ':' || !*a) return 1; } }
static void pair(void) {                                                  /* which queued, activated, started and ended belong together */
  works = more_ = 0; long mark = 0; int kind_ = 0;
  for (int i = 0; i < events; i++) { struct event *e = &event[i]; if (e->what == MARK && (e->more == 'u' || e->more == 'b')) mark = e->t, kind_ = e->more; if (e->what > FINISH || !e->more) continue;
    if (e->what == QUEUE) { if (works == WORKS) { more_++; continue; } struct work *w = &work[works++]; memset(w, 0, sizeof *w); w->key = e->key; w->queued = e->t; w->since = mark; w->mark = kind_; w->active = w->start = w->end = w->waking = w->wakeup = w->on = -1; w->by = w->waker = w->stir = -1; continue; }
    for (int k = 0; k < works; k++) { struct work *w = &work[k]; if (w->key != e->key) continue;
      if (e->what == ACTIVATE && w->active < 0 && w->start < 0) { w->active = e->t; break; }
      if (e->what == START && w->start < 0) { w->start = e->t; w->by = task_of(e->pid); w->cpu = e->cpu; break; }
      if (e->what == FINISH && w->start >= 0 && w->end < 0) { w->end = e->t; break; } } }
}
static int quiet_[CPUS];                                                  /* a processor of which the trace says nothing: idle, as far as one can know */
static void sweep(void) {                                                 /* from event to event: who is awake, which processor idles, and what that is for each work */
  int idle[CPUS], known[CPUS] = { 0 }; if (cpus_ < 1 || cpus_ > CPUS) { cpus_ = 1; for (int i = 0; i < events; i++) if (event[i].cpu >= cpus_) cpus_ = event[i].cpu + 1; }
  for (int c = 0; c < CPUS; c++) idle[c] = 1; for (int i = 0; i < events; i++) { struct event *e = &event[i]; if (!known[e->cpu]) { known[e->cpu] = 1; idle[e->cpu] = e->pid == 0; } } for (int c = 0; c < CPUS; c++) quiet_[c] = !known[c];
  for (int k = 0; k < tasks; k++) { struct task *t = &task[k]; t->awake = t->awake0; t->busy = t->work0; t->on = t->pending = 0; }
  static struct { long waking, wakeup, on; int waker, cpu, irq, target; } last[TASKS]; memset(last, 0, sizeof last); for (int k = 0; k < tasks; k++) last[k].waking = last[k].wakeup = last[k].on = last[k].waker = -1;
  for (int i = 0; i < events; i++) { struct event *e = &event[i]; long d = i ? e->t - event[i - 1].t : 0; int any = 0; for (int c = 0; c < cpus_; c++) any |= idle[c];
    if (d > 0) for (int k = 0; k < works; k++) { struct work *w = &work[k];
      if (e->t > w->queued && event[i - 1].t >= w->queued && (w->start < 0 || e->t <= w->start)) {
        int way = w->active < 0 || event[i - 1].t < w->active ? HELD : UNWOKEN; if (way == UNWOKEN) for (int j = 0; j < tasks; j++) if (task[j].awake && !task[j].busy && one(j, w->by)) { way = way == COMING || task[j].on ? COMING : WOKEN; }
        w->lay[way] += d; if (any) w->idle[way] += d; for (int c = 0; c < cpus_; c++) if (idle[c]) w->cpu_idle[c] += d; }
      if (w->start >= 0 && event[i - 1].t >= w->start && (w->end < 0 || e->t <= w->end)) { struct task *t = &task[w->by]; *(t->on ? &w->ran : t->awake ? &w->ready : &w->slept) += d; } }
    struct task *t = &task[task_of(e->pid)]; int o = e->other ? task_of(e->other) : -1;
    if (e->what == WAKING && o >= 0) { task[o].awake = task[o].pending = 1; last[o].waking = e->t; last[o].waker = task_of(e->pid); last[o].cpu = e->cpu; last[o].irq = e->irq; last[o].wakeup = last[o].on = -1;
      for (int k = 0; k < works; k++) if (work[k].by == o && work[k].start >= 0 && work[k].start <= e->t && (work[k].end < 0 || e->t <= work[k].end) && work[k].asleep_at) { struct work *w = &work[k]; long z = e->t - w->asleep_at; w->asleep_at = 0; if (z >= w->longest) { w->longest = z; w->stir = last[o].waker; w->stir_irq = e->irq; } } }
    if (e->what == WAKEUP && o >= 0) { task[o].awake = 1; task[o].pending = 0; last[o].wakeup = e->t; last[o].target = e->more; }
    if (e->what == SWITCH) { idle[e->cpu] = !e->other; if (e->pid) { int p = task_of(e->pid); t->on = 0; if (!e->more && !t->pending) { t->awake = 0; last[p].waking = last[p].wakeup = last[p].on = last[p].waker = -1; for (int k = 0; k < works; k++) if (work[k].by == p && work[k].start >= 0 && work[k].start <= e->t && (work[k].end < 0 || e->t < work[k].end)) { work[k].asleep_at = e->t; work[k].sleeps++; } } }
      if (o >= 0) { task[o].on = task[o].awake = 1; task[o].pending = 0; if (last[o].on < 0) last[o].on = e->t; } }
    if (e->what == START || e->what == FINISH) { t->busy = e->what == START; t->on = t->awake = 1; if (e->what == START && e->more) for (int k = 0; k < works; k++) if (work[k].start == e->t && work[k].key == e->key) { struct work *w = &work[k]; int b = w->by; w->waking = last[b].waking; w->wakeup = last[b].wakeup; w->on = last[b].on; w->waker = last[b].waker; w->waker_cpu = last[b].cpu; w->waker_irq = last[b].irq; w->target = last[b].target; } }
  }
}
static void since(const char *w, long t, long from) { s(w); if (t < 0) s(" none"); else { put(' '); if (t >= from) put('+'); num(t - from); } }
static void who(int k, int irq) { if (k < 0) { s("nobody seen"); return; } s(!task[k].pid ? "the idle task" : task[k].name[0] ? task[k].name : "a task without a name"); if (irq) s(" in an interrupt"); }
static long all_(const long *a) { long n = 0; for (int i = 0; i < WAYS; i++) n += a[i]; return n; }
static void ways(const long *a) { static const char *const n[] = { "not activated ", ", no waking ", ", woken ", ", its worker on a processor " }; for (int i = 0; i < WAYS; i++) { s(n[i]); num(a[i]); } }
static void round_told(int turn) {
  pair(); sweep(); long call[2] = { -1, -1 }; for (int i = 0; i < events; i++) if (event[i].what == MARK && event[i].more == 'b') call[0] = event[i].t; else if (event[i].what == MARK && event[i].more == 'd') call[1] = event[i].t;
  struct work *top = 0, *bare = 0, *slept = 0; int never = 0;
  for (int k = 0; k < works; k++) { struct work *w = &work[k]; if (!top || all_(w->idle) > all_(top->idle)) top = w; if (!bare || w->idle[UNWOKEN] > bare->idle[UNWOKEN]) bare = w; if (!slept || w->longest > slept->longest) slept = w; never += w->start < 0;
    s("chance: trace round "); num(turn); s(" work "); num(k + 1); s(w->mark == 'u' ? ", after unbind: queued" : ", after bind: queued"); since("", w->queued, w->since); since("; from there: activated", w->active, w->queued); since(", started", w->start, w->queued); since(", ended", w->end, w->queued);
    if (w->start >= 0) { s("; on cpu "); num(w->cpu); s(" by "); who(w->by, 0); since(": waking", w->waking, w->queued); if (w->waking >= 0) { s(" from "); who(w->waker, w->waker_irq); s(" on cpu "); num(w->waker_cpu); since(", wakeup", w->wakeup, w->queued); if (w->wakeup >= 0) { s(" to cpu "); num(w->target); } } since(", switched to", w->on, w->queued); } end();
    s("chance: trace round "); num(turn); s(" work "); num(k + 1); s(" lay: "); ways(w->lay); s("; of that with a processor idle: "); ways(w->idle); s("; idle"); for (int c = 0; c < cpus_; c++) { s(" cpu"); num(c); put(' '); num(w->cpu_idle[c]); }
    if (w->start >= 0) { s("; then on a processor "); num(w->ran); s(", ready "); num(w->ready); s(", asleep "); num(w->slept); s(" in "); num(w->sleeps); s(", the longest "); num(w->longest); if (w->longest) { s(" ended by "); who(w->stir, w->stir_irq); } } end(); }
  s("chance: trace round "); num(turn); s(" events: "); num(events); s(", in the buffer/written "); num(kept_); put('/'); num(written_); s(kept_ == written_ && !lost_ && !more_ && tasks < TASKS ? ", nothing lost" : ", SOMETHING LOST"); if (more_) s(", more works than there is room for: "), num(more_); for (int c = 0; c < cpus_; c++) if (quiet_[c]) { s(", not a line of cpu "); num(c); } s("; the write to bind took "); num(call[0] >= 0 && call[1] >= 0 ? call[1] - call[0] : -1); end();
  s("chance: trace round "); num(turn); s(" LONGEST a work lay while a processor was idle: "); num(top ? all_(top->idle) : -1); s(" us"); if (top) { s(" (work "); num(top - work + 1); s(": "); ways(top->idle); s("); LONGEST WITH NO WAKING: "); num(bare->idle[UNWOKEN]); s(" us (work "); num(bare - work + 1); s("); longest sleep inside a work: "); num(slept->longest); s(" us (work "); num(slept - work + 1); s("); works "); num(works); s(", never started "); num(never); } end();
}
static void traced(const char *w) {
  static const char *const e[] = { "workqueue/workqueue_queue_work", "workqueue/workqueue_activate_work", "workqueue/workqueue_execute_start", "workqueue/workqueue_execute_end", "sched/sched_waking", "sched/sched_wakeup", "sched/sched_switch" };
#define AT "/sys/kernel/tracing/instances/binds/"
  long r = sys(mkdirat, -100, "/sys/kernel/tracing/instances/binds", 0755); if (r < 0) { tell("chance: trace: no trace of its own", r); return; }
  say(AT "tracing_on", "0"); if ((r = say(AT "buffer_size_kb", "8192")) < 0) tell("chance: trace: 8 MiB a processor refused", r); if ((r = say(AT "trace_options", "nohash-ptr")) < 0) tell("chance: trace: works told apart by their hashed addresses", r);
  for (u64 i = 0; i < sizeof e / sizeof *e; i++) if ((r = say(J(7, AT "events/", e[i], "/enable"), "1")) < 0) { s("chance: trace: no event "); s(e[i]); s(": "); num(r); end(); }
  for (int turn = 1; turn <= 3; turn++) {
    { long f = file(AT "trace", 01001); if (f >= 0) sys(close, f); } events = lost_ = tasks = cpus_ = 0; kept_ = written_ = 0; task_of(0);
    long m = file(AT "trace_marker", 1); say(AT "tracing_on", "1");
    sys(write, m, "a64: unbind", 11); say("/sys/bus/platform/drivers/ramdax/unbind", w); nap(30); sys(write, m, "a64: bind", 9); r = say("/sys/bus/platform/drivers/ramdax/bind", w); sys(write, m, "a64: done", 9); nap(100);
    say(AT "tracing_on", "0"); sys(close, m); if (r < 0) tell("chance: trace: bind", r); if ((r = taken(AT "trace")) < 0) tell("chance: trace: can't be read", r); round_told(turn);
  }
  for (u64 i = 0; i < sizeof e / sizeof *e; i++) say(J(7, AT "events/", e[i], "/enable"), "0"); if ((r = sys(unlinkat, -100, "/sys/kernel/tracing/instances/binds", 0x200)) < 0) tell("chance: trace: its trace stays", r);
}
static int asked(const char *w) { read_all("/proc/cmdline"); u64 n = length(w); for (const char *p = text; *p; p++) if ((p == text || p[-1] == ' ') && starts(p, w) && (!p[n] || p[n] == ' ' || p[n] == '\n')) return 1; return 0; }
static void stays(void) {
  static char w[64]; long n = ls("/sys/bus/platform/drivers/of_pmem"); *w = 0; for (int i = 0; i < n; i++) if (names[i][0] >= '0' && names[i][0] <= '9') memcpy(w, names[i], 64); s("memory that stays: "); s(*w ? w : "none"); end(); if (!*w) return;
  list("/sys/bus/nd/devices"); devices("nd"); list("/sys/class/nd"); nd("ndbus0", "provider", "commands", "wait_probe", 0L); nd("region0", "size", "type", "nstype", "mappings", "available_size", "set_cookie", "init_namespaces", "namespace_seed", "btt_seed", "pfn_seed", "dax_seed", "read_only", "align", "persistence_domain", "badblocks", "numa_node", 0L); nd("namespace0.0", "size", "type", "nstype", "mode", "holder", "force_raw", 0L);
  nd("btt0.0", "sector_size", "uuid", "namespace", "size", "modalias", 0L); ndw("btt0.0", "sector_size", "4096"); ndw("btt0.0", "sector_size", "777"); ndw("btt0.0", "uuid", "5e7e0000-0000-4000-8000-000000000007"); ndw("btt0.0", "namespace", "namespace9.9"); ndw("btt0.0", "namespace", "namespace0.0"); nd("btt0.0", "sector_size", "uuid", "namespace", 0L); ndw("btt0.0", "namespace", ""); ndw("region0", "read_only", "1"); nd("region0", "read_only", 0L); ndw("region0", "deep_flush", "1");
  /* the block table in front of the memory: sectors written whole or not at all */
  ndw("region0", "read_only", "0"); { long f = file("/dev/pmem0", 02); tell("pmem0", L(f < 0 ? f : 0)); if (f >= 0) { memset(page, 0x37, 4096); tell("  written, read", sys(write, f, page, 4096), sys(sync), sys(pread64, f, page + 4096, 4096, 0), same(page, page + 4096, 4096)); memset(page, 0, 4096); sys(lseek, f, 0, 0); tell("  made empty again", sys(write, f, page, 4096)); sys(close, f); } }
  write_to("/sys/bus/nd/drivers/nd_pmem/unbind", "namespace0.0"); ndw("btt0.0", "namespace", "namespace0.0"); write_to("/sys/bus/nd/drivers/nd_pmem/bind", "btt0.0"); s("  btt0.0 "); s(driver_of("nd", "btt0.0")); end(); nd("btt0.0", "size", 0L); nd("namespace0.0", "holder", "mode", 0L); list("/sys/class/block"); shown("/sys/kernel/debug/btt/btt0.0/arena0/flags"); show_all("/sys/kernel/debug/btt/btt0.0/arena0", "external_lbasize", "internal_nlba", "nfree", "version_major", 0L);
  { long f = file("/dev/pmem0s", 02), ok = 0, k = 0; tell("pmem0s", L(f < 0 ? f : 0)); if (f >= 0) { for (int i = 0; i < 40; i++) { memset(page, i + 1, 4096); sys(lseek, f, L(i % 16) * 4096 * 7, 0); k += sys(write, f, page, 4096); } sys(fsync, f); sys(ioctl, f, 0x1261, 0); for (int i = 24; i < 40; i++) { memset(page, i + 1, 4096); ok += sys(pread64, f, page + 4096, 4096, L(i % 16) * 4096 * 7) == 4096 && same(page, page + 4096, 4096); } tell("  written, sectors found as written last", k, ok); sys(close, f); } }
  write_to("/sys/bus/nd/drivers/nd_pmem/unbind", "btt0.0"); list("/sys/class/block"); nd("btt0.0", "namespace", 0L);
  /* the sectors' own first page wiped, so that nobody takes the memory for theirs later */
  ndw("btt0.0", "namespace", "\n"); ndw("namespace0.0", "force_raw", "1"); write_to("/sys/bus/nd/drivers/nd_pmem/bind", "namespace0.0"); { long f = file("/dev/pmem0", 02); memset(page, 0, 4096); long k = f < 0 ? f : (sys(lseek, f, 4096, 0), sys(write, f, page, 4096)); if (f >= 0) { sys(fsync, f); sys(close, f); } tell("pmem0, a page wiped", k); }
  list("/sys/bus/nd/drivers"); say("/sys/bus/nd/drivers/nd_region/unbind", "region0"); list("/sys/bus/nd/devices");
  write_to("/sys/bus/platform/drivers/of_pmem/unbind", w); list("/sys/bus/nd/devices"); write_to(J(0, "/sys/bus/platform/devices/", w, "/driver_override"), "ramdax"); write_to("/sys/bus/platform/drivers/ramdax/bind", w); s("now "); s(driver_of("platform", w)); end(); n = ls("/sys/bus/nd/devices"); static char all[16][64]; if (n > 16) n = 16; for (int i = 0; i < n; i++) memcpy(all[i], names[i], 64);
  for (int i = 0; i < n; i++) { s("  "); s(all[i]); s(" "); s(driver_of("nd", all[i])); end(); if (starts(all[i], "nmem")) nd(all[i], "state", "flags", "available_slots", "commands", 0L); if (starts(all[i], "region")) nd(all[i], "size", "type", "nstype", "mappings", "mapping0", "available_size", "max_available_extent", "set_cookie", "init_namespaces", 0L); }
  for (int i = 0; i < n; i++) if (starts(all[i], "namespace") && there(J(0, "/sys/bus/nd/devices/", all[i], "/uuid"))) { nd(all[i], "size", "uuid", "alt_name", "sector_size", "nstype", 0L); ndw(all[i], "uuid", "5e7e0000-0000-4000-8000-000000000008"); ndw(all[i], "size", "16777216"); ndw(all[i], "alt_name", "seventh"); ndw(all[i], "sector_size", "4096"); nd(all[i], "size", "uuid", "alt_name", "sector_size", "resource_none", 0L); ndw(all[i], "size", "33554432"); ndw(all[i], "sector_size", "512");
    /* the driver goes and comes again: now the labels are read back from the memory, eight bytes at a time */
    write_to("/sys/bus/platform/drivers/ramdax/unbind", w); write_to("/sys/bus/platform/drivers/ramdax/bind", w); s("labels read back:"); end(); list("/sys/bus/nd/devices"); nd(all[i], "size", "uuid", "alt_name", "sector_size", 0L);
    again_and_again(w); if (asked("trace-binds")) traced(w);
    ndw(all[i], "size", "0"); break; }
  for (int i = 0; i < n; i++) if (starts(all[i], "nmem")) { nd(all[i], "available_slots", 0L); long f = file(J(0, "/dev/", all[i]), 02); tell("its own file", L(f < 0 ? f : 0)); struct { u32 st, size, max; } cs = { 9, 9, 9 }; if (f >= 0) { long r = sys(ioctl, f, 0xc00c4e04u, &cs); tell("  how large its labels are", r, cs.st, cs.size, cs.max); struct { u32 off, len, st; u8 b[16]; } gc = { 0, 16, 9 }; r = sys(ioctl, f, 0xc00c4e05u, &gc); s("  its first label begins: "); num(r); put(' '); for (int k = 0; k < 14; k++) put(gc.b[k] >= 32 && gc.b[k] < 127 ? gc.b[k] : '.'); end(); tell("  a call nobody knows", sys(ioctl, f, 0xc00c4e3fu, &cs)); sys(close, f); } }
}
static void ended(void) {
  /* what the traces caught: whether, not how often */
  long n = read_all("/sys/kernel/tracing/trace"); static const char *const e[] = { "devres_log", "add_device_to_group", "remove_device_from_group", "attach_device_to_domain", " map: ", " unmap: ", "io_page_fault" }; for (u64 i = 0; i < sizeof e / sizeof *e; i++) { s("traced "); s(e[i]); s(": "); s(times(e[i]) ? "yes" : "no"); end(); }
  { long n = ls("/proc/irq"), left = 0; for (int i = 0; i < n; i++) if (names[i][0] >= '0' && names[i][0] <= '9' && !there(J(0, "/sys/kernel/irq/", names[i]))) left++; tell("interrupts under /proc that are gone, some there", left, n > 4); }
  devices("platform"); devices("pci"); list("/sys/fs/pstore"); if (there("/sys/kernel/debug/clk/clk_summary")) { long k = read_all("/sys/kernel/debug/clk/clk_summary"); tell("the clocks' table can be read", k > 0); }
}
typedef void part_f(void); static const struct { const char *name; part_f *f; } part[] = { { "begin", begin }, { "brought", brought }, { "power", power }, { "speeds", speeds }, { "iommu", iommu }, { "rom", rom }, { "again", again }, { "serials", serials }, { "consoles", consoles }, { "slots", slots }, { "memory", memory }, { "monitor", monitor }, { "stays", stays }, { "ended", ended } };
__attribute__((used)) void start(long *sp) {
  if (sys(getpid) != 1) { s("init: not process 1, nothing done"); end(); sys(exit_group, 2); for (;;) ; }
  s("init: begins, process 1"); end(); sys(mkdirat, -100, "/proc", 0755); sys(mkdirat, -100, "/sys", 0755); tell("init: /proc, /sys", sys(mount, "proc", "/proc", "proc", 0, 0), sys(mount, "sysfs", "/sys", "sysfs", 0, 0));
  char only[64] = ""; read_all("/proc/cmdline"); static char line0[4096]; memcpy(line0, text, 4095);
  for (u64 k = 0; k < sizeof part / sizeof *part; k++) {
    int skip = 0; for (char *p = line0; *p; p++) if (starts(p, "without=")) { p += 8; while (*p && *p != ' ' && *p != '\n') { u64 n = length(part[k].name); if (starts(p, part[k].name) && (p[n] == ',' || p[n] == ' ' || p[n] == '\n' || !p[n])) skip = 1; while (*p && *p != ',' && *p != ' ' && *p != '\n') p++; if (*p == ',') p++; } if (!*p) break; }
    if (skip) { s("init: part "); s(part[k].name); s(" left out"); end(); continue; }
    int st = 0; long r = 0; s("init: part "); s(part[k].name); end(); long p = child(part[k].f), came = p > 0 && UNTIL((r = sys(wait4, p, &st, 0x40000001, 0)) != 0, LIMIT);
    if (p > 0 && !came) { sys(kill, p, KILL); UNTIL(sys(wait4, p, &st, 0x40000001, 0) != 0, 3000); }
    s("init: part "); s(part[k].name); if (p < 0) s(" not started, "), num(p); else if (!came) s(": NOT THROUGH in its time, ended"); else if (st) s(": ENDED BADLY, "), how(st); else s(": through"); end();
  }
  long n = sys(syslog, 3, text, sizeof text - 1); text[n > 0 ? n : 0] = 0; tell("init: the kernel's complaints of itself in its log's end", L(times("WARNING: ") + times("BUG: ") + times("Internal error") + times("Unable to handle")));
  s("init: ends"); end(); long r = sys(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); tell("init: power off refused", r); sys(exit_group, 1); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
