/* oops-unit.c: a unit planted in B4c's kernel (bin/boot-oops; our own writing, by gcc or by c2r): what C leaves undefined and the processor stops, in a system call,
 * so in the calling process's context; and a BUG() of the kernel's own, to compare with. The name is a call that B4c's kernel does not have (its own is weak); the first argument stands at the registers' 15th word. */
#include <linux/bug.h>

int (*oops_none)(int);
int oops_zero;

static noinline int oops_call(int x) { return oops_none(x) + 1; }
static noinline int oops_divide(int x) { return x / oops_zero; }
static noinline int oops_bug(int x) { if (x) BUG(); return x; }

long __x64_sys_kexec_load(const unsigned long *regs);
long __x64_sys_kexec_load(const unsigned long *regs)
{
	switch (regs[14]) {
	case 1: return oops_call(7);
	case 2: return oops_divide(7);
	case 3: return oops_bug(7);
	}
	return 99;
}
