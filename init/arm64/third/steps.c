/* Followed by steps, by calls and by events: ptrace(2)'s SINGLESTEP, SYSCALL, SYSEMU, GET_SYSCALL_INFO, the O_TRACE options, and calls changed on their way in and out. */
#include "follow.h"
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <linux/audit.h>
#define STEP go(PTRACE_SINGLESTEP, p, 0)
static volatile int caught; static void any(int sig) { caught += sig; }
long bare(long n), bare_end(void); void loops(void), loops_end(void), catcher(int), trap9(void);
asm(".text\n.type bare, %function\nbare: mov x8, x0\n mov x0, #1\n svc #0\n.type bare_end, %function\nbare_end: ret\n.type trap9, %function\ntrap9: brk #9\n mov x0, #3\n ret\n");
static void calls(void) { me(SIGSTOP); long a = bare(__NR_getppid), b = bare(__NR_getppid), c = bare(__NR_getppid); C1(exit_group, a == 4321 && b == C0(getpid) && c == 1 ? 42 : 1); }
static void steps_child(void) { on(SIGUSR1, any, 0, 0); me(SIGSTOP); long a = bare(__NR_getpid); trap9(); C1(exit_group, a == C0(getpid) && caught == SIGUSR1 ? 42 : 1); }
static void families(void) {
  me(SIGSTOP); int st; long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) C1(exit_group, 5); C4(wait4, p, &st, 0, 0);
  static u8 room[8192] __attribute__((aligned(16))); p = C5(clone, CLONE_VM | CLONE_VFORK | SIGCHLD, room + 8192, 0, 0, 0); if (!p) { register long x8 asm("x8") = 94, x0 asm("x0") = 6; asm volatile("svc 0" :: "r"(x8), "r"(x0)); } C4(wait4, p, &st, 0, 0);
  const char *av[] = { again_at, "count", 0 }, *ev[] = { 0 }; C3(execve, again_at, av, ev); C1(exit_group, 99);
}
static void filtered(void) {
  C5(prctl, PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0); struct sock_filter f[] = { { BPF_LD | BPF_W | BPF_ABS, 0, 0, 0 }, { BPF_JMP | BPF_JEQ | BPF_K, 0, 1, __NR_getppid }, { BPF_RET | BPF_K, 0, 0, SECCOMP_RET_TRACE | 77 }, { BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ALLOW } }; struct sock_fprog q = { 4, f };
  me(SIGSTOP); C3(seccomp, 1, 0, &q); long a = bare(__NR_getppid), b = bare(__NR_getppid); C1(exit_group, a == C0(getpid) && b == -99 ? 42 : 1);
}
static void nothing(void) { me(SIGSTOP); C1(exit_group, bare(__NR_getppid) == 99 ? 42 : 1); }
static void info(long p) {
  struct ptrace_syscall_info i; memset(&i, 0, sizeof i); long n = C4(ptrace, PTRACE_GET_SYSCALL_INFO, p, sizeof i, &i); s("  "); num(n); s(", kind "); num(i.op); s(", machine "); num(i.arch == AUDIT_ARCH_AARCH64); s(", there "); num(i.instruction_pointer == (u64)bare_end);
  if (i.op == 1) s(", call "), num(i.entry.nr), put(' '), num(i.entry.args[0]); if (i.op == 2) s(", an error "), num(i.exit.is_error); if (i.op == 3) s(", call "), num(i.seccomp.nr), put(' '), num(i.seccomp.ret_data); end();
}
/* on to where the child enters or leaves a call made by `bare` */
static long to_bare(long p) { long st; for (int n = 0; n < 60; n++) { st = go(PTRACE_SYSCALL, p, 0); if ((st & 0xff) != 0x7f) break; get(p); if (regs.pc == (u64)bare_end) break; } return st; }

