/* Mounts, their namespaces, and programs begun: fs/namespace, fs/pnode, fs/nsfs, fs/exec, fs/binfmt_elf, fs/binfmt_script, kernel/nsproxy, kernel/user_namespace. */
#include "abi.h"

static u8 buf[8192];
static i64 tmpfs(const char *at_, const char *how_) { sys(mkdir, at_, 0755); return sys(mount, "tmpfs", at_, "tmpfs", 0, how_); }
/* how many mounts this process sees at or below P */
static i64 below(const char *p) { char w[64]; u64 n = length(p); read_all("/proc/self/mountinfo"); w[0] = ' '; memcpy(w + 1, p, n + 1); return times(w); }
static i64 in_child(void (*f)(void)) { return state(child(f), 0); }

/* each new kind of namespace: made, another than before, entered by its file */
static void one(const char *w, u64 flag, const char *f)
{
	i64 old = file(f, RDONLY), r = sys(unshare, flag), now = file(f, RDONLY), k;
	u64 a[20], b[20];
	sys(fstat, old, a); sys(fstat, now, b);
	s(w); s(": made, another, its kind, back to the old, by a wrong kind, by a file that is none: "); num(r); put(' '); num(a[1] != b[1]); put(' '); hex(sys(ioctl, now, 0xb703)); put(' ');
	k = sys(setns, old, 0); num(k); put(' '); num(sys(setns, old, 0x40000000)); put(' '); num(sys(setns, 1, 0)); end();
	shut(old); shut(now);
}
static void ns_uts(void) { one("names of the machine", 0x04000000, "/proc/self/ns/uts"); }
static void ns_mnt(void) { one("mounts", 0x00020000, "/proc/self/ns/mnt"); }
static void ns_ipc(void) { one("messages and shared memory", 0x08000000, "/proc/self/ns/ipc"); }
static void ns_time(void)
{
	i64 r = sys(unshare, 0x80), k, p;
	ts_t t;
	tell("the clocks' own: made, set 1000 s on, a clock that has none", r, k = say("/proc/self/timens_offsets", "monotonic 1000 0\nboottime 2000 0\n"), say("/proc/self/timens_offsets", "realtime 1 0\n"));
	sys(clock_gettime, 1, &t);
	k = sys(unshare, 0x80); (void)k;
	{ static i64 was; was = t.sec; p = child(({ void c(void) { ts_t n; sys(clock_gettime, 1, &n); tell("  a child's: a thousand seconds on, a sleep to a moment", L(n.sec - was >= 1000 && n.sec - was < 1010), ({ n.nsec += 3 * MS; if (n.nsec > 999999999) n.nsec -= 1000000000, n.sec++; sys(clock_nanosleep, 1, 1, &n, 0); })); read_all("/proc/self/timens_offsets"); tell("  as told", times(" 1000 "), times(" 2000 ")); } c; })); }
	state(p, 0);
}
static void ns_pid(void)
{
	i64 r = sys(unshare, 0x20000000), p;
	tell("processes: a new one for the children", r);
	p = child(({ void c(void) {
		i64 k = sys(fork);
		if (!k) { nap(30); done(3); }
		tell("  the first in it: its number, its parent's, a child's", sys(getpid), sys(getppid), k);
		on(TERM, comes, SIGINFO); came = 0; sys(kill, 1, KILL); sys(kill, 1, TERM); tell("  it kills itself: nothing; a signal it hears", came);
		end_of("  its child", state(k, 0));
		tell("  its own /proc", (sys(unshare, 0x20000), sys(mount, 0, "/", 0, 0x44000, 0), sys(mount, "proc", "/proc", "proc", 0, 0)), L(read_all("/proc/1/stat") > 0), L(read_all("/proc/3/stat")));
		tell("  the last number told, set, the next one's", L(read_all("/proc/sys/kernel/ns_last_pid") > 0), say("/proc/sys/kernel/ns_last_pid", "76"), ({ i64 x = child(({ void z(void) { } z; })); state(x, 0); x; }));
		if (!sys(fork)) for (;;) sys(pause);
		done(5); } c; }));
	end_of("  the first of them, and with it the rest", state(p, 0));
	tell("  nobody can be born there now", sys(fork));
}
static void ns_user(void)
{
	i64 r = sys(unshare, 0x10000000), a, b, c;
	u32 id[3];
	tell("users: made, who one is there", r, sys(getuid), sys(getgid));
	a = say("/proc/self/setgroups", "deny"); b = say("/proc/self/uid_map", "0 0 1\n"); c = say("/proc/self/gid_map", "0 0 1\n");
	tell("  mapped: groups denied, users, groups; who now; again", a, b, c, sys(getuid), say("/proc/self/uid_map", "0 0 1\n"));
	tell("  another user there, groups, its map", sys(setuid, 5), sys(setgroups, 0, 0), (read_all("/proc/self/uid_map"), times("4294967295")), times(" 1\n"));
	tell("  may it: mount in the old one's, name the machine, the clock", sys(mount, "tmpfs", "/tmp", "tmpfs", 0, 0), sys(sethostname, "x", 1), sys(settimeofday, id, 0));
	tell("  with mounts of its own: made, a tmpfs, a disk", sys(unshare, 0x20000), tmpfs("/tmp/u", 0), sys(mount, "/dev/vda", "/tmp/u", "ext2", 0, 0));
	{ i64 f = file("/proc/self/ns/user", 0), o = sys(ioctl, f, 0xb702), g = sys(ioctl, f, 0xb701), u = -1; i64 e = sys(ioctl, f, 0xb704, &u); tell("  asked of its file: the one above, its owner's; the user that made it", ok(o), ok(g), e, (i64)(i32)u); }
	{ i64 n = 0; while (n < 40 && !(r = sys(unshare, 0x10000000))) { n++; say("/proc/self/setgroups", "deny"); say("/proc/self/uid_map", "0 0 1\n"); say("/proc/self/gid_map", "0 0 1\n"); } tell("  one within another: how many, then", n, r); }
}
static void ns_new(void)
{
	i64 p = sys(fork), f, r;
	if (!p) { sys(unshare, 0x04000000); sys(sethostname, "within", 6); for (;;) sys(pause); }
	nap(20); f = sys(pidfd_open, p, 0);
	r = sys(setns, f, 0x04000000); sys(uname, buf); tell("into another process's by its descriptor: result, the name's there; a kind that isn't", r, L(same(buf + 65, "within", 7)), sys(setns, f, 1));
	sys(kill, p, KILL); state(p, 0); tell("  when it is gone", sys(setns, f, 0x04000000));
}
void namespaces(void)
{
	in_child(ns_uts); in_child(ns_mnt); in_child(ns_ipc); in_child(ns_time); in_child(ns_pid); in_child(ns_user); in_child(ns_new);
	tell("a flag that isn't, a thread's alone", sys(unshare, 1), sys(unshare, 0x400));
}

