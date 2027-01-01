/* The machine's breakpoints and watchpoints, set in a stopped child: NT_ARM_HW_BREAK and NT_ARM_HW_WATCH, a number of them, then address and control for each. */
#include "follow.h"
static struct { u32 info, pad; struct { u64 addr; u32 ctrl, pad; } r[16]; } d;
#define CTRL(type, bytes) (1 | 2 << 1 | (type) << 3 | (bytes) << 5)      /* on, for a program, type 0 run 1 read 2 write 3 both, which bytes */
static u64 cells[4] __attribute__((aligned(32))) = { 1, 2, 3, 4 };
long place_a(long), place_b(long), reads_cell(void *); void writes_cell(void *), writes_byte(void *);
asm(".text\n.type place_a, %function\nplace_a: add x0, x0, #1\n ret\n.type place_b, %function\nplace_b: add x0, x0, #2\n ret\n.type reads_cell, %function\nreads_cell: ldr x0, [x0]\n ret\n.type writes_cell, %function\nwrites_cell: str x0, [x0]\n ret\n.type writes_byte, %function\nwrites_byte: strb wzr, [x0]\n ret\n");
static void walks(void) {
  me(SIGSTOP); long n = place_a(0); n = place_b(n); n = place_a(n); reads_cell(cells); writes_cell(cells); writes_byte((u8 *)cells + 9); writes_byte((u8 *)cells + 12); reads_cell(cells + 3);
  long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { n = place_a(n); writes_cell(cells); C1(exit_group, n); } int st; C4(wait4, p, &st, 0, 0); me(SIGSTOP);      /* a child of the followed one has no marks */
  n = place_a(n); C1(exit_group, n == 5 && st == 5 << 8 ? 42 : 1);
}
static long set(long p, int nt, int n) { return put_set(p, nt, &d, 8 + 16 * n); }
static long now(long p, int nt) { memset(&d, 0, sizeof d); return get_set(p, nt, &d, sizeof d); }
static void where(long p, long st) {
  siginfo_t i; memset(&i, 0, sizeof i); if ((st & 0xff) == 0x7f) { C4(ptrace, PTRACE_GETSIGINFO, p, 0, &i); get(p); } u64 a = (u64)i.si_addr;
  s("  "); state_of(st); if (i.si_signo == SIGTRAP) { s(", code "); num(i.si_code); s(a == (u64)place_a ? ", place a" : a == (u64)place_b ? ", place b" : a - (u64)cells < 32 ? ", cell byte " : ", elsewhere"); if (a - (u64)cells < 32) num(a - (u64)cells); s(regs.pc == (u64)place_a ? ", standing at a" : regs.pc == (u64)place_b ? ", standing at b" : regs.pc == (u64)reads_cell ? ", at the read" : regs.pc == (u64)writes_cell ? ", at the write" : regs.pc == (u64)writes_byte ? ", at the byte's write" : ", standing elsewhere"); } end();
}
void marks(void) {
  long p = child(walks), st, k; state(p);
  k = now(p, NT_ARM_HW_BREAK); int nb = d.info & 255; tell("breakpoints: result, length, how many, the unit's kind", 4, k, got_n, L(nb), L(d.info >> 8 & 255)); k = now(p, NT_ARM_HW_WATCH); int nw = d.info & 255; tell("watchpoints", 4, k, got_n, L(nw), L(d.info >> 8 & 255));
  if (nb < 1 || nw < 1) { finish(p); return; }
  memset(&d, 0, sizeof d); d.r[0].addr = (u64)place_a + 1; d.r[0].ctrl = CTRL(0, 15); tell("a place at an odd address", 1, set(p, NT_ARM_HW_BREAK, 1)); d.r[0].addr = 0xffff800080000000; tell("a kernel's address", 1, set(p, NT_ARM_HW_BREAK, 1));
  d.r[0].addr = (u64)place_a; d.r[0].ctrl = CTRL(2, 15); tell("a write among the breakpoints", 1, set(p, NT_ARM_HW_BREAK, 1)); d.r[0].ctrl = CTRL(0, 5); tell("two bytes apart", 1, set(p, NT_ARM_HW_BREAK, 1)); d.r[0].ctrl = CTRL(0, 0); tell("no bytes", 1, set(p, NT_ARM_HW_BREAK, 1)); d.r[0].ctrl = 0; tell("off", 1, set(p, NT_ARM_HW_BREAK, 1));
  tell("lengths: address alone, a part of one", 2, put_set(p, NT_ARM_HW_BREAK, &d, 16), put_set(p, NT_ARM_HW_BREAK, &d, 10)); d.r[0].addr = (u64)cells; d.r[0].ctrl = CTRL(0, 255); tell("to run among the watchpoints", 1, set(p, NT_ARM_HW_WATCH, 1));
  memset(&d, 0, sizeof d); for (int i = 0; i < 16; i++) d.r[i].addr = (u64)place_a, d.r[i].ctrl = CTRL(0, 15); tell("sixteen of them", 1, set(p, NT_ARM_HW_BREAK, 16)); memset(&d, 0, sizeof d); tell("all off", 1, set(p, NT_ARM_HW_BREAK, nb));

  memset(&d, 0, sizeof d); d.r[0].addr = (u64)place_a; d.r[0].ctrl = CTRL(0, 15); k = set(p, NT_ARM_HW_BREAK, 1); long k2 = now(p, NT_ARM_HW_BREAK); tell("place a marked: result, as it reads back", 4, k, k2, L(d.r[0].addr == (u64)place_a), L(d.r[0].ctrl));
  st = go(PTRACE_CONT, p, 0); where(p, st);
  memset(&d, 0, sizeof d); tell("taken away, b marked", 2, set(p, NT_ARM_HW_BREAK, 1), nb > 1 ? (d.r[1].addr = (u64)place_b, d.r[1].ctrl = CTRL(0, 15), set(p, NT_ARM_HW_BREAK, 2)) : -1);
  st = go(PTRACE_CONT, p, 0); where(p, st); st = go(PTRACE_SINGLESTEP, p, 0); where(p, st); 
  memset(&d, 0, sizeof d); d.r[0].addr = (u64)place_a; d.r[0].ctrl = CTRL(0, 15); tell("a marked, b not", 1, set(p, NT_ARM_HW_BREAK, nb)); st = go(PTRACE_CONT, p, 0); where(p, st); memset(&d, 0, sizeof d); set(p, NT_ARM_HW_BREAK, nb);
  d.r[0].addr = (u64)cells; d.r[0].ctrl = CTRL(1, 255); tell("a cell's reads watched", 1, set(p, NT_ARM_HW_WATCH, 1)); now(p, NT_ARM_HW_WATCH); tell("as it reads back", 2, L(d.r[0].addr == (u64)cells), L(d.r[0].ctrl));
  st = go(PTRACE_CONT, p, 0); where(p, st); memset(&d, 0, sizeof d); d.r[0].addr = (u64)cells; d.r[0].ctrl = CTRL(2, 255); tell("its writes", 1, set(p, NT_ARM_HW_WATCH, 1)); st = go(PTRACE_CONT, p, 0); where(p, st);
  memset(&d, 0, sizeof d); d.r[0].addr = (u64)cells + 8; d.r[0].ctrl = CTRL(2, 0xf0); tell("four bytes of the second", 1, set(p, NT_ARM_HW_WATCH, 1)); st = go(PTRACE_CONT, p, 0); where(p, st);
  memset(&d, 0, sizeof d); d.r[0].addr = (u64)cells + 24; d.r[0].ctrl = CTRL(3, 255); tell("both ways, the last", 1, set(p, NT_ARM_HW_WATCH, 1)); st = go(PTRACE_CONT, p, 0); where(p, st);
  memset(&d, 0, sizeof d); d.r[0].addr = (u64)cells; d.r[0].ctrl = CTRL(2, 255); set(p, NT_ARM_HW_WATCH, 1); memset(&d, 0, sizeof d); d.r[0].addr = (u64)place_a; d.r[0].ctrl = CTRL(0, 15); tell("both marked, then its own child runs over them", 1, set(p, NT_ARM_HW_BREAK, 1));
  st = go(PTRACE_CONT, p, 0); where(p, st); if ((st & 0xff) == 0x7f && (st >> 8 & 255) == SIGCHLD) st = go(PTRACE_CONT, p, SIGCHLD), where(p, st); st = go(PTRACE_CONT, p, 0); where(p, st); memset(&d, 0, sizeof d); set(p, NT_ARM_HW_BREAK, 1); end_of("on to its end", go(PTRACE_CONT, p, 0));
}
