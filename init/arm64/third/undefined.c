/* What a program at EL0 may do and may not: the identification registers the kernel answers for, the system registers, cache and TLB instructions, instructions of extensions the machine may lack.
   Written from the architecture's names and encodings; every number is an encoding's. A line per instruction. */
#include "tries.h"
asm(".text\n.arch_extension fp\n"
  ".type rd0, %function\nrd0: mrs x0, S3_0_C0_C0_0\n ret\n"
  ".type rd1, %function\nrd1: mrs x0, S3_0_C0_C0_5\n ret\n"
  ".type rd2, %function\nrd2: mrs x0, S3_0_C0_C0_6\n ret\n"
  ".type rd3, %function\nrd3: mrs x0, S3_0_C0_C0_7\n ret\n"
  ".type rd4, %function\nrd4: mrs x0, S3_0_C0_C1_0\n ret\n"
  ".type rd5, %function\nrd5: mrs x0, S3_0_C0_C2_0\n ret\n"
  ".type rd6, %function\nrd6: mrs x0, S3_0_C0_C3_0\n ret\n"
  ".type rd7, %function\nrd7: mrs x0, S3_0_C0_C4_0\n ret\n"
  ".type rd8, %function\nrd8: mrs x0, S3_0_C0_C4_1\n ret\n"
  ".type rd9, %function\nrd9: mrs x0, S3_0_C0_C4_2\n ret\n"
  ".type rd10, %function\nrd10: mrs x0, S3_0_C0_C4_4\n ret\n"
  ".type rd11, %function\nrd11: mrs x0, S3_0_C0_C4_5\n ret\n"
  ".type rd12, %function\nrd12: mrs x0, S3_0_C0_C5_0\n ret\n"
  ".type rd13, %function\nrd13: mrs x0, S3_0_C0_C5_1\n ret\n"
  ".type rd14, %function\nrd14: mrs x0, S3_0_C0_C6_0\n ret\n"
  ".type rd15, %function\nrd15: mrs x0, S3_0_C0_C6_1\n ret\n"
  ".type rd16, %function\nrd16: mrs x0, S3_0_C0_C6_2\n ret\n"
  ".type rd17, %function\nrd17: mrs x0, S3_0_C0_C6_3\n ret\n"
  ".type rd18, %function\nrd18: mrs x0, S3_0_C0_C7_0\n ret\n"
  ".type rd19, %function\nrd19: mrs x0, S3_0_C0_C7_1\n ret\n"
  ".type rd20, %function\nrd20: mrs x0, S3_0_C0_C7_2\n ret\n"
  ".type rd21, %function\nrd21: mrs x0, S3_0_C0_C7_3\n ret\n"
  ".type rd22, %function\nrd22: mrs x0, S3_0_C0_C7_7\n ret\n"
  ".type rd23, %function\nrd23: mrs x0, S3_1_C0_C0_1\n ret\n"
  ".type rd24, %function\nrd24: mrs x0, S3_3_C0_C0_1\n ret\n"
  ".type rd25, %function\nrd25: mrs x0, S3_3_C0_C0_7\n ret\n"
  ".type rd26, %function\nrd26: mrs x0, S3_3_C14_C0_0\n ret\n"
  ".type rd27, %function\nrd27: mrs x0, S3_3_C13_C0_3\n ret\n"
  ".type rd28, %function\nrd28: mov x0, #0xf0000000\n msr nzcv, x0\n mrs x0, nzcv\n ret\n"
  ".type rd29, %function\nrd29: mrs x0, S3_3_C4_C4_0\n ret\n"
  ".type rd30, %function\nrd30: mrs x0, S3_3_C4_C4_1\n ret\n"
  ".type rd31, %function\nrd31: mrs x0, S3_3_C4_C2_1\n ret\n"
  ".type rd32, %function\nrd32: mrs x0, S3_0_C4_C2_2\n ret\n"
  ".type rd33, %function\nrd33: mrs x0, S3_0_C4_C1_0\n ret\n"
  ".type rd34, %function\nrd34: mrs x0, S3_0_C1_C0_0\n ret\n"
  ".type rd35, %function\nrd35: mrs x0, S3_0_C2_C0_0\n ret\n"
  ".type rd36, %function\nrd36: mrs x0, S3_0_C12_C0_0\n ret\n"
  ".type rd37, %function\nrd37: mrs x0, S3_0_C14_C1_0\n ret\n"
  ".type rd38, %function\nrd38: mrs x0, S3_3_C14_C3_1\n ret\n"
  ".type rd39, %function\nrd39: mrs x0, S3_3_C14_C2_1\n ret\n"
  ".type rd40, %function\nrd40: mrs x0, S3_3_C9_C13_0\n ret\n"
  ".type rd41, %function\nrd41: mrs x0, S3_3_C9_C14_0\n ret\n"
  ".type rd42, %function\nrd42: mrs x0, S3_3_C13_C0_5\n ret\n"
  ".type rd43, %function\nrd43: mrs x0, S3_3_C10_C2_4\n ret\n"
  ".type rd44, %function\nrd44: mrs x0, S3_3_C4_C4_2\n ret\n"
  ".type rd45, %function\nrd45: mrs x0, S3_3_C13_C0_7\n ret\n"
  ".type rd46, %function\nrd46: mrs x0, S3_3_C15_C0_0\n ret\n"
  ".type rd47, %function\nrd47: mrs x0, S3_4_C1_C1_0\n ret\n"
  ".type rd48, %function\nrd48: mrs x0, S2_0_C0_C2_2\n ret\n"
  ".type rd49, %function\nrd49: mrs x0, S2_3_C0_C1_0\n ret\n"
  ".type ct0, %function\nct0: mrs x0, S3_3_C14_C0_2\n ret\n"
  ".type ct1, %function\nct1: mrs x0, S3_3_C14_C0_1\n ret\n"
  ".type ct2, %function\nct2: mrs x0, S3_3_C14_C0_6\n ret\n"
  ".type rd_zr, %function\nrd_zr: mov x0, #7\n mrs xzr, MIDR_EL1\n ret\n"
  ".type rd_lr, %function\nrd_lr: mov x1, x30\n mrs x30, MIDR_EL1\n mov x0, x30\n mov x30, x1\n ret\n"
  ".type in0, %function\nin0: udf #0\n ret\n"
  ".type in1, %function\nin1: .inst 0xffff\n ret\n"
  ".type in2, %function\nin2: .inst 0xffffffff\n ret\n"
  ".type in3, %function\nin3: hvc #0\n ret\n"
  ".type in4, %function\nin4: smc #0\n ret\n"
  ".type in5, %function\nin5: hlt #0\n ret\n"
  ".type in6, %function\nin6: hlt #1\n ret\n"
  ".type in7, %function\nin7: eret\n ret\n"
  ".type in8, %function\nin8: .inst 0xd4a00001\n ret\n"
  ".type in9, %function\nin9: .inst 0xd6bf03e0\n ret\n"
  ".type in10, %function\nin10: msr daifset, #2\n ret\n"
  ".type in11, %function\nin11: msr spsel, #0\n ret\n"
  ".type in12, %function\nin12: msr S3_0_C2_C0_0, x0\n ret\n"
  ".type in13, %function\nin13: .inst 0xd5180000\n ret\n"
  ".type in14, %function\nin14: msr S3_3_C14_C0_0, x0\n ret\n"
  ".type in15, %function\nin15: .inst 0xd51b0020\n ret\n"
  ".type in16, %function\nin16: msr S3_3_C13_C0_3, x0\n ret\n"
  ".type in17, %function\nin17: tlbi vmalle1\n ret\n"
  ".type in18, %function\nin18: tlbi vae1is, x0\n ret\n"
  ".type in19, %function\nin19: at s1e0r, x0\n ret\n"
  ".type in20, %function\nin20: ic ialluis\n ret\n"
  ".type in21, %function\nin21: ic iallu\n ret\n"
  ".type in22, %function\nin22: dc isw, x0\n ret\n"
  ".type in23, %function\nin23: dc ivac, x0\n ret\n"
  ".type in24, %function\nin24: dc zva, x0\n ret\n"
  ".type in25, %function\nin25: dc civac, x0\n ret\n"
  ".type in26, %function\nin26: dc cvac, x0\n ret\n"
  ".type in27, %function\nin27: dc cvau, x0\n ret\n"
  ".type in28, %function\nin28: sys #3, C7, C12, #1, x0\n ret\n"
  ".type in29, %function\nin29: sys #3, C7, C13, #1, x0\n ret\n"
  ".type in30, %function\nin30: ic ivau, x0\n ret\n"
  ".type in31, %function\nin31: dc cvau, x0\n ret\n"
  ".type in32, %function\nin32: dc civac, x0\n ret\n"
  ".type in33, %function\nin33: ic ivau, x0\n ret\n"
  ".type in34, %function\nin34: dc zva, x0\n ret\n"
  ".type in35, %function\nin35: dc zva, x0\n ret\n"
  ".type in36, %function\nin36: dc civac, x0\n ret\n"
  ".type in37, %function\nin37: sys #3, C7, C14, #7, x0\n ret\n"
  ".type in38, %function\nin38: dsb sy\n dmb ish\n isb\n ret\n"
  ".type in39, %function\nin39: sevl\n wfe\n ret\n"
  ".type in40, %function\nin40: wfi\n ret\n"
  ".type in41, %function\nin41: yield\n sev\n ret\n"
  ".type in42, %function\nin42: .inst 0xd50330ff\n ret\n"
  ".type in43, %function\nin43: .inst 0xb8200001\n ret\n"
  ".type in44, %function\nin44: .inst 0xb8bfc001\n ret\n"
  ".type in45, %function\nin45: .inst 0x99400001\n ret\n"
  ".type in46, %function\nin46: .inst 0x1ac04821\n ret\n"
  ".type in47, %function\nin47: .inst 0x4e284820\n ret\n"
  ".type in48, %function\nin48: .inst 0x1e7e0000\n ret\n"
  ".type in49, %function\nin49: .inst 0x9ac13000\n ret\n"
  ".type in50, %function\nin50: .inst 0xdac10001\n .inst 0xdac11001\n ret\n"
  ".type in51, %function\nin51: .inst 0x9adf1001\n ret\n"
  ".type in52, %function\nin52: .inst 0x04bf5020\n ret\n"
  ".type in53, %function\nin53: .inst 0x2518e3e0\n ret\n"
  ".type in54, %function\nin54: .inst 0xd503477f\n ret\n"
  ".type in55, %function\nin55: .inst 0xc00800ff\n ret\n"
  ".type in56, %function\nin56: mov x2, #0\n .inst 0x19010440\n ret\n"
  ".type in57, %function\nin57: mov x1, #0\n .inst 0x19c20420\n ret\n"
  ".type in58, %function\nin58: mrs x1, S3_3_C2_C4_0\n ret\n"
  ".type in59, %function\nin59: .inst 0xd500401f\n ret\n"
  ".type in60, %function\nin60: .inst 0xd500405f\n ret\n"
  ".type in61, %function\nin61: .inst 0xd50b7700\n ret\n"
  ".type in62, %function\nin62: .inst 0xd91f1c00\n ret\n"
  ".type in63, %function\nin63: mov x8, #173\n svc #0x1234\n ret\n"
  ".type in64, %function\nin64: mov x8, #5000\n svc #0\n ret\n"
  ".type in65, %function\nin65: mov x8, #-1\n svc #0\n ret\n"
  ".type in66, %function\nin66: mov x8, #173\n movk x8, #1, lsl #32\n svc #0\n ret\n");
