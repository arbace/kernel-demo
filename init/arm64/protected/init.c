/* Copyright (c) the Arbace authors (LICENSE.md)
 * SPDX-License-Identifier: MIT
 * Another process 1 for an arm64 kernel: a protected guest of its own inside /dev/kvm (the machine type's protected bit, no firmware), and beside it the ways into the hypervisor's code
 * that the ninth didn't take: a 32-bit guest, machines made and never run, many machines one after another, a processor that goes and comes back.
 * From Documentation/virt/kvm/arm/pkvm.rst and hypercalls.rst, the uapi headers and Arm's manual. It prints answers, exits, registers; no times and no addresses of the kernel. */
#include "abi.h"
#include <linux/kvm.h>
#define offsetof(t, m) __builtin_offsetof(t, m)
char line[1200]; int at;
extern char guest_code[], guest_end[], guest_two[], guest_poison[], guest_drop[], guest_small[], guest_old[], guest32[], guest32_end[];
enum { RAM = 0x40000000, VEC = 0x800, STACK = 0x8000, PT = 0x10000, SIZE = 4 << 20, LATE = 0x50000000, LSIZE = 1 << 20, IO = 0x09000000, DIST = 0x08000000, REDIST = 0x080a0000, PAGE = 4096 };
enum { PROT = 1, GIC = 2 };
static const char *const why[] = { "unknown", "exception", "io", "hypercall", "debug", "halted", "mmio", "irq window", "shut down", "failed entry", "interrupted" };
static long kvm, vm, gic, cpu[2], run_size; static struct kvm_run *run[2]; static u8 *mem, *late; static int prot, quiet, cpus = 1, hold;
#define CORE(x) (KVM_REG_ARM64 | KVM_REG_SIZE_U64 | KVM_REG_ARM_CORE | KVM_REG_ARM_CORE_REG(x))
static u64 reg(long f, u64 id) { u64 v = 0; struct kvm_one_reg r = { id, (u64)&v }; long e = sys(ioctl, f, KVM_GET_ONE_REG, &r); return e ? (u64)e : v; }
static long put_reg(long f, u64 id, u64 v) { struct kvm_one_reg r = { id, (u64)&v }; return sys(ioctl, f, KVM_SET_ONE_REG, &r); }
static long slot(int no, u64 gpa, u64 size, void *p, u32 fl) { struct kvm_userspace_memory_region m = { no, fl, gpa, size, (u64)p }; return sys(ioctl, vm, KVM_SET_USER_MEMORY_REGION, &m); }
static long attr(long f, int g, u64 a, void *p, int put_) { struct kvm_device_attr x = { 0, g, a, (u64)p }; return sys(ioctl, f, put_ ? KVM_SET_DEVICE_ATTR : KVM_GET_DEVICE_ATTR, &x); }
static void on_cpu(int c) { u64 m = 1ul << (cpus > 1 ? c : 0); sys(sched_setaffinity, 0, 8, &m); }
/* a number the kernel tells in a file, after a word */
static long told(const char *f, const char *w) { long v = 0; char *p = text; u64 n = length(w); if (read_all(f) <= 0) return -1; while (*p && !same(p, w, n)) p++; if (!*p) return -2; for (p += n; *p == ' ' || *p == '\t'; p++) ; for (; *p >= '0' && *p <= '9'; p++) v = v * 10 + *p - '0'; return v; }

/* the host's own look at a page the guest may own: the number there, or the signal */
static volatile int hit, hit_code; static volatile u64 hit_at;
static void segv(int n, info_t *i, ctx_t *c) { hit = n; hit_code = i->code; hit_at = i->addr; c->pc += 4; }
static void peek(const char *w, u8 *p) {
  u64 v = 0; hit = 0; asm volatile("ldr %0, [%1]" : "+r"(v) : "r"(p) : "memory"); s("  the host reads "); s(w); s(": ");
  if (hit) { s("refused, signal "); num(hit); s(" code "); num(hit_code); s(hit_at == (u64)p ? " at its place" : " elsewhere"); } else hex(v); end();
}
static void poke(const char *w, u8 *p, u64 v) { hit = 0; asm volatile("str %0, [%1]" :: "r"(v), "r"(p) : "memory"); s("  the host writes "); s(w); s(": "); if (hit) { s("refused, signal "); num(hit); s(" code "); num(hit_code); } else s("done"); end(); }

