/* vdso.c: the kernel's own functions in a program's memory (the vDSO), called one instruction at a time (our own writing; amd64, static, with a libc).
 *
 * clock_gettime, gettimeofday, time, clock_getres, getcpu and getrandom, each called through the vDSO and compared with what the system call says. While one runs, the
 * processor stops at every instruction, and the vDSO's table (.eh_frame, found by its .eh_frame_hdr) is asked how to get out: where the frame ends, where the way back lies,
 * what the caller's registers held. Those were seen where the function was entered. The reader of the table is Arbace's test/core/native-obj/unwind/steps.c, taken as it is.
 * A vDSO without a table fails: nobody could walk out of it. So does one whose table disagrees at one instruction.
 * As process 1 it does that in a child, says how the child ended and ends the machine; else (on a host) it does it at once. Status 0: all is right. */
#define constructor unused
#define destructor unused
#include "steps.c"
#include <elf.h>
#include <errno.h>
#include <sys/auxv.h>
#include <sys/mman.h>
#include <sys/reboot.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>

static uint64_t base, top_of, calls, from_step; static int let_go;
enum { ENOUGH = 3000 }; /* A function that reads the clock's page begins again when the clock ticked meanwhile. Stepped, a pass may take longer than from tick to tick, and it would never
                          * end: after so many instructions it runs on by itself, and that is said. */
static const Elf64_Sym *syms; static const char *names; static uint32_t sym_count;
static int bad;

static void watch(int sig, siginfo_t *info, void *u) {
  const uint8_t *pc = (const uint8_t *)((ucontext_t *)u)->uc_mcontext.gregs[REG_RIP];
  if ((uint64_t)pc >= base && (uint64_t)pc < top_of && pc[0] == 0x0f && pc[1] == 0x05) calls++;
  step(sig, info, u);
  if (steps - from_step >= ENOUGH) { ((ucontext_t *)u)->uc_mcontext.gregs[REG_EFL] &= ~0x100ll; let_go = 1; }
}

static void say(const char *what, int ok, const char *more) {
  char b[200]; int n = snprintf(b, sizeof b, "vdso: %s: %s%s\n", what, ok ? "right" : "WRONG", more);
  if (!ok) bad = 1;
  if (write(1, b, n) < 0) _exit(98);
}

static void *named(const char *name) {
  for (uint32_t i = 0; i < sym_count; i++) if (syms[i].st_shndx && !strcmp(names + syms[i].st_name, name)) return (void *)(base + syms[i].st_value);
  say(name, 0, ": the vDSO has no such function");
  return 0;
}

/* The call E, stepped; what it did besides is said in `more`. */
static char more[120];
#define STEPPED(e) ({ uint64_t s0 = steps, c0 = calls; long r_; depth = 0; from_step = s0; let_go = 0; stop(1); r_ = (long)(e); stop(0); \
  snprintf(more, sizeof more, " (%lu instructions%s, %lu system calls)", (long)(steps - s0), let_go ? ", then let go" : "", (long)(calls - c0)); if (steps == s0) { bad = 1; strcat(more, ", NOT ONE of them in the table"); } r_; })

/* The vDSO's functions by the sorted table of its .eh_frame_hdr, as an unwinder finds them. (steps.c's own `find` reads .eh_frame to a word of zero, which a program has from its
 * start files; a vDSO has none, whoever links it.) */
