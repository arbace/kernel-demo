/* main.c: the module of bin/boot-smash, FOR ITS GUEST ALONE (our own writing). how=regs tells what stands in the registers behind three functions of unit.c; how=fit has an array of 16 bytes filled, how=over
 * has 40 bytes written into it, which must stop the machine. It does nothing at all unless the process that loads it is the first of the whole machine (current->pid is the machine's number, not a
 * container's), and that says how. It never stays: each way ends with an error of its own, so that the next one can be loaded. */
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/string.h>
#include "told.h"

static char *how;
module_param(how, charp, 0);

unsigned long smash_it(unsigned long n);
void smash_see_plain(unsigned long *w);
void smash_see_tail(unsigned long *w);
void smash_see_said(unsigned long *w);
void smash_fill(unsigned char *p, unsigned long n);
unsigned long smash_next(unsigned long a, unsigned long b, unsigned long c, unsigned long d, unsigned long e, unsigned long f);

noinline void smash_fill(unsigned char *p, unsigned long n) { while (n--) { *p++ = 0x41; barrier(); } }
noinline unsigned long smash_next(unsigned long a, unsigned long b, unsigned long c, unsigned long d, unsigned long e, unsigned long f) { return a + b + c + d + e + f; }

static void tell(const char *what, const unsigned long *w)
{
	char line[96];
	int k, n = 0;
	for (k = 0; k < 8; k++) n += scnprintf(line + n, sizeof line - n, " %s %s", smash_reg[k], smash_told(w, k));
	pr_info("smash: behind %s:%s\n", what, line);
}

static int __init smash_in(void)
{
	if (current->pid != 1 || !how) return -EPERM;
	static unsigned long w[9];
	if (!strcmp(how, "regs")) {
		smash_see_plain(w); tell("plain", w);
		smash_see_tail(w); tell("tail", w);
		smash_see_said(w); tell("said", w);
	} else {
		unsigned long n = strcmp(how, "over") ? 16 : 40;
		pr_info("smash: %lu bytes into 16\n", n);
		pr_info("smash: back from %lu, %lu\n", n, smash_it(n));
	}
	return -ECANCELED;
}
module_init(smash_in);
MODULE_LICENSE("Dual MIT/GPL");
MODULE_DESCRIPTION("the demo's smashed stack, for its guest alone");