void mounts(void)
{
	u64 set[4] = { 1, 0, 0, 0 }, k;                                        /* struct mount_attr: set, cleared, spread, a user namespace */
	i64 a, b, f, r;
	static u64 out[128], ids[64];
	struct { u32 size, ns; u64 id, param; } q = { 24, 0, 0, 0 };
	sys(unshare, 0x20000);
	tell("all made private", sys(mount, 0, "/", 0, 0x44000, 0));
	tell("one, one in it", tmpfs("/tmp/m", 0), tmpfs("/tmp/m/in", 0)); shut(file("/tmp/m/f", CREAT | RDWR));
	sys(mkdir, "/tmp/b", 0755); sys(mkdir, "/tmp/c", 0755); sys(mkdir, "/tmp/s", 0755);
	tell("bound: itself, with what is in it: mounts there", sys(mount, "/tmp/m", "/tmp/b", 0, 0x1000, 0), below("/tmp/b"), sys(mount, "/tmp/m", "/tmp/c", 0, 0x5000, 0), below("/tmp/c"));
	tell("  made to be read alone: result, a file made; the other", sys(mount, 0, "/tmp/b", 0, 0x1021, 0), ok(shut(file("/tmp/b/g", CREAT | RDWR))), ok(shut(file("/tmp/m/g", CREAT | RDWR))));
	tell("shared; one more in it, seen at both; followed; a new one there", sys(mount, 0, "/tmp/c", 0, 0x104000, 0), sys(mount, "/tmp/c", "/tmp/s", 0, 0x1000, 0), sys(mount, 0, "/tmp/s", 0, 0x80000, 0), (sys(mkdir, "/tmp/c/n", 0755), tmpfs("/tmp/c/n", 0)), below("/tmp/s/n"));
	tell("  the other way: not seen; shared and following", (sys(mkdir, "/tmp/s/o", 0755), tmpfs("/tmp/s/o", 0)), below("/tmp/c/o"), sys(mount, 0, "/tmp/s", 0, 0x100000, 0), (read_all("/proc/self/mountinfo"), times("master:") > 0));
	tell("  taken away at the first: gone at both", sys(umount2, "/tmp/c/n", 0), below("/tmp/s/n"));
	tell("  not to be bound: made, bound", sys(mount, 0, "/tmp/m/in", 0, 0x20000, 0), sys(mount, "/tmp/m/in", "/tmp/b", 0, 0x1000, 0));
	tell("moved: result, there, here; of a shared one; into itself", (sys(mkdir, "/tmp/to", 0755), sys(mount, "/tmp/m/in", "/tmp/to", 0, 0x2000, 0)), below("/tmp/to"), below("/tmp/m/in"), sys(mount, "/tmp/s/o", "/tmp/to", 0, 0x2000, 0), sys(mount, "/tmp/m", "/tmp/m/in", 0, 0x2000, 0));
	tell("busy: a file open, a mount within; detached with it; its file still there", (f = file("/tmp/m/f", RDWR), sys(umount2, "/tmp/m", 0)), sys(umount2, "/tmp/m", 2), sys(write, f, "x", 1), below("/tmp/m")); shut(f);
	tell("expired: marked, gone; none there; a flag", (tmpfs("/tmp/x", 0), sys(umount2, "/tmp/x", 4)), sys(umount2, "/tmp/x", 4), sys(umount2, "/tmp/x", 0), sys(umount2, "/tmp/x", 99));
	/* by descriptors */
	sys(mount, 0, "/tmp/to", 0, 0x40000, 0); sys(mkdir, "/tmp/x", 0755);
	a = sys(open_tree, -100, "/tmp/to", 0x80001); tell("a tree taken as a copy: made, put at another place, seen", ok(a), sys(move_mount, a, "", -100, "/tmp/x", 4), below("/tmp/x")); shut(a);
	a = sys(open_tree, -100, "/tmp/x", 0x80000); tell("  as it is; a flag that isn't", ok(shut(a)), sys(open_tree, -100, "/tmp/x", 0x10));
	k = 1; tell("attributes: to read alone, a file; back; one that isn't; shared", sys(mount_setattr, -100, "/tmp/x", 0, set, 32), ok(shut(file("/tmp/x/f", CREAT | RDWR))), (set[0] = 0, set[1] = 1, sys(mount_setattr, -100, "/tmp/x", 0, set, 32)), (set[0] = 1UL << 40, sys(mount_setattr, -100, "/tmp/x", 0, set, 32)), (set[0] = set[1] = 0, set[2] = 0x100000, sys(mount_setattr, -100, "/tmp/x", 0x8000, set, 32)));
	set[0] = 0x10 | 8; set[1] = 0x70; set[2] = 0; tell("  times of reading: never, nothing to run; run", sys(mount_setattr, -100, "/tmp/x", 0, set, 32), ({ i64 g = file("/tmp/x/p", CREAT | RDWR), e; sys(write, g, "#!/init\n", 8); sys(fchmod, g, 0755); shut(g); e = sys(execve, "/tmp/x/p", 0, 0); e; }));
	{ u64 u[4] = { 0x100000, 0, 0, 0 }; i64 p = sys(fork); if (!p) { sys(unshare, 0x10000000); for (;;) sys(pause); } nap(20); u[3] = file(of(p, "ns/user"), 0); say(of(p, "uid_map"), "0 1000 10\n"); say(of(p, "gid_map"), "0 1000 10\n");
	  a = sys(open_tree, -100, "/tmp/to", 0x80001); r = sys(mount_setattr, a, "", 0x1000, u, 32); b = sys(move_mount, a, "", -100, "/tmp/b", 4); shut(a); f = file("/tmp/to/mine", CREAT | RDWR); shut(f);
	  { u64 st[20]; i64 e = sys(stat, "/tmp/b/mine", st); tell("its users moved by a thousand: set, put there, a file's owner there; given to another", r, b, e, (i64)(u32)st[3 + 1], sys(chown, "/tmp/b/mine", 1003, 1003), (sys(stat, "/tmp/to/mine", st), (i64)(st[3] >> 32))); }
	  sys(umount2, "/tmp/b", 2); sys(kill, p, KILL); state(p, 0); }
	tell("groups joined: from one to another", ({ i64 x, y; tmpfs("/tmp/g1", 0); sys(mkdir, "/tmp/g2", 0755); sys(mount, "/tmp/g1", "/tmp/g2", 0, 0x1000, 0); sys(mount, 0, "/tmp/g1", 0, 0x100000, 0); x = sys(open_tree, -100, "/tmp/g1", 0); y = sys(move_mount, x, "", -100, "/tmp/g2", 0x104); y; }));
	tell("one laid beneath", (a = sys(open_tree, -100, "/tmp/to", 0x80001), sys(mount, 0, "/tmp/g2", 0, 0x40000, 0), sys(move_mount, a, "", -100, "/tmp/g2", 0x204)), (sys(umount2, "/tmp/g2", 0), below("/tmp/g2"))); shut(a);
	tell("a file system's context: by its place, read alone, back", ok(a = sys(fspick, -100, "/tmp/x", 0)), sys(fsconfig, a, 0, "ro", 0, 0), sys(fsconfig, a, 7, 0, 0, 0), sys(read, a, buf, 99)); shut(a);
	tell("  its options shown", (read_all("/proc/self/mounts"), times("/tmp/x tmpfs ro") + times("/tmp/x tmpfs rw")), L(read_all("/proc/self/mountstats") > 0), times("device tmpfs mounted on /tmp/x "));
	/* asked by number */
	{ static u32 sx[64]; r = sys(statx, -100, "/tmp/x", 0, 0x4000, sx); q.id = ((u64 *)sx)[18]; q.param = 0x1 | 0x2 | 0x4 | 0x8 | 0x10 | 0x20 | 0x40; }
	r = sys(statmount, &q, out, sizeof out, 0); tell("told by its number: result, no room, none of that number, a flag", r, sys(statmount, &q, out, 520, 0), (k = q.id, q.id = 12345, sys(statmount, &q, out, sizeof out, 0)), sys(statmount, &q, out, sizeof out, 1));
	q.id = -1; q.param = 0; a = sys(listmount, &q, ids, 64, 0); b = sys(listmount, &q, ids, 3, 0); tell("  all below the root: some, by three, going on, backwards", L(a > 5), b, (q.param = ids[2], sys(listmount, &q, ids, 3, 0)), (q.param = 0, sys(listmount, &q, ids, 3, 1)));
	f = file("/proc/self/ns/mnt", 0); r = sys(ioctl, f, 0x8008b705, &k); { u64 info[2] = { 16, 0 }; a = sys(ioctl, f, 0x8010b70a, info); b = (i64)(i32)(info[0] >> 32); } tell("the namespace asked: its number, how many are in it, the one before", r, a, L(b > 5), ok(shut(sys(ioctl, f, 0x8010b70c, &q)))); shut(f);
	/* another root */
	r = in_child(({ void c(void) { i64 x, y; sys(unshare, 0x20000); tmpfs("/tmp/r", 0); sys(mkdir, "/tmp/r/old", 0755); sys(chdir, "/tmp/r"); x = sys(pivot_root, ".", "old"); y = sys(pivot_root, "/", "/"); s("the root changed: "); num(x); put(' '); num(y); sys(chdir, "/"); put(' '); num(sys(umount2, "/old", 2)); put(' '); num(ok(file("/proc", 0))); end(); } c; })); (void)r;
	tell("refused: no such place, no such device, a file for a directory, no block device", sys(mount, "tmpfs", "/tmp/none", "tmpfs", 0, 0), sys(mount, "/dev/none", "/tmp/x", "ext2", 0, 0), sys(mount, "tmpfs", "/tmp/o", "tmpfs", 0, 0), sys(mount, "/dev/null", "/tmp/x", "ext2", 0, 0));
	tell("a tmpfs with a size, more, less than it holds, a word that isn't", tmpfs("/tmp/z", "size=64k,nr_inodes=5,uid=7,mode=700"), ({ i64 g = file("/tmp/z/f", CREAT | RDWR), n = 0, w; memset(buf, 1, 4096); while ((w = sys(write, g, buf, 4096)) > 0) n += w; shut(g); n; }), sys(mount, 0, "/tmp/z", 0, 0x20, "size=4k"), sys(mount, 0, "/tmp/z", 0, 0x20, "none=1"));
	tell("  files made until it is full", ({ i64 n = 0, g, e; char nm[] = "/tmp/z/a"; for (e = 0; n < 9; n++, nm[7]++) if ((g = file(nm, CREAT | RDWR)) < 0) { e = g; break; } else shut(g); n * 1000 - e; }));
	f = file("/proc/self/mounts", 0); { struct { i32 fd; u16 a, b; } p = { (i32)f, 2, 0 }; while (sys(read, f, buf, sizeof buf) > 0) ; a = sys(poll, &p, 1, 0); tmpfs("/tmp/y", 0); tell("a change told to who waits for one: before, after", a, sys(poll, &p, 1, 0), p.b); } shut(f);
	tell("  the file systems known", L(read_all("/proc/filesystems") > 0), times("\ttmpfs\n"), sys(sysfs, 1, "tmpfs") >= 0, sys(sysfs, 1, "none"), sys(sysfs, 3) > 5, sys(sysfs, 2, 0, buf));
}