static void tables_by_header(const uint8_t *h) {
  if (h[0] != 1 || h[1] != 0x1b || h[2] != 3 || h[3] != 0x3b) out("the header is of a kind that is not known", "", (uint64_t)h, word(h), 0x3b031b01);
  uint32_t n = word(h + 8); uint64_t before = 0;
  for (uint32_t i = 0; i < n && table_count < MANY; i++) {
    const uint8_t *e = h + 12 + 8 * i, *p = h + (int32_t)word(e + 4), *id = p + 4, *cie = id - word(id), *q = cie + 9; struct table *t = &tables[table_count++];
    if (!word(id) || word(cie + 4) || strcmp((const char *)q, "zR")) out("a table of a kind that is not known", "", (uint64_t)p, word(id), 0);
    q += 3; t->code = leb(&q, 0); t->data = leb(&q, 1); leb(&q, 0); uint64_t size = leb(&q, 0); if (size != 1 || *q != 0x1b) out("the table's addresses are of the kind", "", 0, *q, 0x1b);
    t->head = q + size; t->head_end = cie + 4 + word(cie);
    t->from = (uint64_t)(p + 8) + (int32_t)word(p + 8); t->to = t->from + word(p + 12);
    q = p + 16; size = leb(&q, 0); t->body = q + size; t->body_end = p + 4 + word(p);
    if (t->from != (uint64_t)h + (int32_t)word(e)) out("a function's place", "", (uint64_t)p, t->from, (uint64_t)h + (int32_t)word(e));
    if (t->from < before) out("the header's order", "", (uint64_t)e, t->from, before);
    before = t->to;
  }
}

static int64_t ns(const struct timespec *t) { return t->tv_sec * 1000000000ll + t->tv_nsec; }