extern char rd0[], rd1[], rd2[], rd3[], rd4[], rd5[], rd6[], rd7[], rd8[], rd9[], rd10[], rd11[], rd12[], rd13[], rd14[], rd15[], rd16[], rd17[], rd18[], rd19[], rd20[], rd21[], rd22[], rd23[], rd24[], rd25[], rd26[], rd27[], rd28[], rd29[], rd30[], rd31[], rd32[], rd33[], rd34[], rd35[], rd36[], rd37[], rd38[], rd39[], rd40[], rd41[], rd42[], rd43[], rd44[], rd45[], rd46[], rd47[], rd48[], rd49[], ct0[], ct1[], ct2[], rd_zr[], rd_lr[], in0[], in1[], in2[], in3[], in4[], in5[], in6[], in7[], in8[], in9[], in10[], in11[], in12[], in13[], in14[], in15[], in16[], in17[], in18[], in19[], in20[], in21[], in22[], in23[], in24[], in25[], in26[], in27[], in28[], in29[], in30[], in31[], in32[], in33[], in34[], in35[], in36[], in37[], in38[], in39[], in40[], in41[], in42[], in43[], in44[], in45[], in46[], in47[], in48[], in49[], in50[], in51[], in52[], in53[], in54[], in55[], in56[], in57[], in58[], in59[], in60[], in61[], in62[], in63[], in64[], in65[], in66[];
static const struct { const char *w; void *f; int how; } reads[] = {
  { "MIDR_EL1", rd0, 1 },
  { "MPIDR_EL1", rd1, 1 },
  { "REVIDR_EL1", rd2, 1 },
  { "an unnamed one, 3 0 0 0 7", rd3, 1 },
  { "ID_PFR0_EL1", rd4, 1 },
  { "ID_ISAR0_EL1", rd5, 1 },
  { "MVFR0_EL1", rd6, 1 },
  { "ID_AA64PFR0_EL1", rd7, 1 },
  { "ID_AA64PFR1_EL1", rd8, 1 },
  { "ID_AA64PFR2_EL1", rd9, 1 },
  { "ID_AA64ZFR0_EL1", rd10, 1 },
  { "ID_AA64SMFR0_EL1", rd11, 1 },
  { "ID_AA64DFR0_EL1", rd12, 1 },
  { "ID_AA64DFR1_EL1", rd13, 1 },
  { "ID_AA64ISAR0_EL1", rd14, 1 },
  { "ID_AA64ISAR1_EL1", rd15, 1 },
  { "ID_AA64ISAR2_EL1", rd16, 1 },
  { "ID_AA64ISAR3_EL1", rd17, 1 },
  { "ID_AA64MMFR0_EL1", rd18, 1 },
  { "ID_AA64MMFR1_EL1", rd19, 1 },
  { "ID_AA64MMFR2_EL1", rd20, 1 },
  { "ID_AA64MMFR3_EL1", rd21, 1 },
  { "a reserved one, 3 0 0 7 7", rd22, 1 },
  { "CLIDR_EL1", rd23, 1 },
  { "CTR_EL0", rd24, 1 },
  { "DCZID_EL0", rd25, 1 },
  { "CNTFRQ_EL0", rd26, 1 },
  { "TPIDRRO_EL0", rd27, 1 },
  { "NZCV with all four set", rd28, 1 },
  { "FPCR", rd29, 1 },
  { "FPSR", rd30, 1 },
  { "DAIF", rd31, 1 },
  { "CurrentEL", rd32, 1 },
  { "SP_EL0", rd33, 2 },
  { "SCTLR_EL1", rd34, 1 },
  { "TTBR0_EL1", rd35, 1 },
  { "VBAR_EL1", rd36, 1 },
  { "CNTKCTL_EL1", rd37, 1 },
  { "CNTV_CTL_EL0", rd38, 1 },
  { "CNTP_CTL_EL0", rd39, 1 },
  { "PMCCNTR_EL0", rd40, 1 },
  { "PMUSERENR_EL0", rd41, 1 },
  { "TPIDR2_EL0", rd42, 1 },
  { "POR_EL0", rd43, 1 },
  { "FPMR", rd44, 1 },
  { "SCXTNUM_EL0", rd45, 1 },
  { "an implementation's own, 3 3 15 0 0", rd46, 1 },
  { "HCR_EL2", rd47, 1 },
  { "MDSCR_EL1", rd48, 1 },
  { "MDCCSR_EL0", rd49, 1 },
  { "CNTVCT_EL0", ct0, 2 },
  { "CNTPCT_EL0", ct1, 2 },
  { "CNTVCTSS_EL0", ct2, 2 },
  { "MIDR_EL1 into xzr, x0 stays", rd_zr, 1 }, { "MIDR_EL1 into x30", rd_lr, 1 } };
