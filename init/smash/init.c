/* init.c: the first program of bin/boot-smash's guest (our own writing): it loads /smash.ko three times, each time told how, the last time to the machine's end.
 * It asks first whether it is that: process 1, in a machine where nobody has mounted /proc yet, started with the word smash.guest on the kernel's command line. */
#define begin begin_b2
#include "../init.c"
#undef begin

static int guest(void)
{
	static const char word[] = "smash.guest";
	i64 f, n, k, j;
	if (sys(NR_getpid) != 1 || open("/proc/cmdline", RDONLY, 0) >= 0) return 0;
	sys(NR_mkdir, "/proc", 0555);
	if (sys(NR_mount, "proc", "/proc", "proc", 14, 0)) return 0;
	f = open("/proc/cmdline", RDONLY, 0);
	n = f < 0 ? 0 : sys(NR_read, f, big, 4096);
	for (k = 0; k < n; k++) {
		for (j = 0; word[j] && k + j < n && big[k + j] == (u8)word[j]; j++) ;
		if (!word[j]) return 1;
	}
	return 0;
}

static void load(const char *how)
{
	i64 f = open("/smash.ko", RDONLY, 0);
	put("arbace init: smash.ko");
	put(how);
	nl();
	settle();
	put("arbace init: it ended with");
	pnum(f < 0 ? f : sys(NR_finit_module, f, how, 0));
	shut(f);
	settle();
	nl();
}

void begin(u64 *sp)
{
	if (!guest()) quit(2);
	(void)begin_b2; (void)sp;
	isinit = 1;
	settle();
	load(" how=regs");
	load(" how=fit");
	load(" how=over");
	put("arbace init: the end");
	nl();
	sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc);
	quit(0);
}
