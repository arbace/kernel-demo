/* A parent that follows its child: ptrace(2), by PTRACE_TRACEME. */
#include "more.h"
#define P(how, p, a, d) C4(ptrace, how, p, a, d)
#define GOOD 1
#define O_FORK 2
#define O_VFORK 4
#define O_CLONE 8
#define O_EXEC 16
#define O_VDONE 32
#define O_EXIT 64
#define O_KILL 0x100000
#define SYSEMU 31
#define SYSEMU_STEP 32
#define SET_INFO 0x4212
static volatile u64 cell[4] = { 0x1111, 0x2222, 0x3333, 0x4444 }; static const volatile u64 fixed_ = 0x5555;
static void stop(void) { me(SIGSTOP); }
static long info_of(long p, siginfo_t *i) { memset(i, 0, sizeof *i); return P(PTRACE_GETSIGINFO, p, 0, i); }
static void quiet(void) { stop(); C1(exit_group, cell[0] == 0x7777 && cell[1] == 0x2222 && fixed_ == 0x8888 ? 11 : 12); }
static void words(void) {
  long p = child(quiet); end_of("a child that asks to be followed stops", state(p)); u64 v = 0, w = 0; long r = P(PTRACE_PEEKDATA, p, &cell[0], &v), r2 = P(PTRACE_PEEKTEXT, p, &cell[2], &w); s("a word, the third: "); num(r); put(' '); hex(v); put(' '); num(r2); put(' '); hex(w); end(); r = P(PTRACE_PEEKDATA, p, (u8 *)cell + 4, &v); s("across two: "); num(r); put(' '); hex(v); end(); tell("no such place, for us none", 2, P(PTRACE_PEEKDATA, p, 8, &v), P(PTRACE_PEEKDATA, p, &cell[0], 8));
  r = P(PTRACE_POKEDATA, p, &cell[0], 0x7777); r2 = P(PTRACE_POKETEXT, p, &fixed_, 0x8888); long r3 = P(PTRACE_POKEDATA, p, 8, 1); tell("written, written where it may only read, nowhere, ours as they were", 5, r, r2, r3, L(cell[0] == 0x1111), L(fixed_ == 0x5555)); tell("the user area by words: there is none here", 2, P(PTRACE_PEEKUSR, p, 0, &v), P(PTRACE_POKEUSR, p, 0, 1));
  struct vec a = { &v, 8 }, b = { (void *)&cell[0], 8 }; v = 0; r = C6(process_vm_readv, p, &a, 1, &b, 1, 0); r2 = v == 0x7777; long r4 = C6(process_vm_writev, p, &a, 1, &b, 1, 0), r5 = C6(process_vm_readv, p, &a, 1, &b, 1, 1); b.p = (void *)8; tell("by the other call: bytes, right, to it, a wrong flag, nowhere", 5, r, r2, r4, r5, C6(process_vm_readv, p, &a, 1, &b, 1, 0));
  r = get(p); tell("all registers: value, bytes, its stack's a multiple of 16", 3, r, L(got_n), L(regs.sp % 16 == 0)); r = get_set(p, NT_PRSTATUS, &regs, 16); r2 = got_n; r3 = get_set(p, NT_PRSTATUS, &regs, 12); r4 = get_set(p, 0x7777, &regs, 16); tell("two of them: value, bytes; 12 bytes, a set that's none, no place", 5, r, r2, r3, r4, P(PTRACE_GETREGSET, p, NT_PRSTATUS, 8));
  tell("wrong: a call there is none of, a signal, an option", 3, P(0x7777, p, 0, 0), P(PTRACE_CONT, p, 0, 99), P(PTRACE_SETOPTIONS, p, 0, 0x4000)); end_of("goes on, and has found them", go(PTRACE_CONT, p, 0));
}
static void asks(void) { long a = C2(kill, 0x3ffffff0, 0), b = C6(getppid, 1, 2, 3, 4, 5, 6), c = C0(getuid), d = C1(close, 77); stop(); C1(exit_group, (a == -3) + 2 * (b == 1234) + 4 * (c == -1) + 8 * (d == -9)); }
static void op_of(long p) {
  struct ptrace_syscall_info i; memset(&i, 0, sizeof i); long r = P(PTRACE_GET_SYSCALL_INFO, p, sizeof i, &i); s("  told: "); num(r); s(", kind "); num(i.op); s(i.arch == 0xc00000b7 ? ", ours" : ", another machine's"); if (i.op == 1) { s(", call "); num(i.entry.nr); s(", first and last "); num(i.entry.args[0]); put(' '); num(i.entry.nr == __NR_getppid || i.entry.nr == __NR_getuid ? i.entry.args[5] : 0); } if (i.op == 2) { s(", value "); num(i.exit.rval); s(i.exit.is_error ? ", a fault" : ", no fault"); } end();
}
static void asks_too(void) { stop(); asks(); }
static void emulated(void) { stop(); long v = C6(getppid, 41, 0, 0, 0, 0, 0); C1(exit_group, v); }
static void calls(void) {
  long p = child(asks_too); state(p); op_of(p); tell("told apart from a trap", 1, P(PTRACE_SETOPTIONS, p, 0, GOOD));
  end_of("into kill", go(PTRACE_SYSCALL, p, 0)); op_of(p); end_of("out of it", go(PTRACE_SYSCALL, p, 0)); op_of(p); end_of("into getppid", go(PTRACE_SYSCALL, p, 0)); op_of(p);
  struct ptrace_syscall_info i; memset(&i, 0, sizeof i); long r0 = P(PTRACE_GET_SYSCALL_INFO, p, 8, &i); P(PTRACE_GET_SYSCALL_INFO, p, sizeof i, &i); i.entry.nr = __NR_getuid; i.entry.args[0] = 77; long r = P(SET_INFO, p, sizeof i, &i); tell("asked for 8 bytes; made another call", 2, r0, r); op_of(p); long f[3]; i.flags = 1; f[0] = P(SET_INFO, p, sizeof i, &i); i.flags = 0; i.op = 2; f[1] = P(SET_INFO, p, sizeof i, &i); i.op = 1; f[2] = P(SET_INFO, p, 8, &i); tell("with a flag; of another kind; too short", 3, f[0], f[1], f[2]);
  end_of("out", go(PTRACE_SYSCALL, p, 0)); P(PTRACE_GET_SYSCALL_INFO, p, sizeof i, &i); i.exit.rval = 1234; i.exit.is_error = 0; tell("its value changed", 1, P(SET_INFO, p, sizeof i, &i)); op_of(p); end_of("into getuid", go(PTRACE_SYSCALL, p, 0)); int none = -1; tell("made no call at all", 1, put_set(p, NT_ARM_SYSTEM_CALL, &none, 4)); get(p); regs.regs[0] = -1; put_regs(p); end_of("out", go(PTRACE_SYSCALL, p, 0)); op_of(p);
  end_of("into close", go(PTRACE_SYSCALL, p, 0)); end_of("on to its own stop", go(PTRACE_CONT, p, 0)); end_of("each as we made it", go(PTRACE_CONT, p, 0));
  p = child(emulated); state(p); P(PTRACE_SETOPTIONS, p, 0, GOOD); long st = go(SYSEMU, p, 0); end_of("a call that stops before it is made, and isn't", st); get(p); tell("its number, its first argument", 2, L(regs.regs[8]), L(regs.regs[0])); regs.regs[0] = 23; put_regs(p); st = go(SYSEMU_STEP, p, 0); end_of("our value given, a step", st); end_of("and the end by it", go(PTRACE_CONT, p, 0));
}
static volatile int seen; static void counts(int sig) { seen = seen * 100 + sig; }
static void sent(void) { on(SIGUSR1, counts, 0, 0); on(SIGUSR2, counts, 0, 0); stop(); me(SIGUSR1); me(SIGUSR1); me(SIGUSR1); mask(0, P_(SIGUSR1), 0); me(SIGUSR1); stop(); C1(exit_group, seen == 1210 ? 21 : 22); }
struct peek { u64 off; u32 flags; int nr; };
static void signals_(void) {
  long p = child(sent); state(p); siginfo_t i; static siginfo_t n[4]; long r = info_of(p, &i); tell("why it stopped: value, signal, code, sent by itself", 4, r, L(i.si_signo), L(i.si_code), L(i.si_pid == p)); end_of("the first", go(PTRACE_CONT, p, 0)); end_of("kept from it, the second", go(PTRACE_CONT, p, 0)); info_of(p, &i); i.si_signo = SIGUSR2; i.si_code = -1; tell("made into another", 1, P(PTRACE_SETSIGINFO, p, 0, &i)); end_of("let through, the third", go(PTRACE_CONT, p, SIGUSR2)); end_of("let through as it is, its stop", go(PTRACE_CONT, p, SIGUSR1));
  u64 m = 0; r = P(PTRACE_GETSIGMASK, p, 8, &m); tell("what it holds back: value, 10 alone, a wrong size", 3, r, L(m == P_(SIGUSR1)), P(PTRACE_GETSIGMASK, p, 4, &m)); C2(kill, p, SIGUSR2); struct peek q = { 0, 0, 4 }; r = P(PTRACE_PEEKSIGINFO, p, &q, n); tell("those that wait for it alone: how many, which", 2, r, L(n[0].si_signo)); q.flags = 1; r = P(PTRACE_PEEKSIGINFO, p, &q, n); tell("for the whole of it", 2, r, L(n[0].si_signo)); q.off = 5; r = P(PTRACE_PEEKSIGINFO, p, &q, n); q.off = 0; q.flags = 8; tell("beyond the last, a wrong flag", 2, r, P(PTRACE_PEEKSIGINFO, p, &q, n));
  m = ~0UL; r = P(PTRACE_SETSIGMASK, p, 8, &m); P(PTRACE_GETSIGMASK, p, 8, &m); tell("all held back but two", 3, r, L(!(m & (P_(SIGKILL) | P_(SIGSTOP)))), L(!!(m & P_(SIGUSR2)))); end_of("so its end is what it had seen", go(PTRACE_CONT, p, 0));
}
static void loops(void) { stop(); asm volatile("mov x9, #5\n1: subs x9, x9, #1\n b.ne 1b\n .globl loops_end\nloops_end: nop\n nop" ::: "x9", "cc"); C1(exit_group, 5); } extern char loops_end[];
static void steps_(void) { long p = child(loops), st = state(p), n = 0; while (n++ < 4000) { st = go(PTRACE_SINGLESTEP, p, 0); if (st >> 8 != SIGTRAP) break; get(p); if (regs.pc == (u64)loops_end) break; } siginfo_t i; info_of(p, &i); tell("step by step to a place: there, its register spent, code", 3, L(regs.pc == (u64)loops_end), L(regs.regs[9]), L(i.si_code)); st = go(PTRACE_SINGLESTEP, p, 0); get(p); tell("one more: bytes on", 1, L(regs.pc - (u64)loops_end)); end_of("goes on", go(PTRACE_CONT, p, 0)); }
static void in_thread(void *x) { stop(); }
static void makes(void) { stop(); int w; long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) C1(exit_group, 1); C4(wait4, p, &w, 0, 0); p = C5(clone, CLONE_VFORK | SIGCHLD, 0, 0, 0, 0); if (!p) C1(exit_group, 2); C4(wait4, p, &w, 0, 0); static struct thread t; start_thread(&t, in_thread, 0); UNTIL(!__atomic_load_n(&t.id, 2), 2000); const char *av[] = { say_at, "7", 0 }, *ev[] = { 0 }; C3(execve, say_at, av, ev); C1(exit_group, 9); }
static void events_(void) {
  long p = child(makes); state(p); tell("events asked for", 1, P(PTRACE_SETOPTIONS, p, 0, GOOD | O_FORK | O_VFORK | O_CLONE | O_EXEC | O_VDONE | O_EXIT | O_KILL));
  for (int k = 0; k < 20; k++) {
    long st = go(PTRACE_CONT, p, 0); int ev = st >= 0 ? st >> 16 : 0; if (st >= 0 && !ev && (st >> 8 & 127) == SIGCHLD && (st & 0xff) == 0x7f) { s("a child's end told"); end(); continue; } s("it "); state_of(st); if (st < 0 || (st & 0xff) != 0x7f) { end(); break; } u64 m = 0; P(PTRACE_GETEVENTMSG, p, 0, &m);
    if (ev == 4) { s("; its number before: "); s(m == (u64)p ? "the same" : "another"); } else if (ev == 5) { s("; whose, told: "); num(m > 0); } else if (ev == 6) { s("; told "); num(m); } end();
    if (ev >= 1 && ev <= 3) { long c = m, e = state(c); s("  the new one "); state_of(e); end(); for (int j = 0; j < 5 && e >= 0 && (e & 0xff) == 0x7f; j++) { e = go(PTRACE_CONT, c, 0); s("  the new one "); state_of(e); if (e >> 16 == 6) { u64 x = 0; P(PTRACE_GETEVENTMSG, c, 0, &x); s(", told "); num(x); } end(); } }
  }
}
static void nothing(void) { stop(); nap(20000); }
static void leaving(void) {
  long p = child(nothing); state(p); tell("let go with a signal", 1, P(PTRACE_DETACH, p, 0, SIGTERM)); end_of("it ends by it", state(p)); p = child(nothing); state(p); tell("let go with a wrong one, then ended", 2, P(PTRACE_DETACH, p, 0, 99), P(PTRACE_KILL, p, 0, 0)); end_of("so", state(p)); tell("one that is gone, one never followed, ourselves", 3, P(PTRACE_CONT, p, 0, 0), P(PTRACE_CONT, 1, 0, 0), P(PTRACE_CONT, C0(getpid), 0, 0));
  p = child(nothing); state(p); P(PTRACE_CONT, p, 0, 0); asleep(p); u64 v; tell("asked while it runs", 2, P(PTRACE_PEEKDATA, p, &cell[0], &v), get(p)); C2(kill, p, SIGKILL); end_of("ended", state(p)); p = child(nothing); state(p); static u8 c[64]; tell("its restartable sequence: bytes, too short a place", 2, P(0x420f, p, 24, c), P(0x420f, p, 8, c)); finish(p);
  p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { long a = P(PTRACE_TRACEME, 0, 0, 0), b = P(PTRACE_TRACEME, 0, 0, 0); C1(exit_group, a == 0 && b == -1 ? 8 : 9); } tell("asked twice to be followed", 1, ends(p) >> 8);
}
void followed(void) { words(); calls(); signals_(); steps_(); events_(); leaving(); }