/* ---- programs */
static u8 elf[4096];
static i64 written(const char *p, const void *b, u64 n) { i64 f = file(p, CREAT | RDWR | TRUNC); sys(write, f, b, n); sys(fchmod, f, 0755); shut(f); return f; }
/* a program of a few instructions: it ends with 21, or takes a fault */
static u64 small(int how_)
{
	static const u8 ends[] = { 0xbf, 21, 0, 0, 0, 0xb8, 231, 0, 0, 0, 0x0f, 0x05 }, falls[] = { 0x31, 0xc0, 0x88, 0x00 };
	u16 *h = (u16 *)elf;
	u32 *p = (u32 *)(elf + 64);
	memset(elf, 0, sizeof elf);
	memcpy(elf, "\177ELF\2\1\1", 7); h[8] = 2; h[9] = 62; *(u32 *)(elf + 20) = 1; *(u64 *)(elf + 24) = 0x500200; *(u64 *)(elf + 32) = 64; h[26] = 64; h[27] = 56; h[28] = 3;
	p[0] = 1; p[1] = 5; *(u64 *)(p + 4) = 0x500000; *(u64 *)(p + 8) = 0x300; *(u64 *)(p + 10) = 0x300; *(u64 *)(p + 12) = 4096;
	p += 14; p[0] = 1; p[1] = 6; *(u64 *)(p + 2) = 0x300; *(u64 *)(p + 4) = 0x601300; *(u64 *)(p + 8) = 0x10; *(u64 *)(p + 10) = 0x3000; *(u64 *)(p + 12) = 4096;       /* data and zeros behind */
	p += 14; p[0] = 0x6474e551; p[1] = 6;
	memcpy(elf + 0x200, how_ ? falls : ends, how_ ? sizeof falls : sizeof ends);
	return 0x310;
}
static const char *prog; static i64 prog_fd = -100; static int prog_flags;
static void begins(void) { char *av[] = { "x", 0 }; done(-sys(execveat, prog_fd, prog, av, av + 1, prog_flags)); }
static i64 ran(const char *p) { prog = p; prog_fd = -100; prog_flags = 0; return in_child(begins); }
void running(void)
{
	u64 n = small(0);
	i64 f;
	written("/tmp/small", elf, n); end_of("a small program of our own", ran("/tmp/small"));
	f = file("/tmp/small", RDONLY); prog = ""; prog_fd = f; prog_flags = 0x1000; end_of("  by its descriptor", in_child(begins)); prog_flags = 0x11000; tell("  asked alone whether it may", in_child(begins) >> 8);
	f = file("/tmp", DIRECTORY); prog = "small"; prog_fd = f; prog_flags = 0; end_of("  from a directory", in_child(begins)); prog_flags = 1; end_of("  a flag that isn't", in_child(begins)); shut(f);
	f = sys(memfd_create, "m", 1); sys(write, f, elf, n); prog = ""; prog_fd = f; prog_flags = 0x1000; end_of("  out of memory", in_child(begins)); shut(f);
	written("/tmp/s1", "#! /tmp/small  one two \n", 24); end_of("a script", ran("/tmp/s1"));
	written("/tmp/s2", "#!/tmp/s1\n", 10); end_of("  of a script", ran("/tmp/s2"));
	written("/tmp/s3", "#!/tmp/s3\n", 10); end_of("  of itself without end", ran("/tmp/s3")); written("/tmp/s4", "#!\n", 3); end_of("  of nothing", ran("/tmp/s4")); written("/tmp/s5", "#!/none\n", 8); end_of("  of what isn't there", ran("/tmp/s5"));
	written("/tmp/t1", "text\n", 5); end_of("a text", ran("/tmp/t1")); written("/tmp/t2", "", 0); end_of("nothing at all", ran("/tmp/t2")); end_of("a directory", ran("/tmp"));
	sys(chmod, "/tmp/small", 0644); end_of("one that may not run", ran("/tmp/small"));
	small(0); *(u16 *)(elf + 18) = 183; written("/tmp/e1", elf, n); end_of("another machine's", ran("/tmp/e1")); small(0); *(u16 *)(elf + 56) = 0; written("/tmp/e2", elf, n); end_of("no parts", ran("/tmp/e2"));
	small(0); *(u16 *)(elf + 16) = 3; *(u64 *)(elf + 64 + 16) = 0; *(u64 *)(elf + 120 + 16) = 0x101300; *(u64 *)(elf + 24) = 0x200; written("/tmp/e3", elf, n); end_of("one that stands anywhere", ran("/tmp/e3"));
	small(0); { u32 *p = (u32 *)(elf + 64 + 112); p[0] = 3; p[1] = 4; *(u64 *)(p + 2) = 0x2f0; *(u64 *)(p + 8) = 11; *(u64 *)(p + 10) = 11; memcpy(elf + 0x2f0, "/tmp/none1", 11); written("/tmp/e4", elf, n); end_of("one whose loader isn't there", ran("/tmp/e4"));
	  memcpy(elf + 0x2f0, "/tmp/e3\0\0\0", 11); *(u64 *)(p + 8) = 8; written("/tmp/e5", elf, n); end_of("  is there", ran("/tmp/e5")); }
	small(1); written("/tmp/fall", elf, n); end_of("one that falls", ran("/tmp/fall"));
	/* what it leaves of itself */
	{ u64 lim[2] = { 1 << 24, 1 << 24 }; sys(setrlimit, 4, lim); sys(chdir, "/tmp"); f = say("/proc/sys/kernel/core_pattern", "/tmp/core.%e.%s"); end_of("  with leave to write its memory", ran("/tmp/fall")); tell("  the file: pattern set, its kind, its parts, a note of its name", f, ({ i64 r = read_all("/tmp/core.x.11"); r > 0 ? 1 : (r = read_all("/tmp/core.fall.11"), L(r > 0)); }), L(same(text, "\177ELF", 4)), *(u16 *)(text + 16), ({ i64 c = 0; u64 i; for (i = 0; i < 8000; i++) c += same(text + i, "fall", 5); L(c > 0); }));
	  say("/proc/sys/kernel/core_pattern", "|/none %p"); end_of("  through a program that isn't there", ran("/tmp/fall")); say("/proc/sys/kernel/core_pattern", "core"); say("/proc/sys/kernel/core_uses_pid", "0"); lim[0] = 0; sys(setrlimit, 4, lim); end_of("  no leave", ran("/tmp/fall")); }
	{ static char big_[200000]; static char *av[] = { "x", big_, 0 }; i64 p; memset(big_, 'a', sizeof big_ - 1); p = child(({ void c(void) { sys(chmod, "/tmp/small", 0755); done(-sys(execve, "/tmp/small", av, 0)); } c; })); end_of("one word too long", state(p, 0));
	  big_[100000] = 0; p = child(({ void c(void) { done(-sys(execve, "/tmp/small", av, 0)); } c; })); end_of("  one of 100000", state(p, 0)); p = child(({ void c(void) { done(-sys(execve, "/tmp/small", 16, 0)); } c; })); end_of("  words at no address", state(p, 0)); }
	f = file("/tmp/small", WRONLY); end_of("one that is being written", ran("/tmp/small")); shut(f);
	/* set to another user */
	sys(chown, "/tmp/small", 1000, 1000); sys(chmod, "/tmp/small", 06755); end_of("one that changes the user", ran("/tmp/small"));
	f = child(({ void c(void) { sys(prctl, 38, 1, 0, 0, 0); begins(); } c; })); end_of("  who may gain nothing", state(f, 0));
	/* an exec by a thread that isn't the first: the others end */
	f = child(({ void c(void) { static struct thread a; start_thread(&a, ({ i64 z(i64 x) { char *av[] = { "x", 0 }; return sys(execve, "/tmp/small", av, av + 1) + x; } z; }), 0); for (;;) sys(pause); } c; })); end_of("begun by a second thread", state(f, 0));
	f = sys(vfork); if (!f) { char *av[] = { "x", 0 }; sys(execve, "/tmp/small", av, av + 1); sys(exit_group, 9); } end_of("after a vfork", state(f, 0));
	tell("what the first program is called, its words", ({ i64 r = read_all("/proc/1/comm"); r; }), read_all("/proc/1/cmdline"));
}