/* what the guest asks the host to do, by a write to IO + 0x100 */
static void act(int k) {
  if (k == 1) { peek("a page of the guest", late); poke("a page of the guest", late + 16, 0x11); peek("a page nobody touched", late + 0x5000); peek("the guest's code", mem); }
  if (k == 2) { peek("the page shared", late); peek("the other one", late + 0x1000); peek("its neighbour, not shared", late + 0x2000); poke("the page shared", late + 0x10, 0x77665544); }
  if (k == 3) { peek("the page no longer shared", late); poke("the page no longer shared", late + 16, 0x12); peek("the other one", late + 0x1000); }
  if (k == 4) { int p[2]; u64 v = 0x99; sys(pipe2, p, 0x800); long w = sys(write, p[1], late + 0x3000, 8), r = sys(read, p[0], &v, 8); tell("  the host's kernel copies out of a page of the guest", w, r); if (w == 8) { s("  what it found "); hex(v); end(); } sys(close, p[0]); sys(close, p[1]); peek("that page after it", late + 0x3000);
    long f = file("/proc/self/mem", 0); v = 0x99; r = sys(pread64, f, &v, 8, late + 0x3000); sys(close, f); s("  the host's kernel reads that page by its own address: "); num(r); put(' '); hex(v); end(); peek("that page after it", late + 0x3000); }
  if (k == 5) { u64 b[16] = { 0 }; struct kvm_dirty_log dl = { 0, 0, { b } }; tell("  memory while it runs: taken away, a new one read only, a new one watched, a new one, the pages written", slot(1, LATE, 0, late, 0), slot(3, 0x70000000, PAGE, late, KVM_MEM_READONLY), slot(4, 0x71000000, PAGE, late, KVM_MEM_LOG_DIRTY_PAGES), slot(5, 0x72000000, PAGE, mem + SIZE - PAGE, 0), sys(ioctl, vm, KVM_GET_DIRTY_LOG, &dl)); tell("  and back", slot(1, LATE, LSIZE, late, 0)); }
  if (k == 6) tell("  kB held down for the guest", told("/proc/self/status", "VmLck:"));
  if (k == 7) hold = 1;
  if (k == 8) { static const char d[] = "/sys/kernel/mm/transparent_hugepage/khugepaged/"; tell("  made old, and small pages made large", say("/sys/kernel/mm/transparent_hugepage/khugepaged/scan_sleep_millisecs", "10"), sys(madvise, late, LSIZE, 20), sys(madvise, mem, SIZE, 14), sys(madvise, mem, SIZE, 20)); nap(200); say("/sys/kernel/mm/transparent_hugepage/khugepaged/scan_sleep_millisecs", "10000"); }
}
static volatile int rang; static void rung(int n) { rang = 1; }
static void alarm(long sec) { ts_t t[2] = { { 0, 0 }, { sec, 0 } }; rang = 0; sys(setitimer, 0, t, 0); }
/* one processor until it stops for good, or half a minute; what each stop was */
static long go(int c, int most) {
  struct kvm_run *r = run[c]; on_cpu(c); alarm(30);
  for (int k = 0; k < most; k++) {
    if (hold == 2) { hold = 0; r->immediate_exit = 1; long e = sys(ioctl, cpu[c], KVM_RUN, 0); r->immediate_exit = 0; tell("  asked to stop at once", e); s("  its place "); hex(reg(cpu[c], CORE(regs.pc))); end(); }
    long e = sys(ioctl, cpu[c], KVM_RUN, 0); int x = r->exit_reason; if (e == -4 && x == KVM_EXIT_INTR) { if (!rang) continue; s("  cpu "); num(c); s(": no stop in half a minute"); end(); return -1; }
    if (e < 0) { s("  cpu "); num(c); s(": the run is refused, "); num(e); s(", exit "); num(x); end(); return e; }
    if (quiet && x == KVM_EXIT_MMIO) return 0;
    s("  cpu "); num(c); s(": "); if (x < 11) s(why[x]); else num(x);
    if (x == KVM_EXIT_MMIO) {
      u64 v = 0, a = r->mmio.phys_addr; s(r->mmio.is_write ? " write " : " read "); hex(a); put(' '); num(r->mmio.len);
      if (r->mmio.is_write) { memcpy(&v, r->mmio.data, r->mmio.len); put(' '); hex(v); end(); if (a == IO + 0x100) act(v); if (a == IO + 0xe00) return 1; } else { v = 0x8182838485868788; memcpy(r->mmio.data, &v, r->mmio.len); end(); if (hold == 1) hold = 2; }
      continue; }
    if (x == KVM_EXIT_SYSTEM_EVENT) { s(", kind "); num(r->system_event.type); }
    if (x == KVM_EXIT_FAIL_ENTRY) { s(", reason "); hex(r->fail_entry.hardware_entry_failure_reason); }
    end(); return x; }
  tell("  still going", most); return -1;
}
static void a_gic(void) {
  struct kvm_create_device d = { KVM_DEV_TYPE_ARM_VGIC_V3, 0, 0 }; long r = sys(ioctl, vm, KVM_CREATE_DEVICE, &d); gic = d.fd; u64 a = DIST, b = REDIST; u32 n = 96; if (r) { gic = -1; tell("a gic", r); return; }
  tell("a gic, its places, its lines, ready", r, attr(gic, KVM_DEV_ARM_VGIC_GRP_ADDR, KVM_VGIC_V3_ADDR_TYPE_DIST, &a, 1), attr(gic, KVM_DEV_ARM_VGIC_GRP_ADDR, KVM_VGIC_V3_ADDR_TYPE_REDIST, &b, 1), attr(gic, KVM_DEV_ARM_VGIC_GRP_NR_IRQS, 0, &n, 1), attr(gic, KVM_DEV_ARM_VGIC_GRP_CTRL, KVM_DEV_ARM_VGIC_CTRL_INIT, 0, 1));
}
static void place(char *from, char *to) { memset(mem, 0, 1 << 20); memset(late, 0, LSIZE); memcpy(mem, from, to - from); for (int i = 0; i < 256; i++) *(u64 *)(late + i * PAGE) = 0xa000 + i; u64 *pt = (void *)(mem + PT); pt[0] = 0x401; pt[1] = 0x40000000 | 0x705; }
/* a machine: its kind, its processors, their features; -1 if it can't be made */
static int machine(int how, int n, u32 feature) {
  vm = sys(ioctl, kvm, KVM_CREATE_VM, how & PROT ? 40 | KVM_VM_TYPE_ARM_PROTECTED : 40); if (vm < 0) { tell("a machine can't be made", vm); return -1; }
  gic = -1; cpu[1] = -1; long a = slot(0, RAM, SIZE, mem, 0), b = slot(1, LATE, LSIZE, late, 0); struct kvm_vcpu_init in = { 0 }; long t = sys(ioctl, vm, KVM_ARM_PREFERRED_TARGET, &in); if (t) in.target = KVM_ARM_TARGET_GENERIC_V8;
  if (!quiet) tell("a machine, its memory, the kind of its cpu", a, b, t, in.target);
  for (int c = 0; c < n; c++) { cpu[c] = sys(ioctl, vm, KVM_CREATE_VCPU, c); run[c] = (void *)sys(mmap, 0, run_size, 3, 1, cpu[c], 0); in.features[0] = 1 << KVM_ARM_VCPU_PSCI_0_2 | feature | (c ? 1 << KVM_ARM_VCPU_POWER_OFF : 0); long e = sys(ioctl, cpu[c], KVM_ARM_VCPU_INIT, &in); if (!quiet || e) tell("  a cpu", cpu[c] > 0 ? 0 : cpu[c], e); if (e) return 1; }
  if (how & GIC) a_gic(); return 0;
}
static void from(int c, char *entry, u64 x0) { put_reg(cpu[c], CORE(regs.pc), RAM + (entry - guest_code)); put_reg(cpu[c], CORE(regs.regs[0]), x0); put_reg(cpu[c], CORE(regs.pstate), 0x3c5); }
static void gone(int n) { for (int c = 0; c < n; c++) { sys(munmap, run[c], run_size); if (cpu[c] >= 0) sys(close, cpu[c]); } if (gic >= 0) sys(close, gic); long r = sys(close, vm); if (!quiet) tell("  gone", r); }
static void left_over(void) { int z = 0, o = 0; hit = 0; for (int i = 0; i < 1024; i++) { volatile u64 *p = (void *)(mem + i * PAGE); u64 any = 0; for (int k = 0; k < 512; k++) any |= p[k]; any ? o++ : z++; } int lz = 0; for (int i = 0; i < 256; i++) lz += !*(volatile u64 *)(late + i * PAGE); tell("  the memory given back: pages empty, not empty, of the other emptied, refused", z, o, lz, hit); tell("  kB still held down", told("/proc/self/status", "VmLck:")); }

