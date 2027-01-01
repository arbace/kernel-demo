/* A ninth process 1 for an arm64 kernel: a machine of its own inside /dev/kvm, with a small program of ours in it. It prints answers, exits, registers; no times, no addresses of the kernel. Ours. */
#include "abi.h"
#include <linux/kvm.h>
#define offsetof(t, m) __builtin_offsetof(t, m)
char line[1200]; int at; static int bad;
extern char guest_code[], guest_end[], guest_two[], guest_plain[];
enum { RAM = 0x40000000, CODE = RAM, STACK = RAM + 0x8000, VEC = RAM + 0x800, PT = RAM + 0x10000, SIZE = 4 << 20, IO = 0x09000000, LATE = 0x50000000, ROM = 0x60000000, BELL = 0x0a000000, DIST = 0x08000000, REDIST = 0x080a0000, ITS = 0x08080000 };
static const char *const why[] = { "unknown", "exception", "io", "hypercall", "debug", "halted", "mmio", "irq window", "shut down", "failed entry", "interrupted" };
static long kvm, vm, cpu[2]; static struct kvm_run *run[2]; static u8 *mem, *late; static long run_size;
static u64 reg(long f, u64 id) { u64 v = 0; struct kvm_one_reg r = { id, (u64)&v }; long e = sys(ioctl, f, KVM_GET_ONE_REG, &r); return e ? (u64)e : v; }
static long put_reg(long f, u64 id, u64 v) { struct kvm_one_reg r = { id, (u64)&v }; return sys(ioctl, f, KVM_SET_ONE_REG, &r); }
#define CORE(x) (KVM_REG_ARM64 | KVM_REG_SIZE_U64 | KVM_REG_ARM_CORE | KVM_REG_ARM_CORE_REG(x))
static long slot(int no, u64 gpa, u64 size, void *p, u32 fl) { struct kvm_userspace_memory_region m = { no, fl, gpa, size, (u64)p }; return sys(ioctl, vm, KVM_SET_USER_MEMORY_REGION, &m); }
/* one processor until it stops for good; what each stop was */
static void rung(int n) { }
static int turns, lost; static void go(int c, int most) {
  struct kvm_run *r = run[c]; for (int k = 0; k < most; k++) {
    u64 own = 0x1234567; asm volatile(".arch_extension fp\n fmov d9, %0" :: "r"(own)); long e = sys(ioctl, cpu[c], KVM_RUN, 0); asm volatile(".arch_extension fp\n fmov %0, d9" : "=r"(own)); lost += own != 0x1234567; /* our own vector registers, not the inside's */ turns++; if (e && e != -4) { tell("  not run", c, e, r->exit_reason); return; } u32 x = r->exit_reason; s("  cpu "); num(c); s(": "); if (x < 11) s(why[x]); else if (x == KVM_EXIT_SYSTEM_EVENT) s("the machine's end"); else s("stop "), num(x);
    if (x == KVM_EXIT_MMIO) { u64 v = 0; u64 a = r->mmio.phys_addr; s(r->mmio.is_write ? " write " : " read "); hex(a); put(' '); num(r->mmio.len); if (r->mmio.is_write) { memcpy(&v, r->mmio.data, r->mmio.len); put(' '); hex(v); } else { v = 0x8182838485868788; memcpy(r->mmio.data, &v, 8); } end(); if (a == LATE) { tell("  memory added there", slot(1, LATE, 1 << 20, late, 0)); } if (a == IO + 0xf00) return; if (a == IO + 0xe00) { struct { ts_t every, first; } t = { { 0, 0 }, { 0, 300000 } }; sys(setitimer, 0, &t, 0); go(1, 20); }      /* a processor that has switched itself off waits: a signal ends that */ if (a == IO + 0xd00) { struct kvm_irq_level q = { .irq = 1 << 24 | 40, .level = 1 }; tell("  a wire raised", sys(ioctl, vm, KVM_IRQ_LINE, &q)); q.level = 0; tell("  and let down", sys(ioctl, vm, KVM_IRQ_LINE, &q)); } if (a == IO + 0xc00) { static int up_; struct kvm_guest_debug d = { up_ ? 0 : KVM_GUESTDBG_ENABLE | KVM_GUESTDBG_SINGLESTEP }; up_ = 0; tell("  step by step", sys(ioctl, cpu[c], KVM_SET_GUEST_DEBUG, &d)); } continue; }
    if (x == KVM_EXIT_DEBUG) { static int n; s(" class "); num(r->debug.arch.hsr >> 26); s(" at "); hex(reg(cpu[c], CORE(regs.pc))); end(); if (++n % 5 == 0) { struct kvm_guest_debug d = { 0 }; tell("  no more steps", sys(ioctl, cpu[c], KVM_SET_GUEST_DEBUG, &d)); } continue; }
    if (x == KVM_EXIT_SYSTEM_EVENT) { s(", kind "); num(r->system_event.type); s(" flags "); hex(r->system_event.ndata ? r->system_event.data[0] : 0); end(); return; }
    end(); if (x == KVM_EXIT_INTR) return; if (x == KVM_EXIT_FAIL_ENTRY || x == KVM_EXIT_INTERNAL_ERROR || x == KVM_EXIT_UNKNOWN) return; }
  tell("  still going", most);
}
/* every register the kernel names: read, put back */
static void registers(long f) {
  static u64 room[2002]; struct kvm_reg_list *l = (void *)room; l->n = 0; long r = sys(ioctl, f, KVM_GET_REG_LIST, l); s("registers: "); num(r); put(' '); num(l->n); end(); if (l->n > 2000) return; r = sys(ioctl, f, KVM_GET_REG_LIST, l); long ok = 0, no = 0, back = 0, not_back = 0; u64 h = 0xcbf29ce484222325, kinds = 0;
  for (u64 i = 0; i < l->n; i++) { static u8 v[2048] __attribute__((aligned(16))); u64 id = l->reg[i]; int n = 1 << (id >> 52 & 15); memset(v, 0, n); struct kvm_one_reg o = { id, (u64)v }; long e = sys(ioctl, f, KVM_GET_ONE_REG, &o); if (e) { no++; continue; } ok++; kinds += (id >> 16 & 0xfff) == 0x13; int timer = (id >> 16 & 0xfff) == 0x13 && (id >> 14 & 3) == 3 && (id >> 7 & 15) == 14; if (at > 100) end(); s("  "); hex(id & 0xffffffff); put('='); if (timer) put('~'); else if (n <= 8) hex(*(u64 *)v); else { u64 q = 5; for (int k = 0; k < n; k++) q = q * 31 + v[k]; s("sum "); hex(q); }
    if (!timer) { for (int k = 0; k < 8; k++) h = (h ^ (u8)(id >> 8 * k)) * 0x100000001b3; for (int k = 0; k < n; k++) h = (h ^ v[k]) * 0x100000001b3; } e = sys(ioctl, f, KVM_SET_ONE_REG, &o); if (e) { not_back++; if (not_back < 6) { s("  not put back "); hex(id); put(' '); num(e); } } else back++; }
  end(); tell("  read, not read, put back, not put back, of the system", ok, no, back, not_back, kinds); s("  their sum "); hex(h); end(); tell("  one nobody has", (long)reg(f, KVM_REG_ARM64 | KVM_REG_SIZE_U64 | 0x7ff0000), put_reg(f, CORE(regs.pc) | 1, 5)); }
