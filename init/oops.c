/* oops.c: the first program of bin/boot-oops (our own writing), on B4c's kernel with init/oops-unit.c in it: two children, each stopped in the kernel by a fault of the
 * kernel's own, and then what shows that the machine goes on. With an argument the first of the two calls the kernel's BUG() instead; the second's report names the
 * taint the first left. What init.c's header says of the lines and of the printer holds here. */
#define begin begin_b2
#include "init.c"
#undef begin

static void child(const char *what, i64 which)
{
	i32 status = 0;
	i64 pid = sys(NR_fork);
	if (!pid) { sys(246, which, 0, 0, 0); quit(9); }
	put(what);
	ok("child", pid);
	yes("waited for", wait(pid, &status, 0) == pid);
	stat(status);
	settle();
	nl();
}

void begin(u64 *sp)
{
	(void)begin_b2;
	isinit = 1;
	sys(NR_mkdir, "/proc", 0555);
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	settle();
	put("arbace init: a fault of the kernel in a process");
	r("the planted call", sys(246, 0, 0, 0, 0));
	nl();
	if (sp[0] > 1) child("the kernel's BUG():", 3);
	else child("a null function pointer called:", 1);
	child("a division by zero:", 2);
	child("neither:", 0);
	put("arbace init: the end");
	r("sync", sys(NR_sync));
	nl();
	sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc);
	quit(0);
}