static const struct { const char *w; void *f; int arg; } does[] = {
  { "udf #0", in0, 0 },
  { "udf #65535", in1, 0 },
  { "an unallocated word", in2, 0 },
  { "hvc #0", in3, 0 },
  { "smc #0", in4, 0 },
  { "hlt #0", in5, 0 },
  { "hlt #1", in6, 0 },
  { "eret", in7, 0 },
  { "dcps1", in8, 0 },
  { "drps", in9, 0 },
  { "msr daifset, #2", in10, 0 },
  { "msr spsel, #0", in11, 0 },
  { "msr TTBR0_EL1", in12, 0 },
  { "msr MIDR_EL1", in13, 0 },
  { "msr CNTFRQ_EL0", in14, 0 },
  { "msr CTR_EL0", in15, 0 },
  { "msr TPIDRRO_EL0", in16, 0 },
  { "tlbi vmalle1", in17, 0 },
  { "tlbi vae1is", in18, 0 },
  { "at s1e0r", in19, 1 },
  { "ic ialluis", in20, 0 },
  { "ic iallu", in21, 0 },
  { "dc isw", in22, 0 },
  { "dc ivac", in23, 1 },
  { "dc zva", in24, 1 },
  { "dc civac", in25, 1 },
  { "dc cvac", in26, 1 },
  { "dc cvau", in27, 1 },
  { "dc cvap", in28, 1 },
  { "dc cvadp", in29, 1 },
  { "ic ivau", in30, 1 },
  { "dc cvau at 16", in31, 2 },
  { "dc civac at 16", in32, 2 },
  { "ic ivau at 16", in33, 2 },
  { "dc zva at 16", in34, 2 },
  { "dc zva, a page to be read only", in35, 3 },
  { "dc civac, a page to be read only", in36, 3 },
  { "sys #3, C7, C14, #7", in37, 1 },
  { "dsb, dmb, isb", in38, 0 },
  { "wfe after sevl", in39, 0 },
  { "wfi", in40, 0 },
  { "yield, sev", in41, 0 },
  { "sb", in42, 0 },
  { "ldadd (LSE)", in43, 1 },
  { "ldapr (LRCPC)", in44, 1 },
  { "ldapur (LRCPC2)", in45, 1 },
  { "crc32w", in46, 0 },
  { "aese", in47, 0 },
  { "fjcvtzs", in48, 0 },
  { "pacga", in49, 0 },
  { "pacia, autia", in50, 0 },
  { "irg (MTE)", in51, 0 },
  { "rdvl (SVE)", in52, 0 },
  { "ptrue (SVE)", in53, 0 },
  { "smstart (SME)", in54, 0 },
  { "zero {za} (SME)", in55, 0 },
  { "cpyfp (MOPS)", in56, 0 },
  { "setp (MOPS)", in57, 0 },
  { "rndr", in58, 0 },
  { "cfinv", in59, 0 },
  { "axflag", in60, 0 },
  { "gcspushm (GCS)", in61, 0 },
  { "gcssttr (GCS)", in62, 1 },
  { "svc #4660, x8 = getppid", in63, 0 },
  { "x8 = 5000", in64, 0 },
  { "x8 = -1", in65, 0 },
  { "x8 = 1 << 32 | getppid", in66, 0 },
};
static u8 data[4096] __attribute__((aligned(4096))) = { 1 };
void undefined(void) {
  catch_all(); u8 *ro = PAGES(1, 1, 0x22); u64 arg[] = { 0, (u64)data, 16, (u64)ro }, sum = 0; sum = *(volatile u8 *)ro;
  tell("HWCAP says that ID registers may be read", 1, L(!!(aux(AT_HWCAP) & HWCAP_CPUID)));
  for (u64 i = 0; i < sizeof reads / sizeof *reads; i++) TRY(reads[i].w, reads[i].f, 0, reads[i].how);
  for (u64 i = 0; i < sizeof does / sizeof *does; i++) { TRY(does[i].w, does[i].f, arg[does[i].arg], 0); if (does[i].arg == 1) data[0] = 1; }
  attempt(in63, 0); long a = GAVE; tell("it is getppid's", 1, L(a == C0(getppid)));
  attempt(in64, 0); a = GAVE; attempt(in65, 0); tell("calls that are none", 2, a, GAVE); attempt(in66, 0); tell("a number of 33 bits is getppid", 1, L((long)GAVE == C0(getppid)));
}
