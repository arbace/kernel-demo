/* A small process 1 for a first boot of an arm64 kernel: says what it sees, then powers off. Static, no libc. Any other process than 1 only says so and ends:
   it mounts nothing and powers nothing off. (../later-make.sh) */
typedef unsigned long u64;
static long call(long n, long a, long b, long c, long d, long e) {
  register long x8 asm("x8") = n, x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c, x3 asm("x3") = d, x4 asm("x4") = e;
  asm volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory", "cc");
  return x0;
}
enum { MKDIRAT = 34, MOUNT = 40, OPENAT = 56, CLOSE = 57, READ = 63, WRITE = 64, EXIT_GROUP = 94, NANOSLEEP = 101, REBOOT = 142, UNAME = 160, GETPID = 172 };
static char line[512]; static int at;
static void end(void) { line[at++] = '\n'; call(WRITE, 1, (long)line, at, 0, 0); at = 0; }
static void s(const char *p) { while (*p && at < 480) line[at++] = *p++; }
static void hex(u64 v) { int i = 60; s("0x"); while (i > 0 && !(v >> i)) i -= 4; for (; i >= 0; i -= 4) line[at++] = "0123456789abcdef"[v >> i & 15]; }
static void num(long v) { char b[24]; int n = 0; if (v < 0) { s("-"); v = -v; } do b[n++] = '0' + v % 10; while (v /= 10); while (n) line[at++] = b[--n]; }
static void word(const char *name, u64 v) { s("init: "); s(name); s(" "); hex(v); end(); }
static void file(const char *path) {
  static char b[4096]; long n, f = call(OPENAT, -100, (long)path, 0, 0, 0);
  s("init: "); s(path); if (f < 0) { s(": error "); num(-f); } end();
  if (f < 0) return;
  while ((n = call(READ, f, (long)b, sizeof b, 0, 0)) > 0) call(WRITE, 1, (long)b, n, 0, 0);
  call(CLOSE, f, 0, 0, 0, 0);
}
static void mount(const char *type, const char *on) {
  call(MKDIRAT, -100, (long)on, 0755, 0, 0);
  long r = call(MOUNT, (long)type, (long)on, (long)type, 0, 0);
  s("init: mount "); s(on); if (r) { s(": error "); num(-r); } else s(": done"); end();
}
#define REG(name) ({ u64 v; asm volatile("isb\n\tmrs %0, " name : "=r"(v)); v; })
__attribute__((used)) void start(long *sp) {
  long argc = sp[0]; char **argv = (char **)(sp + 1), **env = argv + argc + 1; static char names[6][65];
  long me = call(GETPID, 0, 0, 0, 0, 0), r;
  if (me != 1) { s("init: not process 1, nothing done"); end(); call(EXIT_GROUP, 2, 0, 0, 0, 0); for (;;) ; }
  s("init: begins, process 1"); end();
  for (long i = 0; i < argc; i++) { s("init: argument "); s(argv[i]); end(); }
  while (*env) env++;
  for (u64 *a = (u64 *)(env + 1); *a; a += 2) if (*a == 16) word("AT_HWCAP", a[1]); else if (*a == 26) word("AT_HWCAP2", a[1]); else if (*a == 6) word("AT_PAGESZ", a[1]);
  if (!call(UNAME, (long)names, 0, 0, 0, 0)) { s("init: uname "); s(names[0]); s(" "); s(names[2]); s(" "); s(names[3]); s(" "); s(names[4]); end(); }
  /* the kernel answers the first four itself, with what it lets a program see */
  word("MIDR_EL1", REG("midr_el1")); word("ID_AA64PFR0_EL1", REG("id_aa64pfr0_el1")); word("ID_AA64ISAR0_EL1", REG("id_aa64isar0_el1"));
  word("ID_AA64MMFR0_EL1", REG("id_aa64mmfr0_el1")); word("CTR_EL0", REG("ctr_el0")); word("DCZID_EL0", REG("dczid_el0")); word("CNTFRQ_EL0", REG("cntfrq_el0"));
  mount("proc", "/proc"); mount("sysfs", "/sys");
  file("/proc/cmdline"); file("/proc/cpuinfo"); file("/sys/devices/system/cpu/online");
  long wait[2] = { 0, 200000000 }; u64 t = REG("cntvct_el0"); r = call(NANOSLEEP, (long)wait, 0, 0, 0, 0); t = REG("cntvct_el0") - t;
  s("init: slept 200 ms: "); num(r); s(t >= REG("cntfrq_el0") / 5 ? ", the counter agrees" : ", the counter says less"); end();
  file("/proc/interrupts"); file("/proc/iomem");
  s("init: ends"); end();
  r = call(REBOOT, 0xfee1dead, 672274793, 0x4321fedc, 0, 0);
  s("init: power off refused, "); num(-r); end();
  call(EXIT_GROUP, 1, 0, 0, 0, 0); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
