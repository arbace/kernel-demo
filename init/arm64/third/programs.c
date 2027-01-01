/* Other programs begun from ours: what execve(2) leaves and clears (`again` says it), a 32-bit program (`a32`), and a core file, its notes read back: core(5), elf(5). */
#include "tries.h"
#include "fp.h"
#include <linux/personality.h>
static int st; static long end_of_child(long p) { if (p < 0) return p; C4(wait4, p, &st, 0, 0); return st & 0x7f ? -(st & 0x7f) : st >> 8; }
static long run(const char *path, const char *arg, void (*before)(void)) {
  long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { if (before) before(); const char *av[] = { path, arg, 0 }, *ev[] = { "A=1", 0 }; long k = C3(execve, path, av, ev); C1(exit_group, 100 - k); for (;;) ; } return end_of_child(p);
}
static void other(int sig) { }
static void much(void) {
  static vecs v; stack_t t = { other_stack, 0, sizeof other_stack }; C2(sigaltstack, &t, 0); on(SIGUSR1, other, 0, 0); on(SIGUSR2, (void *)1, 0, 0); mask(SIG_BLOCK, MASK(40), 0);
  C5(prctl, PR_SET_TAGGED_ADDR_CTRL, 1, 0, 0, 0); C5(prctl, PR_PAC_SET_ENABLED_KEYS, 15, 1, 0, 0); set_tls(0x4444); pattern(&v, 33); load_vecs(&v);
}
static void counterless(void) { C5(prctl, PR_SET_TSC, PR_TSC_SIGSEGV, 0, 0, 0); }
static void as_32(void) { C1(personality, PER_LINUX32); }
static void no_bypass(void) { C5(prctl, PR_SET_SPECULATION_CTRL, 0, PR_SPEC_DISABLE_NOEXEC, 0, 0); }
static void small_stack(void) { u64 l[2] = { 128 * 1024, 128 * 1024 }; C4(prlimit64, 0, 3, l, 0); C1(personality, ADDR_NO_RANDOMIZE); }
static void threads_go(void *a) { nap(5000); }
static void many(void) { static struct thread t[2]; start_thread(&t[0], threads_go, 0); start_thread(&t[1], threads_go, 0); }

/* the notes of the file `core`: type and size of each */
static u8 file[65536] __attribute__((aligned(8)));
static void notes(void) {
  long f = C3(openat, -100, "core", 0); if (f < 0) { tell("no core file", 1, f); return; } long n = C3(read, f, file, sizeof file); C1(close, f); C3(unlinkat, -100, "core", 0);
  Elf64_Ehdr *e = (void *)file; if (n < 64 || *(u32 *)file != 0x464c457f) { tell("a file that is no core", 1, n); return; } tell("a core file: type, machine", 2, L(e->e_type), L(e->e_machine)); Elf64_Phdr *h = (void *)(file + e->e_phoff);
  for (int i = 0; i < e->e_phnum; i++) if (h[i].p_type == PT_NOTE) {
    if (h[i].p_offset + h[i].p_filesz > n) { s("  notes beyond what we read"); end(); return; }
    u8 *p = file + h[i].p_offset, *z = p + h[i].p_filesz; while (p + 12 <= z) { Elf64_Nhdr *m = (void *)p; u8 *b = p + 12 + ((m->n_namesz + 3) & ~3U); s("  note "); hex(m->n_type); if (m->n_type != 0x46494c45 && m->n_type != NT_AUXV) s(", bytes "), num(m->n_descsz);
      if (m->n_type == NT_PRSTATUS) s(", signal "), num(*(unsigned short *)(b + 12)), s(((struct user_pt_regs *)(b + 112))->regs[19] == 0x1919 ? ", x19 as set" : ""); if (m->n_type == NT_PRFPREG) s(", begins "), hex(*(u64 *)b); if (m->n_type == NT_ARM_TLS) s(", begins "), hex(*(u64 *)b); if (m->n_type == NT_ARM_SYSTEM_CALL) s(", "), num(*(int *)b); end(); p = b + ((m->n_descsz + 3) & ~3U); }
  }
}
static void dumps(int more) {
  u64 l[2] = { 1UL << 26, 1UL << 26 }; C4(prlimit64, 0, 4, l, 0); static vecs v; if (more) { static struct thread t; start_thread(&t, threads_go, 0); nap(10); }
  pattern(&v, 44); set_tls(0x4545); load_vecs(&v); asm volatile("mov x19, #0x1919\n mov x0, #16\n str x0, [x0]" ::: "x0", "x19");
}

void programs(void) {
  tell("a plain start", 1, run(again_at, 0, 0)); tell("after much was set: its end", 1, run(again_at, 0, much)); tell("no counter, then its use", 1, run(again_at, "count", counterless)); tell("a stack of 128 KB at a fixed place", 1, run(again_at, 0, small_stack)); tell("begun by one with two more threads", 1, run(again_at, 0, many));
  tell("32-bit personality", 1, run(again_at, 0, as_32)); tell("store bypass off until now", 1, run(again_at, 0, no_bypass)); tell("a program that isn't, a directory, a file that is none", 3, run("./nothing", 0, 0), run("/", 0, 0), ({ long f = C4(openat, -100, "plain", 0101, 0755); C3(write, f, "\177ELFx", 5); C1(close, f); long r = run("./plain", 0, 0); C3(unlinkat, -100, "plain", 0); r; }));
  C3(unlinkat, -100, "core", 0); for (int k = 0; k < 2; k++) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { dumps(k); C1(exit_group, 0); for (;;) ; } long r = end_of_child(p); tell(k ? "one with a thread falls: signal, core" : "one that falls: signal, core", 2, -r, L(st >> 7 & 1)); notes(); }
  s("a 32-bit program"); end(); tell("its end, 42 when all of it was done, 108 where there is no such machine", 1, run(a32_at, 0, 0));
}
