/* init4.c: the first program of the first boot with a disk (plan/B4.md; our own writing): it mounts /dev/vda, an ext2 of bin/diskimage's,
 * reads what the host's mke2fs put there, writes, unmounts, mounts again and finds what it wrote, and ends the machine. What init.c's header
 * says of the lines and of the printer holds here. */

#define begin begin_b2
#include "init.c"
#undef begin

enum { NR_fsync = 74 };
#define MS_RDONLY 1

static u32 sum(const char *path)        /* the sum of a file's bytes, each times its place's low byte, so that an order counts; and its size in count */
{
	i64 f = open(path, RDONLY, 0), n, i;
	u32 s = 0;
	count = 0;
	if (f < 0) { count = f; return 0; }
	while ((n = sys(NR_read, f, big, sizeof big)) > 0)
		for (i = 0; i < n; i++) s = s * 31 + big[i], count++;
	if (n < 0) count = n;
	sys(NR_close, f);
	return s;
}
static void file(const char *path)
{
	u32 s = sum(path);
	r(path, count);
	x("sum", s);
}

void begin(u64 *sp)
{
	i64 f, i;
	(void)sp;
	(void)begin_b2;
	isinit = 1;
	sys(NR_mkdir, "/dev", 0755);
	sys(NR_mkdir, "/proc", 0555);
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	settle();
	put("arbace init: a disk");
	r("devtmpfs", sys(NR_mount, "devtmpfs", "/dev", "devtmpfs", 2, 0));
	r("mkdir", sys(NR_mkdir, "/disk", 0755));
	nl();
	show("/proc/partitions");
	put("the disk itself:");
	ok("open", f = open("/dev/vda", RDONLY, 0));
	sys(NR_ioctl, f, 0x80081272, &buf);                                    /* BLKGETSIZE64 */
	r("bytes", buf.q[0]);
	r("read", sys(NR_pread, f, &buf, 1024, 1024));
	x("ext2's mark", ((u16 *)&buf)[28]);
	sys(NR_close, f);
	nl();
	i = sys(NR_mount, "/dev/vda", "/disk", "ext2", 0, 0);
	settle();
	put("mounted:");
	r("ext2", i);
	fstype("/disk");
	r("blocks", buf.q[2]);
	r("chdir", sys(NR_chdir, "/disk"));
	entries(f = open(".", RDONLY | DIRECTORY, 0));
	sys(NR_close, f);
	nl();
	put("what is there:");
	file("hello");
	file("d/large");
	r("a link to", sys(NR_readlink, "d/link", &buf, 64));
	file("d/link");
	ok("no such", open("none", RDONLY, 0));
	nl();
	put("written:");
	ok("create", f = open("new", RDWR | CREAT | EXCL, 0644));
	for (i = 0; i < A(sizeof big); i++) big[i] = i * 7 + (i >> 8);
	for (i = 0; i < 4; i++) r("bytes", sys(NR_write, f, big, sizeof big));
	r("fsync", sys(NR_fsync, f));
	sys(NR_close, f);
	r("mkdir", sys(NR_mkdir, "e", 0700));
	r("rename", sys(NR_rename, "hello", "e/hello"));
	r("unlink", sys(NR_unlink, "d/large"));
	r("symlink", sys(NR_symlink, "../new", "e/l"));
	r("chdir", sys(NR_chdir, "/"));
	r("umount", sys(NR_umount2, "/disk", 0));
	nl();
	i = sys(NR_mount, "/dev/vda", "/disk", "ext2", MS_RDONLY, 0);
	settle();
	put("again, to read:");
	r("mount", i);
	sys(NR_chdir, "/disk");
	file("e/l");
	file("e/hello");
	ok("the file taken away", open("d/large", RDONLY, 0));
	r("mkdir", sys(NR_mkdir, "f", 0700));
	sys(NR_chdir, "/");
	r("umount", sys(NR_umount2, "/disk", 0));
	nl();
	put("arbace init: the end");
	nl();
	r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc));
	nl();
	quit(0);
}
