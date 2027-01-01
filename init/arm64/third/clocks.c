/* Time by three ways: the system call, the vdso's functions (vdso(7), its symbols by the ELF tables), and the counter itself (CNTVCT_EL0 at CNTFRQ_EL0). No line holds a time: each says whether what must hold does. */
#include "tries.h"
static int same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void *in_vdso(const char *want) {
  u8 *b = (u8 *)aux(AT_SYSINFO_EHDR); if (!b) return 0; Elf64_Ehdr *e = (void *)b; Elf64_Phdr *h = (void *)(b + e->e_phoff); u64 load = 0; Elf64_Dyn *d = 0;
  for (int i = 0; i < e->e_phnum; i++) if (h[i].p_type == PT_LOAD && !load) load = (u64)b + h[i].p_offset - h[i].p_vaddr; else if (h[i].p_type == PT_DYNAMIC) d = (void *)(b + h[i].p_offset);
  Elf64_Sym *y = 0; const char *n = 0; for (; d && d->d_tag; d++) if (d->d_tag == DT_SYMTAB) y = (void *)(load + d->d_un.d_ptr); else if (d->d_tag == DT_STRTAB) n = (void *)(load + d->d_un.d_ptr);
  if (!y || !n) return 0; for (y++; (void *)y < (void *)n; y++) if (same(n + y->st_name, want)) return (void *)(load + y->st_value); return 0;
}
typedef long two(long, void *);
static long ns(ts_t *t) { return t->tv_sec * 1000000000 + t->tv_nsec; }
static u64 count(void) { u64 v; asm volatile("isb\n mrs %0, cntvct_el0" : "=r"(v) :: "memory"); return v; }
static u64 rate(void) { u64 v; asm("mrs %0, cntfrq_el0" : "=r"(v)); return v; }
static two *gettime; static void vdso_time(u64 c) { ts_t t; GAVE = gettime(c, &t); }
static void vdso_to(u64 p) { GAVE = gettime(1, (void *)p); }
static void reads_count(u64 a) { GAVE = count(); } static void reads_rate(u64 a) { GAVE = rate(); }

