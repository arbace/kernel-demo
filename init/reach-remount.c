/* reach-remount.c: the first program of a boot in which file systems are mounted again read-only and back (our own writing), on B4's kernel: a tmpfs of
 * its own and the disk's ext2. No other boot of the demo does it, so a fault planted there in fs/namespace was found by none (plan/LADDER.md). Each of
 * the kernel's reasons to refuse is asked for by itself: a file open to be written, and a file that is open but has lost its name. What init.c's header
 * says of the lines and of the printer holds here. */

#define begin begin_b2
#include "init.c"
#undef begin

enum { MS_RDONLY = 1, MS_REMOUNT = 32, MS_BIND = 4096 };

static char path[64];
static const char *at(const char *dir, const char *n)
{
	u64 i = 0;
	while (*dir) path[i++] = *dir++;
	while (*n) path[i++] = *n++;
	path[i] = 0;
	return path;
}
static i64 again(const char *dir, i64 flags) { return sys(NR_mount, 0, dir, 0, MS_REMOUNT | flags, 0); }
static i64 make(const char *dir, const char *n) { return shut(open(at(dir, n), CREAT | WRONLY, 0644)); }
static void readonly(const char *dir)   /* what the mount says of itself */
{
	i64 e = sys(NR_statfs, dir, &buf);
	yes("read-only", e == 0 && (buf.q[10] & 1));
}

static void twice(const char *what, const char *dir)
{
	i64 f;
	put(what);
	put(":");
	ok("a file", make(dir, "/kept"));
	readonly(dir);
	f = open(at(dir, "/kept"), WRONLY, 0);
	r("open to write, again read-only", again(dir, MS_RDONLY));
	r("write", sys(NR_write, f, "abc", 3));
	shut(f);
	make(dir, "/gone");
	f = open(at(dir, "/gone"), RDONLY, 0);
	r("unlink", sys(NR_unlink, path));
	r("its name gone, again read-only", again(dir, MS_RDONLY));
	shut(f);
	r("closed", again(dir, MS_RDONLY));
	readonly(dir);
	nl();
	put(what);
	put(": read-only:");
	ok("a new file", make(dir, "/new"));
	r("mkdir", sys(NR_mkdir, at(dir, "/made"), 0755));
	r("unlink", sys(NR_unlink, at(dir, "/kept")));
	ok("to write", shut(open(at(dir, "/kept"), WRONLY, 0)));
	f = open(at(dir, "/kept"), RDONLY, 0);
	r("read", sys(NR_read, f, &buf, 16));
	shut(f);
	r("once more", again(dir, MS_RDONLY));
	r("back", again(dir, 0));
	readonly(dir);
	ok("a new file", make(dir, "/new"));
	r("mkdir", sys(NR_mkdir, at(dir, "/made"), 0755));
	nl();
}

void begin(u64 *sp)
{
	(void)sp;
	(void)begin_b2;
	isinit = 1;
	sys(NR_mkdir, "/dev", 0755);
	sys(NR_mkdir, "/proc", 0555);
	sys(NR_mkdir, "/ram", 0755);
	sys(NR_mkdir, "/bind", 0755);
	sys(NR_mkdir, "/disk", 0755);
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	settle();
	put("arbace init: file systems mounted again");
	r("devtmpfs", sys(NR_mount, "devtmpfs", "/dev", "devtmpfs", 2, 0));
	r("tmpfs", sys(NR_mount, "ram", "/ram", "tmpfs", 0, 0));
	r("ext2", sys(NR_mount, "/dev/vda", "/disk", "ext2", 0, 0));
	settle();
	nl();
	twice("tmpfs", "/ram");
	twice("ext2", "/disk");
	put("one place of two:");
	r("bind", sys(NR_mount, "/ram", "/bind", 0, MS_BIND, 0));
	r("read-only there", again("/bind", MS_BIND | MS_RDONLY));
	ok("a file there", make("/bind", "/there"));
	ok("and here", make("/ram", "/here"));
	r("the whole read-only", again("/ram", MS_RDONLY));
	ok("a file here", make("/ram", "/more"));
	r("the whole back", again("/ram", 0));
	ok("a file here", make("/ram", "/more"));
	ok("there", make("/bind", "/there"));
	r("umount", sys(NR_umount2, "/bind", 0));
	r("umount", sys(NR_umount2, "/ram", 0));
	r("umount", sys(NR_umount2, "/disk", 0));
	settle();
	nl();
	put("arbace init: the end");
	nl();
	r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc));
	nl();
	quit(0);
}