static int all(void) {
  const Elf64_Ehdr *e = (const Elf64_Ehdr *)getauxval(AT_SYSINFO_EHDR);
  if (!e) { say("the vDSO", 0, ": there is none"); return 1; }
  const Elf64_Phdr *ph = (const Elf64_Phdr *)((const char *)e + e->e_phoff);
  const Elf64_Dyn *d = 0;
  base = (uint64_t)e;
  for (int i = 0; i < e->e_phnum; i++) if (ph[i].p_type == PT_LOAD) { base = (uint64_t)e + ph[i].p_offset - ph[i].p_vaddr; top_of = base + ph[i].p_vaddr + ph[i].p_memsz; }
  for (int i = 0; i < e->e_phnum; i++) if (ph[i].p_type == PT_DYNAMIC) d = (const Elf64_Dyn *)((const char *)e + ph[i].p_offset);
  for (; d && d->d_tag; d++) {
    if (d->d_tag == DT_SYMTAB) syms = (const Elf64_Sym *)(base + d->d_un.d_ptr);
    if (d->d_tag == DT_STRTAB) names = (const char *)(base + d->d_un.d_ptr);
    if (d->d_tag == DT_HASH) sym_count = ((const uint32_t *)(base + d->d_un.d_ptr))[1];
  }
  for (int i = 0; i < e->e_phnum; i++) if (ph[i].p_type == PT_GNU_EH_FRAME && ph[i].p_filesz) tables_by_header((const uint8_t *)(base + ph[i].p_vaddr));
  char b[80]; snprintf(b, sizeof b, " (%d functions, %u symbols)", table_count, sym_count);
  say("its table of ways out", table_count > 0, b);
  struct sigaction a; memset(&a, 0, sizeof a); a.sa_sigaction = watch; a.sa_flags = SA_SIGINFO; sigaction(SIGTRAP, &a, 0);

  int (*gettime)(clockid_t, struct timespec *) = named("__vdso_clock_gettime"), (*getres)(clockid_t, struct timespec *) = named("__vdso_clock_getres");
  int (*tod)(struct timeval *, void *) = named("__vdso_gettimeofday"); time_t (*tm)(time_t *) = named("__vdso_time");
  long (*cpu)(unsigned *, unsigned *, void *) = named("__vdso_getcpu"); ssize_t (*rnd)(void *, size_t, unsigned, void *, size_t) = named("__vdso_getrandom");
  static const struct { int id; const char *name; } clocks[] = {{0, "realtime"}, {1, "monotonic"}, {4, "monotonic, raw"}, {5, "realtime, coarse"}, {6, "monotonic, coarse"}, {7, "since boot"}, {11, "atomic time"}, {2, "the process's"}};
  if (gettime) for (unsigned i = 0; i < sizeof clocks / sizeof *clocks; i++) {
    struct timespec x, y, z; long r0 = syscall(SYS_clock_gettime, clocks[i].id, &x), r = STEPPED(gettime(clocks[i].id, &y)), r1 = syscall(SYS_clock_gettime, clocks[i].id, &z);
    int back = 0; for (int k = 0; k < 100000; k++) { struct timespec w = z; back += !!gettime(clocks[i].id, &z) || ns(&z) < ns(&w); } /* (and by itself, many times: never back) */
    struct timespec v; syscall(SYS_clock_gettime, clocks[i].id, &v); back += ns(&v) < ns(&z);
    snprintf(b, sizeof b, "clock_gettime, %s", clocks[i].name); say(b, !r0 && !r && !r1 && !back && ns(&x) <= ns(&y) && ns(&y) <= ns(&z), more);
  }
  if (gettime) { struct timespec y; long r = STEPPED(gettime(99, &y)); say("clock_gettime, no such clock", r == -EINVAL, more); }
  if (getres) { struct timespec x, y; long r0 = syscall(SYS_clock_getres, 1, &x), r = STEPPED(getres(1, &y)); say("clock_getres", !r0 && !r && ns(&x) == ns(&y), more); }
  if (tod) { struct timeval x, y, z; gettimeofday(&x, 0); syscall(SYS_gettimeofday, &x, 0); long r = STEPPED(tod(&y, 0)); syscall(SYS_gettimeofday, &z, 0);
    say("gettimeofday", !r && !timercmp(&x, &y, >) && !timercmp(&y, &z, >), more); }
  if (tm) { time_t t, x = syscall(SYS_time, 0), y = STEPPED(tm(&t)), z = syscall(SYS_time, 0); say("time", x <= y && y <= z && t == y, more); }
  if (cpu) { unsigned c0, n0, c, n, c1, n1; int ok = 0; for (int i = 0; i < 50 && !ok; i++) { /* (moved to another processor in between: once more) */
      syscall(SYS_getcpu, &c0, &n0, 0); long r = STEPPED(cpu(&c, &n, 0)); syscall(SYS_getcpu, &c1, &n1, 0); if (c0 == c1) { ok = !r && c == c0 && n == n0; break; } }
    say("getcpu", ok, more); }
  if (rnd) {
    struct { uint32_t size, prot, flags, spare[13]; } p; static uint8_t x[300], y[300]; memset(&p, 0, sizeof p);
    long r = STEPPED(rnd(0, 0, 0, &p, ~0ul)); say("getrandom, what its state asks", !r && p.size, more);
    void *s = r || !p.size ? MAP_FAILED : mmap(0, 4096, p.prot, p.flags, -1, 0);
    if (s == MAP_FAILED) say("getrandom, its state's memory", 0, "");
    else {
      r = STEPPED(rnd(x, sizeof x, 0, s, p.size)); int zero = 0, same = 0; char first[120]; strcpy(first, more);
      long q = STEPPED(rnd(y, sizeof y, 0, s, p.size));
      for (unsigned i = 0; i < sizeof x; i++) zero += (!x[i]) + (!y[i]), same += x[i] == y[i];
      say("getrandom, 300 bytes", r == sizeof x && zero < 30, first); say("getrandom, 300 others", q == sizeof y && same < 30, more);
      r = STEPPED(rnd(x, 8, ~0u, s, p.size)); say("getrandom, no such flag", r == -EINVAL, more);
    }
  }
  snprintf(b, sizeof b, ": %lu instructions in %lu of %d functions, the table right at each", (long)steps, (long)functions, table_count);
  say("the ways out", steps > 0, b);
  (void)begin; (void)end;
  return bad;
}

int main(void) {
  if (getpid() != 1) return all();
  int st = 0; pid_t p = fork();
  if (!p) _exit(all());
  waitpid(p, &st, 0);
  char b[80]; int n = snprintf(b, sizeof b, "vdso: ended by signal %d, status %d\n", WTERMSIG(st), WEXITSTATUS(st));
  if (write(1, b, n) < 0) return 98;
  struct timespec t = {0, 200000000}; nanosleep(&t, 0); reboot(RB_POWER_OFF);
  for (;;) pause();
}