void clocks(void) {
  two *getres = in_vdso("__kernel_clock_getres"), *tod = in_vdso("__kernel_gettimeofday"); gettime = in_vdso("__kernel_clock_gettime");
  tell("the vdso has gettime, getres, gettimeofday, rt_sigreturn, and not a name that is none", 5, L(!!gettime), L(!!getres), L(!!tod), L(!!in_vdso("__kernel_rt_sigreturn")), L(!!in_vdso("__kernel_nothing")));
  if (!gettime || !getres || !tod) return;
  for (int c = 0; c < 12; c++) {
    if (c == 8 || c == 9) continue; /* alarm clocks: with a real-time clock only */
    ts_t a, v, b; long x = C2(clock_gettime, c, &a), y = gettime(c, &v), z = C2(clock_gettime, c, &b); s("clock "); num(c); tell(": call, vdso, call; in order", 4, x, y, z, L(x || (ns(&a) <= ns(&v) && ns(&v) <= ns(&b))));
    if (x) continue; x = C2(clock_getres, c, &a); y = getres(c, &b); s("clock "); num(c); tell(": how fine, in ns; the vdso agrees", 4, x, ns(&a), y, L(ns(&a) == ns(&b)));
  }
  ts_t t, u; tell("clocks that are none: 99, -1, -2 by call and vdso", 6, C2(clock_gettime, 99, &t), gettime(99, &t), C2(clock_gettime, -1, &t), gettime(-1, &t), L(C2(clock_gettime, -2, &t) != 0), L(gettime(-2, &t) != 0)); tell("getres: null, none", 4, C2(clock_getres, 1, 0), getres(1, 0), C2(clock_getres, 99, &t), getres(99, &t));
  long back = 0, last = 0; for (int i = 0; i < 3000; i++) { if (i % 3 == 2) C2(clock_gettime, 1, &t); else gettime(1, &t); back += ns(&t) < last; last = ns(&t); } tell("3000 reads in both ways, steps back", 1, back);
  u64 k = count(), n; back = 0; for (int i = 0; i < 3000; i++) { n = count(); back += n < k; k = n; } tell("3000 reads of the counter, steps back", 1, back);
  u64 k0, k1; C2(clock_gettime, 4, &t); k0 = count(); nap(60); C2(clock_gettime, 4, &u); k1 = count(); long by_clock = ns(&u) - ns(&t), by_count = (long)((k1 - k0) * 1000 / (rate() / 1000000)); long d = by_clock - by_count; if (d < 0) d = -d;
  tell("60 ms by the raw clock and by the counter: within a tenth", 1, L(d < by_clock / 10)); tell("the counter's rate", 1, rate());
  struct { long s, u; } v; long x = tod(L(&v), 0); C2(clock_gettime, 0, &t); d = t.tv_sec * 1000000 + t.tv_nsec / 1000 - v.s * 1000000 - v.u; tell("gettimeofday: result, near clock 0", 2, x, L(d >= 0 && d < 1000000));
  catch_all(); TRY("the vdso writing to 16", vdso_to, 16, 0); tell("the call writing to 16", 1, C2(clock_gettime, 1, 16));

  tell("the counter for programs: how it is", 2, C5(prctl, PR_GET_TSC, &x, 0, 0, 0), L((int)x)); tell("wrong ones", 2, C5(prctl, PR_SET_TSC, 0, 0, 0, 0), C5(prctl, PR_SET_TSC, 3, 0, 0, 0)); tell("to read it nowhere", 1, C5(prctl, PR_GET_TSC, 16, 0, 0, 0));
  long set = C5(prctl, PR_SET_TSC, PR_TSC_SIGSEGV, 0, 0, 0); x = 0; tell("taken: result, now", 3, set, C5(prctl, PR_GET_TSC, &x, 0, 0, 0), L((int)x));
  if (!set) {
    TRY("the counter", reads_count, 0, 0); TRY("once more", reads_count, 0, 0); TRY("its rate", reads_rate, 0, 0); TRY("the vdso's clock 1", vdso_time, 1, 0); tell("the call's", 1, C2(clock_gettime, 1, &t));
    long c = C5(clone, SIGCHLD, 0, 0, 0, 0); int st; if (!c) { long h = attempt(reads_count, 0); C1(exit_group, h ? hit.sig : 77); for (;;) ; } C4(wait4, c, &st, 0, 0); tell("a child has it from us", 1, L(st >> 8));
    c = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!c) { const char *av[] = { again_at, "count", 0 }, *ev[] = { 0 }; C3(execve, again_at, av, ev); C1(exit_group, 99); for (;;) ; } C4(wait4, c, &st, 0, 0); tell("another program: its end", 2, L(st >> 8), L(st & 127));
    for (int i = 0; i < 20; i++) C0(sched_yield); TRY("after other tasks", reads_count, 0, 0);
  }
  tell("given back", 1, C5(prctl, PR_SET_TSC, PR_TSC_ENABLE, 0, 0, 0)); TRY("the counter", reads_count, 0, 0); TRY("the vdso's clock 1", vdso_time, 1, 0);

  int ms_[] = { 1, 5, 20 }; for (int i = 0; i < 3; i++) { t = ms(ms_[i]); C2(clock_gettime, 1, &u); long a = ns(&u); x = C2(nanosleep, &t, 0); C2(clock_gettime, 1, &u); a = ns(&u) - a; s("a sleep of "); num(ms_[i]); tell(" ms: not early, not two seconds", 3, x, L(a >= ms_[i] * 1000000), L(a < 2000000000)); }
  C2(clock_gettime, 1, &t); long till = ns(&t) + 10000000; t.tv_sec = till / 1000000000; t.tv_nsec = till % 1000000000; x = C4(clock_nanosleep, 1, 1, &t, 0); C2(clock_gettime, 1, &u); tell("until a time: result, not before", 2, x, L(ns(&u) >= till)); tell("until one that is over", 1, C4(clock_nanosleep, 1, 1, &t, 0));
  long busy = now_ms(); C2(clock_gettime, 2, &t); while (now_ms() - busy < 30) ; C2(clock_gettime, 2, &u); tell("30 ms of work, the process's own clock went on", 1, L(ns(&u) - ns(&t) > 1000000));
  tell("events by the timer for wfe, says HWCAP", 1, L(!!(aux(AT_HWCAP) & HWCAP_EVTSTRM))); busy = now_ms(); for (int i = 0; i < 20; i++) asm volatile("wfe"); tell("twenty wfe come back", 1, L(now_ms() - busy < 2000));
}