static void whole(int how, const char *w) {
  s(w); end(); place(guest_code, guest_end); if (machine(how, 2, 0)) return; tell("  what it can: gic, psci, cpus, sizes, watched memory, single steps", sys(ioctl, vm, KVM_CHECK_EXTENSION, KVM_CAP_IRQCHIP), sys(ioctl, vm, KVM_CHECK_EXTENSION, KVM_CAP_ARM_PSCI_0_2), sys(ioctl, vm, KVM_CHECK_EXTENSION, KVM_CAP_MAX_VCPUS), sys(ioctl, vm, KVM_CHECK_EXTENSION, KVM_CAP_ARM_VM_IPA_SIZE), sys(ioctl, vm, KVM_CHECK_EXTENSION, KVM_CAP_READONLY_MEM), sys(ioctl, vm, KVM_CHECK_EXTENSION, KVM_CAP_SET_GUEST_DEBUG));
  from(0, guest_code, how); go(0, 400); go(1, 40); go(0, 400);
  if (how & PROT) { from(1, guest_drop, 0); struct kvm_mp_state m = { KVM_MP_STATE_RUNNABLE }; tell("  the other cpu awake", sys(ioctl, cpu[1], KVM_SET_MP_STATE, &m)); go(1, 40); go(1, 2); }
  gone(2); left_over();
}
static void one(int how, char *entry, const char *w) { s(w); end(); place(guest_code, guest_end); if (machine(how, 1, 0)) return; from(0, entry, how); go(0, 60); gone(1); left_over(); }
static long small(int how) { if (machine(how, 1, 0)) return -1; memcpy(mem, guest_small, 64); from(0, guest_code, 0); long r = go(0, 3); gone(1); return r; }
static void narrow(void) { s("a guest of 32 bits"); end(); place(guest32, guest32_end); int r = machine(GIC, 1, 1 << KVM_ARM_VCPU_EL1_32BIT); if (r < 0) return; if (!r) { put_reg(cpu[0], CORE(regs.pc), RAM); put_reg(cpu[0], CORE(regs.pstate), 0x1d3); go(0, 60); } gone(1); }