static long attr(long f, int g, u64 a, void *p, int put_) { struct kvm_device_attr x = { 0, g, a, (u64)p }; return sys(ioctl, f, put_ ? KVM_SET_DEVICE_ATTR : KVM_GET_DEVICE_ATTR, &x); }
static long gic, its;
static long device(int type) { struct kvm_create_device d = { type, 0, 0 }; long r = sys(ioctl, vm, KVM_CREATE_DEVICE, &d); return r ? r : d.fd; }
static void a_gic(void) {
  gic = device(KVM_DEV_TYPE_ARM_VGIC_V3); tell("a gic", gic > 0 ? 1 : gic); u64 a = DIST; u32 n = 96; tell("  its places", attr(gic, KVM_DEV_ARM_VGIC_GRP_ADDR, KVM_VGIC_V3_ADDR_TYPE_DIST, &a, 1)); a = REDIST + 8; tell("  a wrong one", attr(gic, KVM_DEV_ARM_VGIC_GRP_ADDR, KVM_VGIC_V3_ADDR_TYPE_REDIST, &a, 1)); a = REDIST; tell("  its places", attr(gic, KVM_DEV_ARM_VGIC_GRP_ADDR, KVM_VGIC_V3_ADDR_TYPE_REDIST, &a, 1)); a = 0; long r = attr(gic, KVM_DEV_ARM_VGIC_GRP_ADDR, KVM_VGIC_V3_ADDR_TYPE_DIST, &a, 0); s("  read "); num(r); put(' '); hex(a); end(); u32 w = 33; tell("  lines", attr(gic, KVM_DEV_ARM_VGIC_GRP_NR_IRQS, 0, &w, 1), attr(gic, KVM_DEV_ARM_VGIC_GRP_NR_IRQS, 0, &n, 1)); tell("  ready", attr(gic, KVM_DEV_ARM_VGIC_GRP_CTRL, KVM_DEV_ARM_VGIC_CTRL_INIT, 0, 1), attr(gic, KVM_DEV_ARM_VGIC_GRP_NR_IRQS, 0, &n, 1));
  its = device(KVM_DEV_TYPE_ARM_VGIC_ITS); a = ITS; tell("an its", its > 0 ? 1 : its, attr(its, KVM_DEV_ARM_VGIC_GRP_ADDR, KVM_VGIC_ITS_ADDR_TYPE, &a, 1), attr(its, KVM_DEV_ARM_VGIC_GRP_CTRL, KVM_DEV_ARM_VGIC_CTRL_INIT, 0, 1)); struct kvm_msi m = { ITS + 0x10040, 0, 5, KVM_MSI_VALID_DEVID, 3 }; tell("  a message nobody waits for", sys(ioctl, vm, KVM_SIGNAL_MSI, &m)); tell("  the older gic beside it", device(KVM_DEV_TYPE_ARM_VGIC_V2));
}
static void gic_state(void) { static const u32 d[] = { 0, 4, 8, 0x80, 0x100, 0x104, 0x400, 0x420, 0xc08, 0xffe8 }; s("the gic's registers:"); for (int k = 0; k < 10; k++) { u32 v = 0; long r = attr(gic, KVM_DEV_ARM_VGIC_GRP_DIST_REGS, d[k], &v, 0); put(' '); if (r) num(r); else hex(v); } end(); s("  of cpu 0:"); static const u32 q[] = { 0, 8, 0x14, 0x10080, 0x10100, 0x10400, 0x10418 }; for (int k = 0; k < 7; k++) { u32 v = 0; long r = attr(gic, KVM_DEV_ARM_VGIC_GRP_REDIST_REGS, q[k], &v, 0); put(' '); if (r) num(r); else hex(v); } end(); u64 v = 0; long r = attr(gic, KVM_DEV_ARM_VGIC_GRP_CPU_SYSREGS, 3 << 14 | 0 << 11 | 4 << 7 | 6 << 3, &v, 0); s("  its mask "); num(r); put(' '); hex(v); end(); u32 lv = 0; tell("  levels", attr(gic, KVM_DEV_ARM_VGIC_GRP_LEVEL_INFO, 32, &lv, 0), lv, attr(gic, KVM_DEV_ARM_VGIC_GRP_CTRL, KVM_DEV_ARM_VGIC_SAVE_PENDING_TABLES, 0, 1)); tell("  the its written into memory", attr(its, KVM_DEV_ARM_VGIC_GRP_CTRL, KVM_DEV_ARM_ITS_SAVE_TABLES, 0, 1), attr(its, KVM_DEV_ARM_VGIC_GRP_CTRL, KVM_DEV_ARM_ITS_RESTORE_TABLES, 0, 1), attr(its, KVM_DEV_ARM_VGIC_GRP_CTRL, KVM_DEV_ARM_ITS_CTRL_RESET, 0, 1)); }
static void machine(int with) {
  s(with ? "a machine with a gic" : "a machine without a gic"); end(); long r = sys(ioctl, kvm, KVM_CREATE_VM, 0); vm = r; tell("made", r > 0 ? 1 : r); if (r < 0) { bad = 1; return; } tell("  sizes of address", sys(ioctl, kvm, KVM_CREATE_VM, 99) < 0);
  mem = (void *)sys(mmap, 0, 2 * SIZE, 7, 0x22, -1, 0); mem = (void *)((L(mem) + SIZE - 1) & -L(SIZE)); late = map(1 << 20, 3); u8 *rom = map(65536, 3); *(u64 *)rom = 0x524f4d; tell("memory", slot(0, RAM, SIZE, mem, KVM_MEM_LOG_DIRTY_PAGES), slot(2, ROM, 65536, rom, KVM_MEM_READONLY)); tell("  wrong ones", slot(3, RAM + 1, 4096, mem, 0), slot(3, RAM, 4096, mem, 0), slot(3, 0x70000000, 100, mem, 0), slot(0, RAM, SIZE / 2, mem, 0)); memcpy(mem, guest_code, guest_end - guest_code);
  u64 *pt = (void *)(mem + (PT - RAM)); pt[0] = 0 | 0x401; pt[1] = 0x40000000 | 0x705; /* identity: devices, memory */
  struct kvm_vcpu_init in = { 0 }; tell("the kind of cpu", sys(ioctl, vm, KVM_ARM_PREFERRED_TARGET, &in), in.target); for (int c = 0; c < 2; c++) { cpu[c] = sys(ioctl, vm, KVM_CREATE_VCPU, c); run[c] = (void *)sys(mmap, 0, run_size, 3, 1, cpu[c], 0); struct kvm_vcpu_init i = in; tell("a cpu", cpu[c] > 0, L(run[c]) > 0, (long)sys(ioctl, cpu[c], KVM_RUN, 0)); i.target = 77; tell("  of a kind that isn't", sys(ioctl, cpu[c], KVM_ARM_VCPU_INIT, &i)); i = in; i.features[0] = 1 << KVM_ARM_VCPU_PSCI_0_2 | (c ? 1 << KVM_ARM_VCPU_POWER_OFF : 0); if (sys(ioctl, kvm, KVM_CHECK_EXTENSION, KVM_CAP_ARM_PMU_V3) > 0 && with) i.features[0] |= 1 << KVM_ARM_VCPU_PMU_V3; tell("  begun", sys(ioctl, cpu[c], KVM_ARM_VCPU_INIT, &i)); }
  tell("  the same number again", sys(ioctl, vm, KVM_CREATE_VCPU, 0)); if (with) { a_gic(); u32 irq = 23; for (int c = 0; c < 2; c++) tell("  counters", attr(cpu[c], KVM_ARM_VCPU_PMU_V3_CTRL, KVM_ARM_VCPU_PMU_V3_IRQ, &irq, 1), attr(cpu[c], KVM_ARM_VCPU_PMU_V3_CTRL, KVM_ARM_VCPU_PMU_V3_INIT, 0, 1)); u64 pv = RAM + 0x20000; tell("  time stolen", attr(cpu[0], KVM_ARM_VCPU_PVTIME_CTRL, KVM_ARM_VCPU_PVTIME_IPA, &pv, 1)); } struct kvm_mp_state ms = { 9 }; r = sys(ioctl, cpu[1], KVM_GET_MP_STATE, &ms); tell("  the second is", r, ms.mp_state); u32 irq = 27; tell("  the timer's line", attr(cpu[0], KVM_ARM_VCPU_TIMER_CTRL, KVM_ARM_VCPU_TIMER_IRQ_VTIMER, &irq, 0), irq);
  registers(cpu[0]); tell("begin", put_reg(cpu[0], CORE(regs.pc), RAM), put_reg(cpu[0], CORE(regs.regs[0]), with), put_reg(cpu[0], CORE(regs.pstate), 0x3c5), put_reg(cpu[0], CORE(regs.pstate), 0x1f)); long bell = sys(eventfd2, 0, 0x800); struct kvm_ioeventfd b = { 7, BELL, 4, bell, KVM_IOEVENTFD_FLAG_DATAMATCH }; tell("a bell", sys(ioctl, vm, KVM_IOEVENTFD, &b), sys(ioctl, vm, KVM_IOEVENTFD, &b)); long wire = sys(eventfd2, 0, 0x800); struct kvm_irqfd w = { wire, 41 - 32 }; if (with) { r = sys(ioctl, vm, KVM_IRQFD, &w); tell("a wire by a file", r); } struct kvm_coalesced_mmio_zone z = { IO + 0x800, 256 }; tell("writes kept together", sys(ioctl, vm, KVM_REGISTER_COALESCED_MMIO, &z));
  go(0, 200); say("/proc/sys/vm/stat_refresh", "1"); if (read_all("/proc/vmstat") > 0) { char *p = text; while (*p && !same(p, "nr_sec_page_table_pages ", 24)) p++; long v = 0; if (*p) for (p += 24; *p >= '0' && *p <= '9'; p++) v = v * 10 + *p - '0'; tell("pages of its tables", v); } tell("our own registers changed by it", lost); u64 n = 0; r = sys(read, bell, &n, 8); tell("the bell", r, n); s("its pc, level, x20: "); hex(reg(cpu[0], CORE(regs.pc))); put(' '); hex(reg(cpu[0], CORE(regs.pstate)) & 15); put(' '); hex(reg(cpu[0], CORE(regs.regs[20]))); end();
  static u64 bits[16]; struct kvm_dirty_log dl = { 0, 0, { bits } }; for (int k = 0; k < 2; k++) { memset(bits, 0, sizeof bits); r = sys(ioctl, vm, KVM_GET_DIRTY_LOG, &dl); s("pages written "); num(r); for (int i = 0; i < 16; i++) put(' '), hex(bits[i]); end(); } s("left in the late memory "); hex(*(u64 *)(late + 8)); put(' '); hex(*(u64 *)(late + 0x3000)); end(); if (with) gic_state(); registers(cpu[0]);
  { long f = sys(ioctl, vm, KVM_GET_STATS_FD, 0); struct kvm_stats_header h = { 0 }; r = sys(read, f, &h, sizeof h); tell("counts of the machine", f > 0, r, h.num_desc); f = sys(ioctl, cpu[0], KVM_GET_STATS_FD, 0); r = sys(read, f, &h, sizeof h); tell("  of a cpu", f > 0, r, h.num_desc); struct kvm_vcpu_events ev; tell("events", sys(ioctl, cpu[0], KVM_GET_VCPU_EVENTS, &ev), sys(ioctl, cpu[0], KVM_SET_VCPU_EVENTS, &ev)); struct kvm_translation tr = { RAM }; tell("not done here", sys(ioctl, cpu[0], KVM_TRANSLATE, &tr), sys(ioctl, cpu[0], KVM_NMI, 0)); }
  /* the plain start again, from the beginning, single processor, after memory was taken away and moved */
  tell("memory taken away", slot(1, LATE, 0, late, 0), slot(2, ROM + 0x10000000, 65536, rom, KVM_MEM_READONLY), slot(0, RAM, SIZE, mem, 0)); { struct kvm_vcpu_init i = in; i.features[0] = 1 << KVM_ARM_VCPU_PSCI_0_2 | (with && sys(ioctl, kvm, KVM_CHECK_EXTENSION, KVM_CAP_ARM_PMU_V3) > 0 ? 1 << KVM_ARM_VCPU_PMU_V3 : 0); tell("begun again", sys(ioctl, cpu[0], KVM_ARM_VCPU_INIT, &i), put_reg(cpu[0], CORE(regs.pc), RAM + (guest_plain - guest_code))); go(0, 20); }
  sys(close, cpu[0]); sys(close, cpu[1]); if (with) { sys(close, gic); sys(close, its); } sys(close, vm); sys(munmap, run[0], run_size); sys(munmap, run[1], run_size); sys(close, bell); sys(close, wire); tell("gone", turns > 0);
}
__attribute__((used)) void start(long *sp) {
  if (sys(getpid) != 1) { s("init: not process 1, nothing done"); end(); sys(exit_group, 2); for (;;) ; }
  s("init: begins, process 1"); end(); sys(mkdirat, -100, "/proc", 0755); sys(mkdirat, -100, "/sys", 0755); sys(mkdirat, -100, "/dev", 0755); tell("init: /proc, /sys, /dev", sys(mount, "proc", "/proc", "proc", 0, 0), sys(mount, "sysfs", "/sys", "sysfs", 0, 0), sys(mount, "dev", "/dev", "devtmpfs", 0, 0) & 0);
  on(14, rung, 0); kvm = file("/dev/kvm", 2); tell("init: part kvm, its file", kvm > 0 ? 1 : kvm); if (kvm > 0) {
    run_size = sys(ioctl, kvm, KVM_GET_VCPU_MMAP_SIZE, 0); tell("version, a cpu's page", sys(ioctl, kvm, KVM_GET_API_VERSION, 0), run_size); s("what it can:"); for (int k = 0; k < 260; k++) { long r = sys(ioctl, kvm, KVM_CHECK_EXTENSION, k); if (r) { put(' '); num(k); put('='); num(r); } } end(); machine(0); machine(1); }
  s(kvm < 0 || bad ? "init: part kvm: NOT THROUGH" : "init: part kvm: through"); end();
  long n = sys(syslog, 3, text, sizeof text - 1); text[n > 0 ? n : 0] = 0; tell("init: the kernel's complaints of itself in its log", L(times("WARNING: ") + times("BUG: ") + times("Internal error") + times("Unable to handle"))); s("init: ends"); end(); sys(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
/* what runs inside. x28: where a number is said to the outside; x19: is there a gic */
asm(R"(
.arch_extension fp
.arch_extension simd
.macro said v
  str \v, [x28]
.endm
.macro ask n
  ldr x0, =\n
  mov x1, xzr
  mov x2, xzr
  mov x3, xzr
  hvc #0
  str x0, [x28, #8]
.endm
.macro slotv to
  .balign 128
  b \to
.endm
.pushsection .rodata
.balign 4096
.globl guest_code, guest_end, guest_two, guest_plain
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
  mrs x9, far_el1
  str x9, [x28, #0x10]
  mrs x9, elr_el1
  add x9, x9, #4
  msr elr_el1, x9
  eret
wrong:
  mov x9, #0xbad
  str x9, [x28, #0x18]
  str x9, [x28, #0xf00]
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
  ldr x1, =0x40008000
  mov sp, x1
  adr x1, vectors
  msr vbar_el1, x1
  isb
  mov w1, #0x5a
  strb w1, [x28, #1]
  strh w1, [x28, #2]
  str w1, [x28, #4]
  str x1, [x28, #8]
  ldrb w2, [x28, #0x40]
  said x2
  ldrsb x2, [x28, #0x40]
  said x2
  ldrsh w2, [x28, #0x40]
  said x2
  ldrsw x2, [x28, #0x40]
  said x2
  ldr x2, [x28, #0x40]
  said x2
  ask 0x84000000
  ask 0x84000006
  ask 0x80000000
  ask 0x84000050
  ask 0x8600ff01
  ask 0xc5000020
  ask 0xc6000000
  ask 0x12345678
  ldr x0, =0x8400000a
  ldr x1, =0xc4000003
  hvc #0
  said x0
  ldr x0, =0x80000001
  ldr x1, =0x80008000
  hvc #0
  said x0
  ldr x0, =0xc4000004
  mov x1, #1
  mov x2, #0
  hvc #0
  said x0
  mrs x0, id_aa64pfr0_el1
  said x0
  mrs x0, id_aa64mmfr0_el1
  said x0
  mrs x0, id_aa64isar0_el1
  said x0
  mrs x0, mpidr_el1
  said x0
  mrs x0, id_dfr0_el1
  said x0
  mrs x0, actlr_el1
  mov x1, #0x77
  msr dbgbvr0_el1, x1
  isb
  mrs x0, dbgbvr0_el1
  said x0
  mrs x0, oslsr_el1
  said x0
  msr oslar_el1, xzr
  /* a register nobody has, a call by smc, a trap */
  .inst 0xd53bf000
  .inst 0x00000000
  svc #7
  ldr x0, =0x84000000
  smc #0
  said x0
  brk #3
  /* memory: late, read-only, tables on */
  ldr x1, =0x50000000
  ldr x2, [x1]
  said x2
  mov x2, #0x123
  str x2, [x1, #8]
  ldr x3, [x1, #8]
  said x3
  mov x4, #0x3000
  str x2, [x1, x4]
  ldr x1, =0x60000000
  ldr x2, [x1]
  said x2
  str x2, [x1]
  ldr x1, =0x40200000
  str x2, [x1]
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
  said x1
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
  said x2
  dc civac, x1
  ic iallu
  dsb ish
  isb
  /* the registers of numbers with a point, and of vectors */
  mov x1, #3 << 20
  msr cpacr_el1, x1
  isb
  fmov d0, #1.5
  fadd d0, d0, d0
  fcvtzs x1, d0
  said x1
  movi v1.16b, #7
  addv b1, v1.16b
  umov w1, v1.b[0]
  said x1
  /* a vector that has to outlive a stop */
  mov x1, #0x5a5a
  fmov d9, x1
  ins v9.d[1], x1
  said x1
  fmov x2, d9
  said x2
  umov x2, v9.d[1]
  said x2
  /* bells and writes kept together */
  ldr x1, =0x0a000000
  mov w2, #7
  str w2, [x1]
  str w2, [x1]
  mov w2, #8
  str w2, [x1]
  str w2, [x28, #0x800]
  str w2, [x28, #0x804]
  /* the second processor */
  ldr x0, =0xc4000003
  mov x1, #1
  adr x2, guest_two
  mov x3, #0x99
  hvc #0
  said x0
  str x0, [x28, #0xe00]
  ldr x0, =0xc4000003
  mov x1, #1
  adr x2, guest_two
  hvc #0
  said x0
  ldr x0, =0xc4000004
  mov x1, #1
  mov x2, #0
  hvc #0
  said x0
  /* step by step */
  str x0, [x28, #0xc00]
  mov x1, #1
  mov x1, #2
  mov x1, #3
  mov x1, #4
  mov x1, #5
  mov x1, #6
  said x1
  cbz x19, 9f
  /* the gic: distributor, redistributor, this processor */
  ldr x1, =0x08000000
  ldr w2, [x1, #4]
  said x2
  mov w2, #0x12
  str w2, [x1]
  ldr x3, =0x080a0000
  ldr x2, [x3, #8]
  said x2
  ldr w2, [x3, #0x14]
  bic w2, w2, #2
  str w2, [x3, #0x14]
  add x4, x3, #0x10000
  /* every line of a register, not the first alone */
  ldr w2, =0xa5c3a5c3
  str w2, [x4, #0x80]
  ldr w2, [x4, #0x80]
  said x2
  ldr w2, =0x5a3c5a3c
  str w2, [x1, #0x84]
  ldr w2, [x1, #0x84]
  said x2
  mov w2, #-1
  str w2, [x4, #0x80]
  mov w2, #1 << 27
  orr w2, w2, #2
  str w2, [x4, #0x100]
  ldr w2, =0xa0a0a0a0
  str w2, [x4, #0x418]
  mov w2, #-1
  str w2, [x1, #0x84]
  mov w2, #0x300
  str w2, [x1, #0x104]
  mov w2, #0x6100
  add x5, x1, x2
  str xzr, [x5, #0x40]
  mrs x2, icc_sre_el1
  said x2
  mov x2, #0xf0
  msr icc_pmr_el1, x2
  mov x2, #1
  msr icc_igrpen1_el1, x2
  isb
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
  mov x2, #1
  movk x2, #0x100, lsl #16
  msr icc_sgi1r_el1, x2
  isb
5: cmp x20, #2
  b.lo 5b
  said x20
  /* six of them at work at once, more than the hardware holds, ended in two steps, the last first; before the wire: an SPI once counted as active keeps the trap on */
  msr daifset, #2
  mov x2, #2
  msr icc_ctlr_el1, x2
  mov w2, #0xfc
  str w2, [x4, #0x100]
  ldr w2, =0x18100000
  str w2, [x4, #0x400]
  ldr w2, =0x38302820
  str w2, [x4, #0x404]
  mov x2, #1
  movk x2, #0x200, lsl #16
  mov x5, #6
  mov x6, #0x1000000
6: msr icc_sgi1r_el1, x2
  add x2, x2, x6
  subs x5, x5, #1
  b.ne 6b
  isb
  .irp r, 10, 11, 12, 13, 14, 15
  mrs x\r, icc_iar1_el1
  dsb sy
  cmp x\r, #1020
  b.hs 7f
  msr icc_eoir1_el1, x\r
  isb
7:
  .endr
  .irp r, 10, 11, 12, 13, 14, 15
  said x\r
  .endr
  ldr w2, [x4, #0x300]
  said x2
  .irp r, 15, 14, 13, 12, 11, 10
  cmp x\r, #1020
  b.hs 7f
  msr icc_dir_el1, x\r
  isb
7:
  ldr w2, [x4, #0x300]
  said x2
  .endr
  msr icc_ctlr_el1, xzr
  msr nzcv, xzr
  isb
  msr daifclr, #2
  str x20, [x28, #0xd00]
  isb
  said x20
  /* counters */
  mrs x2, pmcr_el0
  said x2
  mov x2, #1
  msr pmcntenset_el0, x2
  mrs x2, pmcntenset_el0
  said x2
9: wfe
  yield
  mrs x1, cntvct_el0
  mrs x2, cntvct_el0
  subs x1, x2, x1
  cset x1, ge
  msr nzcv, xzr
  said x1
  ldr x0, =0x84000008
  hvc #0
guest_two:
  ldr x28, =0x09000000
  str x0, [x28, #0x30]
  mrs x1, mpidr_el1
  str x1, [x28, #0x30]
  ldr x0, =0x84000002
  hvc #0
  str x0, [x28, #0xf00]
guest_plain:
  ldr x28, =0x09000000
  mrs x1, currentel
  said x1
  ldr x0, =0x84000009
  hvc #0
  said x0
  .ltorg
guest_end:
.popsection
)");