void steps(void) {
  long p = child(calls), st, k, n; int nr; state(p); tell("options", 1, C4(ptrace, PTRACE_SETOPTIONS, p, 0, PTRACE_O_TRACESYSGOOD | PTRACE_O_EXITKILL)); info(p);
  end_of("into the first call", to_bare(p)); info(p); k = get_set(p, NT_ARM_SYSTEM_CALL, &nr, 4); tell("its number, x0, x7", 4, k, L(nr), regs.regs[0], regs.regs[7]); end_of("out of it", to_bare(p)); info(p); tell("x7", 1, regs.regs[7]); regs.regs[0] = 4321; tell("its result changed", 1, put_regs(p));
  end_of("into the second", to_bare(p)); nr = __NR_getpid; tell("its number changed", 1, put_set(p, NT_ARM_SYSTEM_CALL, &nr, 4)); end_of("out", to_bare(p));
  end_of("into the third", to_bare(p)); nr = -1; tell("no call at all", 1, put_set(p, NT_ARM_SYSTEM_CALL, &nr, 4)); end_of("out", to_bare(p)); tell("its result", 1, regs.regs[0]); end_of("on to its end", go(PTRACE_CONT, p, 0));

  p = child(nothing); state(p); C4(ptrace, PTRACE_SETOPTIONS, p, 0, PTRACE_O_TRACESYSGOOD | PTRACE_O_EXITKILL); for (n = 0, st = 0; n < 60; n++) { st = go(PTRACE_SYSEMU, p, 0); if ((st & 0xff) != 0x7f) break; get(p); if (regs.pc == (u64)bare_end) break; regs.regs[0] = 0; put_regs(p); }
  end_of("calls that are only shown: the first", st); info(p); regs.regs[0] = 99; put_regs(p); st = go(PTRACE_SYSEMU_SINGLESTEP, p, 0); get(p); end_of("a step from there", st); tell("instructions on, x0", 2, L(regs.pc - (u64)bare_end) != 0, regs.regs[0]); end_of("on to its end", go(PTRACE_CONT, p, 0));

  p = child(steps_child); state(p); for (n = 0, st = 0; n < 2000; n++) { st = STEP; if ((st & 0xff) != 0x7f) break; get(p); if (regs.pc == (u64)bare) break; } end_of("by steps to a place", st); s("then, in instructions:"); for (n = 0; n < 3; n++) { u64 was = regs.pc; st = STEP; get(p); put(' '); num((long)(regs.pc - was) / 4); } tell("; over a call, its result right", 1, L(regs.regs[0] == p)); end_of("stopped", st);
  siginfo_t i; k = C4(ptrace, PTRACE_GETSIGINFO, p, 0, &i); tell("why: result, signal, code, at the instruction", 4, k, L(i.si_signo), L(i.si_code), L((u64)i.si_addr == regs.pc));
  st = go(PTRACE_SINGLESTEP, p, SIGUSR1); get(p); end_of("a step with a signal for it", st); tell("it stands at the handler's first, x0", 2, L(regs.pc == (u64)any), regs.regs[0]); u64 out = regs.regs[30];
  for (n = 0; n < 200; n++) { st = STEP; get(p); if (regs.pc == out) break; } tell("the handler left by steps: at its way back", 1, L(regs.pc == out)); st = STEP; st = STEP; get(p); end_of("two steps, over the call that ends it", st); tell("where it was", 1, L(regs.pc == (u64)bare_end || regs.pc == (u64)bare_end + 4));
  for (n = 0; n < 2000; n++) { if (regs.pc == (u64)trap9) break; st = STEP; if ((st & 0xff) != 0x7f) break; get(p); } st = STEP; get(p); C4(ptrace, PTRACE_GETSIGINFO, p, 0, &i); end_of("a step onto a brk", st); tell("code, still there", 2, L(i.si_code), L(regs.pc == (u64)trap9)); regs.pc += 4; put_regs(p); st = STEP; get(p); C4(ptrace, PTRACE_GETSIGINFO, p, 0, &i); tell("moved on, a step: code, instructions", 2, L(i.si_code), L(regs.pc - (u64)trap9) / 4);
  end_of("on to its end", go(PTRACE_CONT, p, 0));

  p = child(families); state(p); u64 msg = 0; C4(ptrace, PTRACE_SETOPTIONS, p, 0, PTRACE_O_EXITKILL | PTRACE_O_TRACEFORK | PTRACE_O_TRACEVFORK | PTRACE_O_TRACECLONE | PTRACE_O_TRACEVFORKDONE | PTRACE_O_TRACEEXEC | PTRACE_O_TRACEEXIT); long q = 0;
  for (n = 0; n < 40; n++) { st = go(PTRACE_CONT, p, (n && st >> 16 == 0 && (st >> 8 & 255) == SIGCHLD) ? SIGCHLD : 0); int ev = st >> 16; end_of("a family", st); if ((st & 0xff) != 0x7f) break; if (ev) C4(ptrace, PTRACE_GETEVENTMSG, p, 0, &msg);
    if (ev == 1 || ev == 2 || ev == 3) { q = msg; long t = state(q); end_of("  the new one", t); t = go(PTRACE_CONT, q, 0); while ((t & 0xff) == 0x7f) { end_of("  it", t); t = go(PTRACE_CONT, q, 0); } end_of("  its end", t); } if (ev == 6) tell("  about to end, by", 1, L(msg)); }

  p = child(filtered); state(p); C4(ptrace, PTRACE_SETOPTIONS, p, 0, PTRACE_O_EXITKILL | PTRACE_O_TRACESECCOMP); st = go(PTRACE_CONT, p, 0); end_of("a filter asks us", st); info(p); C4(ptrace, PTRACE_GETEVENTMSG, p, 0, &msg); tell("its number", 1, msg); nr = __NR_getpid; tell("another call", 1, put_set(p, NT_ARM_SYSTEM_CALL, &nr, 4));
  st = go(PTRACE_CONT, p, 0); end_of("again", st); nr = -1; put_set(p, NT_ARM_SYSTEM_CALL, &nr, 4); get(p); regs.regs[0] = -99; tell("none, but a result", 1, put_regs(p)); end_of("on to its end", go(PTRACE_CONT, p, 0));
}