__attribute__((used)) void start(long *sp) {
  if (sys(getpid) != 1) { s("init: not process 1, nothing done"); end(); sys(exit_group, 2); for (;;) ; }
  s("init: begins, process 1"); end(); sys(mkdirat, -100, "/proc", 0755); sys(mkdirat, -100, "/sys", 0755); sys(mkdirat, -100, "/dev", 0755); tell("init: /proc, /sys, /dev", sys(mount, "proc", "/proc", "proc", 0, 0), sys(mount, "sysfs", "/sys", "sysfs", 0, 0), sys(mount, "dev", "/dev", "devtmpfs", 0, 0));
  on(SEGV, segv, SIGINFO); on(ALRM, rung, 0); u64 m = 0; sys(sched_getaffinity, 0, 8, &m); cpus = m & 2 ? 2 : 1; kvm = file("/dev/kvm", 2); run_size = sys(ioctl, kvm, KVM_GET_VCPU_MMAP_SIZE, 0); tell("init: part protected, its file, the processors", kvm > 0 ? 1 : kvm, cpus);
  if (kvm > 0) {
    mem = map(2 * SIZE, 7); mem = (void *)((L(mem) + SIZE - 1) & -L(SIZE)); late = map(LSIZE, 3); sys(madvise, mem, SIZE, 15); sys(madvise, late, LSIZE, 15);
    long p = sys(ioctl, kvm, KVM_CREATE_VM, 40 | KVM_VM_TYPE_ARM_PROTECTED); prot = p > 0; tell("a protected machine, one of a wrong kind", prot ? 1 : p, sys(ioctl, kvm, KVM_CREATE_VM, 1ul << 30)); if (p > 0) tell("  gone without a run", sys(close, p));
    if (prot) { whole(PROT | GIC, "a protected guest with a gic"); whole(PROT, "a protected guest without a gic"); one(PROT, guest_poison, "a protected guest whose page the host's kernel takes back"); }
    whole(GIC, "a guest like others, with the same program"); one(0, guest_poison, "a guest like others whose page is read"); one(0, guest_old, "a guest whose pages grow old"); narrow();
    if (cpus > 1) { on_cpu(0); tell("the other processor goes and comes back", say("/sys/devices/system/cpu/cpu1/online", "0"), say("/sys/devices/system/cpu/cpu1/online", "1")); on_cpu(1); tell("  now on it", sys(sched_yield)); }
    { int ok = 0, n = prot ? 40 : 260; quiet = 1; long a = 0; for (int k = 0; k < n; k++) { if (k == 8) { nap(300); a = told("/proc/meminfo", "MemFree:"); } if (cpus > 1) on_cpu(k & 1); ok += small(prot ? PROT : 0) == 0; } nap(300); long b = told("/proc/meminfo", "MemFree:"); quiet = 0; tell("machines one after another, those that ran, less than 2 MB lost", n, ok, a - b < 2048); }
    on_cpu(0); if (cpus > 1) one(prot ? PROT : 0, guest_poison, "and once more");
  }
  s(kvm > 0 ? "init: part protected: through" : "init: part protected: NOT THROUGH"); end();
  long n = sys(syslog, 3, text, sizeof text - 1); text[n > 0 ? n : 0] = 0; tell("init: the kernel's complaints of itself in its log", L(times("WARNING: ") + times("BUG: ") + times("Internal error") + times("Unable to handle"))); s("init: ends"); end(); nap(200); sys(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); for (;;) nap(1000);
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
/* what runs inside. x28: where a number is said to the outside; x19: bit 0 a protected guest, bit 1 a gic */
asm(R"(
.arch_extension fp
.arch_extension simd
.macro said v
  str \v, [x28]
.endm
.macro knock n
  mov x0, #\n
  str x0, [x28, #0x100]
.endm
.macro ask n, a=0, b=0
  ldr x0, =\n
  ldr x1, =\a
  mov x2, #\b
  mov x3, xzr
  hvc #0
  str x0, [x28, #8]
.endm
.macro rd r
  mov x2, #0xdead
  mrs x2, \r
  said x2
.endm
.macro wr r, v
  mov x2, #\v
  msr \r, x2
  isb
.endm
.macro slotv to
  .balign 128
  b \to
.endm
.pushsection .rodata
.balign 4096
.globl guest_code, guest_end, guest_two, guest_poison, guest_drop, guest_small, guest_old, guest32, guest32_end
guest_code:
  b 1f
.balign 2048
vectors:
  slotv wrong
  slotv wrong
  slotv wrong
  slotv wrong
  slotv sync
  slotv irq
  slotv wrong
  slotv wrong
  .rept 8
  slotv wrong
  .endr
sync:
  mrs x9, esr_el1
  str x9, [x28, #0x10]
  lsr x9, x9, #26
  cmp x9, #0x15
  b.eq 2f
  mrs x9, elr_el1
  add x9, x9, #4
  msr elr_el1, x9
2: eret
wrong:
  mov x9, #0xbad
  str x9, [x28, #0x18]
  mrs x9, esr_el1
  str x9, [x28, #0x18]
  str x9, [x28, #0xe00]
irq:
  mrs x9, icc_iar1_el1
  str x9, [x28, #0x20]
  cmp x9, #27
  b.ne 2f
  msr cntv_ctl_el0, xzr
2: msr icc_eoir1_el1, x9
  add x20, x20, #1
  isb
  eret
1: mov x19, x0
  mov x20, xzr
  ldr x28, =0x09000000
  adr x1, vectors
  msr vbar_el1, x1
  isb
  said x19
  ldr w2, [x28, #0x40]
  said x2
  /* who is outside, and what it offers */
  ask 0x8600ff01
  ask 0x86000000
  ask 0xc6000002
  ask 0xc6000002, 1
  ask 0x84000000
  ask 0x80000000
  /* memory by a fault: what the host left there, what the guest writes */
  ldr x10, =0x50000000
  ldr x2, [x10]
  said x2
  mov x2, #0x4242
  str x2, [x10]
  mov x2, #0x4343
  str x2, [x10, #0x2000]
  knock 6
  knock 1
  /* shared: one that is there, one never touched; wrong ones */
  ask 0xc6000003, 0x50000000
  ask 0xc6000003, 0x50001000
  ask 0xc6000003, 0x50000000
  ask 0xc6000003, 0x50000008
  ask 0xc6000003, 0x50000000, 1
  knock 2
  ldr x2, [x10, #0x10]
  said x2
  ask 0xc6000004, 0x50000000
  ask 0xc6000004, 0x50000000
  ask 0xc6000004, 0x50002000
  ask 0xc6000004, 0x50000004
  ask 0xc6000004, 0x50004000
  knock 3
  ldr x2, [x10]
  said x2
  knock 5
  /* registers that trap */
  rd id_aa64pfr0_el1
  rd id_aa64pfr1_el1
  rd id_aa64dfr0_el1
  rd id_aa64isar0_el1
  rd id_aa64isar1_el1
  rd id_aa64mmfr0_el1
  rd id_aa64mmfr1_el1
  rd id_aa64mmfr2_el1
  rd s3_0_c0_c4_7
  rd id_pfr0_el1
  rd id_isar0_el1
  rd mvfr0_el1
  rd s3_0_c0_c3_7
  rd revidr_el1
  rd midr_el1
  rd ctr_el0
  rd clidr_el1
  wr csselr_el1, 0
  rd ccsidr_el1
  rd s3_1_c0_c0_2
  rd s3_1_c0_c0_4
  rd mdscr_el1
  wr dbgbvr0_el1, 0x77
  rd dbgbvr0_el1
  rd oslsr_el1
  wr oslar_el1, 0
  rd actlr_el1
  rd s3_0_c5_c3_0
  rd pmcr_el0
  rd s3_0_c10_c4_0
  rd cntp_ctl_el0
  mov x2, xzr
  dc isw, x2
  said x2
  ldr x0, =0x84000000
  mov x1, xzr
  smc #0
  said x0
  .inst 0x04bf5000
  .inst 0x00000000
  svc #7
  brk #3
  /* a page nobody has, by an instruction that doesn't say what it wanted: a protected guest gets a fault, for others the host gives up */
  tbz x19, #0, 2f
  mov x4, x28
  ldp x2, x3, [x4, #0x80]
2:
  /* its own page table */
  ldr x1, =0x00000004ff
  msr mair_el1, x1
  ldr x1, =0x40010000
  msr ttbr0_el1, x1
  ldr x1, =0x200803519
  msr tcr_el1, x1
  isb
  tlbi vmalle1
  dsb ish
  isb
  mrs x1, sctlr_el1
  mov x2, #0x1005
  orr x1, x1, x2
  msr sctlr_el1, x1
  isb
  ldr x1, =0x40200000
  ldr x2, [x1]
  said x2
  at s1e1r, x1
  isb
  mrs x2, par_el1
  ubfx x2, x2, #0, #1
  said x2
  /* a vector that outlives a stop */
  mov x1, #3 << 20
  msr cpacr_el1, x1
  isb
  mov x1, #0x5a5a
  fmov d9, x1
  fadd d10, d9, d9
  said x1
  fmov x2, d9
  said x2
  /* the second processor */
  ldr x0, =0xc4000003
  mov x1, #1
  adr x2, guest_two
  mov x3, #0x99
  hvc #0
  said x0
  str x0, [x28, #0xe00]
  tbz x19, #1, 9f
  /* the gic, and every register of a processor's side of it */
  ldr x1, =0x08000000
  mov w2, #0x13
  str w2, [x1]
  ldr x3, =0x080a0000
  ldr w2, [x3, #0x14]
  bic w2, w2, #2
  str w2, [x3, #0x14]
  add x4, x3, #0x10000
  ldr w2, =0xfffffffe
  str w2, [x4, #0x80]
  mov w2, #1 << 27
  orr w2, w2, #0xf
  str w2, [x4, #0x100]
  ldr w2, =0xa0a0a020
  str w2, [x4, #0x400]
  ldr w2, =0xa0a0a0a0
  str w2, [x4, #0x418]
  rd icc_sre_el1
  wr icc_sre_el1, 7
  .irp r, icc_pmr_el1, icc_ctlr_el1, icc_bpr0_el1, icc_bpr1_el1, icc_igrpen0_el1, icc_igrpen1_el1, icc_rpr_el1, icc_hppir0_el1, icc_hppir1_el1, icc_ap0r0_el1, icc_ap1r0_el1, icc_ap0r1_el1, icc_ap0r2_el1, icc_ap0r3_el1, icc_ap1r1_el1, icc_ap1r2_el1, icc_ap1r3_el1
  rd \r
  .endr
  wr icc_bpr0_el1, 3
  rd icc_bpr0_el1
  wr icc_bpr1_el1, 4
  rd icc_bpr1_el1
  .irp r, icc_ap0r0_el1, icc_ap1r0_el1, icc_ap0r1_el1, icc_ap0r2_el1, icc_ap0r3_el1, icc_ap1r1_el1, icc_ap1r2_el1, icc_ap1r3_el1
  wr \r, 0
  .endr
  wr icc_pmr_el1, 0xf0
  rd icc_pmr_el1
  wr icc_igrpen0_el1, 0
  wr icc_igrpen1_el1, 1
  /* an SGI of the first group, which stays off (with it on, C's kernel comes to a stop on this machine), one of the second, the end in one step and in two */
  wr icc_sgi0r_el1, 1
  rd icc_hppir0_el1
  rd icc_iar0_el1
  rd icc_rpr_el1
  rd icc_ap0r0_el1
  wr icc_eoir0_el1, 0
  rd icc_iar0_el1
  wr icc_ctlr_el1, 2
  mov x2, #1
  movk x2, #0x200, lsl #16
  msr icc_sgi1r_el1, x2
  isb
  rd icc_hppir1_el1
  rd icc_iar1_el1
  rd icc_rpr_el1
  wr icc_eoir1_el1, 2
  rd icc_rpr_el1
  wr icc_dir_el1, 2
  rd icc_iar1_el1
  wr icc_eoir1_el1, 1023
  wr icc_ctlr_el1, 0
  /* the timer once, and the sleep until it */
  msr daifclr, #2
  mov x2, #1000
  msr cntv_tval_el0, x2
  mov x2, #1
  msr cntv_ctl_el0, x2
  isb
3: cbnz x20, 4f
  wfi
  b 3b
4: said x20
  msr daifset, #2
9: wfe
  yield
  knock 6
  ldr x0, =0x84000008
  hvc #0
  str x0, [x28, #0xe00]
guest_two:
  ldr x28, =0x09000000
  str x0, [x28, #0x30]
  mrs x1, mpidr_el1
  str x1, [x28, #0x30]
  ldr x1, =0x50006000
  ldr x2, [x1]
  str x2, [x28, #0x30]
  str x2, [x28, #0xe00]
  .ltorg
/* a page the host's kernel reads by itself */
guest_poison:
  ldr x28, =0x09000000
  adr x1, vectors
  msr vbar_el1, x1
  isb
  ldr x10, =0x50000000
  mov x2, #0x5151
  str x2, [x10, #0x3000]
  knock 4
  ldr x2, [x10, #0x3000]
  said x2
  str x2, [x28, #0xe00]
  .ltorg
/* into 32 bits, where a protected guest may not go */
guest_drop:
  ldr x28, =0x09000000
  adr x1, guest_loop
  msr elr_el1, x1
  mov x1, #0x1d0
  msr spsr_el1, x1
  said x1
  isb
  eret
.balign 4
guest_loop:
  .inst 0xeafffffe
/* a stop that ends before the guest goes on, and pages that grow old */
guest_old:
  ldr x28, =0x09000000
  adr x1, vectors
  msr vbar_el1, x1
  isb
  ldr x10, =0x40200000
  mov x3, #64
5: str x3, [x10]
  add x10, x10, #4096
  subs x3, x3, #1
  b.ne 5b
  knock 7
  ldr x2, [x28, #0x48]
  said x2
  knock 7
  ldr x2, [x28, #0x48]
  said x2
  knock 8
  ldr x10, =0x40200000
  ldr x2, [x10]
  said x2
  mov x2, #0x66
  str x2, [x10, #4096]
  said x2
  ldr x0, =0x84000009
  hvc #0
  .ltorg
.balign 16
guest_small:
  movz x28, #0x0900, lsl #16
  str x28, [x28]
  b .
guest_end:
/* 32 bits: devices, a trapped register, one of the gic, one under a condition that fails, in both kinds of instruction; then PSCI's reset. The text: guest32.s */
.balign 16
guest32:
  .word 0xe3001000, 0xe3401900, 0xe3a0005a, 0xe5810000, 0xe5912004, 0xe5812000, 0xee103f11, 0xe5813000
  .word 0xe3500000, 0x0e103f12, 0x1e103f12, 0xe5813000, 0x1e1c4f7c, 0xe5814000, 0xee114f30, 0x15912004, 0xe28f5001, 0xe12fff15
  .word 0xbf192800, 0x600a684a, 0x600a684a, 0xf240600a, 0xf2c80009, 0xf7e04000, 0xe7fe8000
guest32_end:
.popsection
)");
