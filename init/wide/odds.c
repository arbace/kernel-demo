/* What the other parts leave out: calls this configuration may lack, process and namespace descriptors as files, file systems without a store,
 * long links, a shared page put out to the disk, the settings of the kernel's work queues, the older makes of calls. */
#include "abi.h"

static u8 buf[8192];
static i64 lists_(const char *d) { i64 f = file(d, DIRECTORY), n = sys(getdents64, f, buf, 8192), k, c = 0; for (k = 0; k < n; k += *(u16 *)(buf + k + 16)) c++; shut(f); return n < 0 ? n : c; }
static i64 link_of(i64 f) { static char nm[16] = "fd/"; i64 n; number_in(nm + 3, f); memset(buf, 0, 100); n = sys(readlink, of(sys(getpid), nm), buf, 99); return n; }
struct handle { u32 n; i32 t; u8 h[128]; };
static void as_file(const char *w, i64 f, i64 root)
{
	static struct handle h;
	u64 st[20];
	i32 m;
	i64 r, k;
	h.n = 128;
	tell(w, sys(fstat, f, st), sys(fchmod, f, 0700), sys(fchown, f, 5, 5), sys(fsetxattr, f, "trusted.own", "x", 1, 0), sys(fgetxattr, f, "trusted.own", buf, 9), sys(flistxattr, f, buf, 99), sys(fsetxattr, f, "user.x", "x", 1, 0));
	r = sys(name_to_handle_at, f, "", &h, &m, 0x1000);
	k = sys(open_by_handle_at, root, &h, 0);
	tell("  by handle: made, opened, one that isn't; by name, what it can: read, seek", r, ok(k), (h.h[0] ^= 0x55, h.h[5] ^= 0x33, ok(shut(sys(open_by_handle_at, root, &h, 0)))), L(link_of(f) > 0), sys(read, f, buf, 9), sys(lseek, f, 0, 0));
	shut(k);
}
void odds(void)
{
	static const u16 lacks[] = { 425, 426, 427, 179, 443, 175, 176, 313, 240, 241, 242, 243, 244, 245, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 288, 299, 307, 248, 249, 250,
	                             237, 238, 239, 256, 279, 450, 317, 321, 323, 453, 471, 134, 246, 320, 156, 174, 177, 178, 180, 181, 183, 185, 212, 214, 236, 170 + 400 };
	i64 k, f, r, p;
	u64 st[20];
	static struct { u64 at, len; u32 flags, mapped, room, z; struct { u64 a, b, c, d[2]; u32 fl, e[3]; } x[4]; } fm;
	p = child(({ void c(void) { u64 j; s("calls that may be missing, with nothing right in them:"); for (j = 0; j < LEN(lacks); j++) { if (j && j % 16 == 0) { end(); s(" "); } put(' '); num(lacks[j]); put('/'); num(call6(lacks[j], -1, -1, -1, -1, -1, -1)); } end(); } c; })); state(p, 0);
	end_of("two that only a probe's own code may make", state(child(({ void c(void) { done(call6(335, 0, 0, 0, 0, 0, 0) ? 38 : 0); } c; })), 0)); end_of("  the other", state(child(({ void c(void) { done(call6(336, 0, 0, 0, 0, 0, 0) ? 38 : 0); } c; })), 0));
	/* the older makes */
	{ i64 tv[4] = { 1000, 0, 2000, 0 }, ut[2] = { 3000, 4000 }; shut(file("/tmp/old", CREAT | RDWR)); tell("older makes: times by three calls, a link, own numbers, a pipe, a clock, counters", sys(utimes, "/tmp/old", tv), call6(132, L("/tmp/old"), L(ut), 0, 0, 0, 0), call6(261, -100, L("/tmp/old"), L(tv), 0, 0, 0), sys(link, "/tmp/old", "/tmp/older"), sys(getegid), call6(111, 0, 0, 0, 0, 0, 0) >= 0, ({ i32 q[2]; k = sys(pipe, q); shut(q[0]); shut(q[1]); k; }), ok(shut(call6(253, 0, 0, 0, 0, 0, 0))), ok(shut(sys(eventfd, 3)))); }
	/* descriptors of processes and of namespaces */
	f = sys(pidfd_open, sys(getpid), 0); as_file("a process's descriptor as a file: told, a mode, an owner, a word of its own, read, told, another kind", f, -10002);
	{ u64 g[12] = { 0 }; r = sys(ioctl, f, 0xc040ff0b, g); tell("  asked for more: some of it", r, L(g[0] != 0)); } for (r = 0, k = 1; k < 11; k++) { i64 n = sys(ioctl, f, 0xff00 + k, 0); r = r * 2 + (n >= 0); shut(n); } tell("  its namespaces opened by it, one bit each", r); shut(f);
	f = file("/proc/self/ns/uts", 0); as_file("a namespace's: the same", f, -10003); { i64 n = file("/tmp/nsf", CREAT | RDWR); shut(n); r = sys(mount, "/proc/self/ns/uts", "/tmp/nsf", 0, 0x1000, 0); read_all("/proc/self/mountinfo"); tell("  held by a mount: made, told, taken", r, times("nsfs"), sys(umount2, "/tmp/nsf", 0)); } shut(f);
	{ struct { u32 size, z; u64 id; u32 type, z2; u64 user; } q = { 32, 0, 0, 0x04000000, 0, 0 }; u64 id[8]; tell("  all of a kind listed: some, a flag, no room", L(call6(470, L(&q), L(id), 8, 0, 0, 0) > 0), call6(470, L(&q), L(id), 8, 9, 0, 0), call6(470, L(&q), L(id), 0, 0, 0, 0)); }
	for (s("places that aren't directories of anyone:"), k = 10002; k < 10011; k++) { put(' '); num(ok(sys(openat, -k, ".", DIRECTORY, 0))); put('/'); num(sys(newfstatat, -k, "x", st, 0)); } end();
	p = child(({ void c(void) { i64 j; for (s("  gone to:"), j = 10002; j < 10011; j++) { put(' '); num(sys(fchdir, -j)); put('/'); num(ok(file(".", DIRECTORY))); } end(); } c; })); state(p, 0);
	/* without a store: ramfs */
	sys(mkdir, "/tmp/ram", 0755); r = sys(mount, "ramfs", "/tmp/ram", "ramfs", 0, 0); { static char lng[200]; memset(lng, 'l', 199); tell("ramfs: mounted, a directory, a link, a long one, read, names, moved, exchanged, a full one, taken", r, sys(mkdir, "/tmp/ram/d", 0755), sys(symlink, "d", "/tmp/ram/s"), sys(symlink, lng, "/tmp/ram/long"), sys(readlink, "/tmp/ram/long", buf, 999), lists_("/tmp/ram"), sys(rename, "/tmp/ram/s", "/tmp/ram/t"), sys(renameat2, -100, "/tmp/ram/t", -100, "/tmp/ram/d", 2), sys(rename, "/tmp/ram/t", "/tmp/ram/long"), sys(rmdir, "/tmp/ram/d"));
	  k = file("/tmp/ram/f", CREAT | RDWR); tell("  a file: written, longer, linked, asked, read", sys(pwrite, k, "abc", 3, 5000), sys(ftruncate, k, 9000), sys(link, "/tmp/ram/f", "/tmp/ram/g"), (sys(fstat, k, st), st[2]), sys(pread, k, buf, 8192, 0)); shut(k);
	  tell("  long links elsewhere: in memory, on the disk, through one", sys(symlink, lng, "/tmp/long"), sys(readlink, "/tmp/long", buf, 999), sys(symlink, lng, "/disk/long"), sys(readlink, "/disk/long", buf, 999), ok(file("/disk/long", 0)), ok(file("/tmp/long", 0)), sys(unlink, "/disk/long"));
	  tell("  a directory of another, opened while it is written to", ({ i64 d = file("/tmp/ram", DIRECTORY), n = sys(getdents64, d, buf, 60); shut(file("/tmp/ram/new", CREAT | RDWR)); sys(lseek, d, 2, 0); n > 0 ? L(sys(getdents64, d, buf, 8192) > 0) : n; })); sys(umount2, "/tmp/ram", 0); }
	tell("a place kept empty: names, one in it, made in it, asked", lists_("/proc/sys/fs/binfmt_misc"), ok(file("/proc/sys/fs/binfmt_misc/x", 0)), sys(mkdir, "/proc/sys/fs/binfmt_misc/x", 0755), sys(stat, "/proc/sys/fs/binfmt_misc", st), sys(chmod, "/proc/sys/fs/binfmt_misc", 0700));
	/* where a file's parts are; the same bytes in two */
	k = file("/disk/map", CREAT | RDWR | TRUNC); memset(buf, 'm', 8192); sys(write, k, buf, 8192); sys(fsync, k); fm.len = -1; fm.room = 4; tell("where a file's parts are: asked, some, a block of it, how much it takes, its system's name", sys(ioctl, k, 0xc020660b, &fm), L(fm.mapped > 0), ({ i32 b = 0; i64 e = sys(ioctl, k, 1, &b); e ? e : L(b > 0); }), ({ i32 b = 0; sys(ioctl, k, 0x541b, &b); (i64)b; }), sys(ioctl, k, 0x80811501, buf) * 0, ({ u8 u[17]; sys(ioctl, k, 0x80111500, u); }));
	{ static struct { u64 at, len; u16 n, r1; u32 r2; struct { i64 fd; u64 at, done; i32 st; u32 r; } x[1]; } d; d.len = 4096; d.n = 1; d.x[0].fd = k; d.x[0].at = 4096; tell("  the same bytes: asked, told of it; a part of another", sys(ioctl, k, 0xc0189436, &d), d.x[0].st, ({ struct { i64 fd; u64 a, b, c; } c = { k, 0, 4096, 8192 }; sys(ioctl, k, 0x4020940d, &c); }), sys(ioctl, k, 0x40305828, ({ static struct { u16 t, w; i64 s, l; i32 a, p; u32 z[4]; } r_ = { 0, 0, 0, 100, 0, 0, { 0 } }; &r_; }))); } shut(k); sys(unlink, "/disk/map");
	tell("a file system held still, let go; its place told", ({ i64 d = file("/disk", 0); r = sys(ioctl, d, 0xc0045877, 0); r * 100 + sys(ioctl, d, 0xc0045878, 0); }), ({ i64 d = file("/tmp", 0); sys(ioctl, d, 0xc0045877, 0); }));
	/* a page of memory shared, put out to the disk and fetched */
	{ i64 g = file("/disk/sw", CREAT | RDWR | TRUNC), m; u8 *a; memset(buf, 0, 8192); for (k = 0; k < 60; k++) sys(write, g, buf, 4096); *(u32 *)(buf + 1024) = 1; *(u32 *)(buf + 1028) = 59; memcpy(buf + 4086, "SWAPSPACE2", 10); sys(pwrite, g, buf, 4096, 0); sys(fsync, g); shut(g); r = call6(167, L("/disk/sw"), 0, 0, 0, 0, 0); m = sys(memfd_create, "s", 0); sys(ftruncate, m, 16 * 4096); a = (u8 *)sys(mmap, 0, 16 * 4096, 3, 1, m, 0); memset(a, 9, 16 * 4096); k = sys(madvise, a, 16 * 4096, 21); { i64 c = 0, j; for (j = 0; j < 16; j++) c += a[j * 4096]; tell("shared pages put out: a place, out, their bytes fetched, the place given back", r, k, c, call6(168, L("/disk/sw"), 0, 0, 0, 0, 0)); } shut(m); sys(unlink, "/disk/sw"); }
	{ i64 id = call6(29, 0, 8192, 01600, 0, 0, 0); tell("a shared piece: made, held in memory, let go, gone", ok(id), call6(31, id, 11, 0, 0, 0, 0), call6(31, id, 12, 0, 0, 0, 0), call6(31, id, 0, 0, 0, 0, 0)); }
	/* the kernel's own work: its queues, its log's console */
	{ static const struct { const char *f, *w; } a[] = { { "writeback/max_active", "8" }, { "writeback/max_active", "0" }, { "writeback/nice", "-3" }, { "writeback/nice", "0" }, { "writeback/cpumask", "1" }, { "writeback/affinity_scope", "system" }, { "writeback/affinity_scope", "none-such" }, { "writeback/affinity_strict", "1" }, { "writeback/affinity_strict", "0" }, { "cpumask", "1" } }; static char q[90] = "/sys/devices/virtual/workqueue/"; u64 n = length(q); for (s("a queue of work, set (1) or refused:"), k = 0; k < L(LEN(a)); k++) { memcpy(q + n, a[k].f, length(a[k].f) + 1); r = say(q, a[k].w); put(' '); s(a[k].f); put(' '); num(r > 0 ? 1 : r); } end(); }
	tell("how the log's writers are held: off, on, slowly, what isn't", say("/proc/sys/kernel/printk_devkmsg", "on"), say("/proc/sys/kernel/printk_devkmsg", "ratelimit"), say("/proc/sys/kernel/printk_devkmsg", "none"));
	{ static char nm[16] = "fdinfo/"; i64 t = file("/dev/tty3", RDWR | NOCTTY); number_in(nm + 7, t); tell("a screen's file told of", L(read_all(of(sys(getpid), nm)) > 0)); shut(t); }
	tell("the driver of the screens: let go, taken again", L(say("/sys/class/vtconsole/vtcon0/bind", "0") != 0), L(say("/sys/class/vtconsole/vtcon0/bind", "1") != 0));
	{ i32 q; f = sys(memfd_create, "x", 1); tell("a file in memory by handle; its links of old", ({ static struct handle h; h.n = 128; i64 e = sys(name_to_handle_at, f, "", &h, &q, 0x1000); e; }), L(link_of(f) > 0)); shut(f); }
	{ u64 g[3] = { (u64)"none", 0, 0 }; r = sys(open_tree_attr, -100, "/tmp", 1 | 0x8000, ({ static u64 at_[4] = { 1, 0, 0, 0 }; at_; }), 32); tell("a tree with its attributes at once; asked of one in it", ok(r), ok(shut(sys(openat, r, "none", CREAT | RDWR, 0600)))); shut(r); (void)g; }
	end_of("a stack put far from its place, then more of it", state(child(({ void c(void) { u8 *a = map(1 << 16, 3); __asm__ volatile("mov %%rsp, %%rbx\n\tlea 60000(%0), %%rsp\n\tpush %%rax\n\tpop %%rax\n\tmov %%rbx, %%rsp" :: "r"(a) : "rbx", "memory"); done(3); } c; })), 0));
}
