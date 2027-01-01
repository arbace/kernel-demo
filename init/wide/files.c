/* Descriptors, vectors of buffers, names, pipes, directories: fs/fcntl, fs/file, fs/read_write, fs/open, fs/namei, fs/pipe, fs/splice, fs/readdir, fs/select. */
#include "abi.h"

struct vec { void *p; u64 n; };
static u8 buf[16384];
static struct thread th[4];
static const char t_text[] = "0123456789abcdefghijklmnopqrstuvwxyz";
static i64 fresh(const char *p, i64 n) { i64 f = file(p, RDWR | CREAT | TRUNC); while (n > 0) { sys(write, f, t_text, n < 36 ? n : 36); n -= 36; } sys(lseek, f, 0, 0); return f; }

void descriptors(void)
{
	i64 f = fresh("/tmp/fd", 36), g, k, n, p;
	i32 fds[2], who[2] = { 0, 0 };
	u64 lim[2] = { 700, 1024 };
	struct { i16 type, whence; i64 start, len; i32 pid; } lk = { 1, 0, 0, 10, 0 };
	tell("a duplicate from 20 on, one that closes at an exec, its flag", g = sys(fcntl, f, 0, 20), k = sys(fcntl, f, 1030, 20), sys(fcntl, k, 1));
	tell("refused: from beyond the limit, from less than none", sys(fcntl, f, 0, 5000), sys(fcntl, f, 0, -1));
	tell("dup3: onto 30, onto itself, with a flag that isn't, of none", sys(dup3, f, 30, 02000000), sys(dup3, f, f, 0), sys(dup3, f, 31, 1), sys(dup3, 29, 31, 0));
	tell("dup2 onto one that is open, onto itself", sys(dup2, f, 30), sys(dup2, f, f));
	tell("flags: told, to append without waiting, told", sys(fcntl, f, 3) & 06003, sys(fcntl, f, 4, APPEND | NONBLOCK), sys(fcntl, f, 3) & 06003);
	tell("a flag its file lacks", sys(fcntl, f, 4, 040000));
	tell("the limit made 1024", sys(setrlimit, 7, (lim[0] = 1024, lim)));
	tell("one far up: the table grows", sys(fcntl, f, 0, 900), sys(dup2, f, 1000));
	p = child(({ void c(void) { done(sys(fcntl, 1000, 1) == 0 ? 7 : 8); } c; }));
	end_of("  a child has it", state(p, 0));
	tell("closed from 20 to 1005, none of them left", sys(close_range, 20, 1005, 0), sys(fcntl, 30, 1), sys(fcntl, 1000, 1));
	tell("marked to close at an exec, in a table of its own", sys(close_range, f, f, 6), sys(fcntl, f, 1), sys(close_range, 9, 3, 0), sys(close_range, 9, 10, 8));
	tell("locks: set, told, of a kind that isn't, gone", sys(fcntl, f, 6, &lk), (lk.type = 1, sys(fcntl, f, 5, &lk)), (lk.type = 9, sys(fcntl, f, 6, &lk)), (lk.type = 2, sys(fcntl, f, 6, &lk)));
	{
	  lk.type = 1; lk.pid = 0; sys(fcntl, f, 37, &lk);                          /* held by the description */
	  p = child(({ void c(void) { struct { i16 t, w; i64 s, l; i32 p; } o = { 1, 0, 5, 1, 0 }; i64 h = file("/tmp/fd", RDWR); done(-sys(fcntl, h, 37, &o)); } c; }));
	  end_of("  the description's lock, asked by another", state(p, 0)); }
	/* signals for a descriptor that is ready */
	on(IO, comes, SIGINFO); on(USR1, comes, SIGINFO);
	tell("a pipe", sys(pipe2, fds, 0));
	tell("its owner: told, set, told; a process that isn't", sys(fcntl, fds[0], 9), sys(fcntl, fds[0], 8, sys(getpid)), L(sys(fcntl, fds[0], 9) == sys(getpid)), sys(fcntl, fds[0], 8, 99999));
	came = 0; k = sys(fcntl, fds[0], 4, 020000); sys(write, fds[1], "x", 1);
	tell("told by a signal: set, written, came, which", k, L(UNTIL(came, 1000)), came_sig);
	came = 0; k = sys(fcntl, fds[0], 10, USR1); sys(write, fds[1], "x", 1);
	tell("by one of its choice: set, told, came, which, its code", k, sys(fcntl, fds[0], 11), L(UNTIL(came, 1000)), came_sig, came_code);
	who[0] = 0; who[1] = sys(gettid);
	came = 0; k = sys(fcntl, fds[0], 15, who); who[1] = 0; n = sys(fcntl, fds[0], 16, who); sys(write, fds[1], "x", 1);
	tell("to one thread: set, told, it, came", k, n, L(who[0] == 0 && who[1] == sys(gettid)), L(UNTIL(came, 1000)));
	who[0] = 9; tell("  a kind of owner that isn't", sys(fcntl, fds[0], 15, who));
	tell("  who may be asked of it", sys(fcntl, fds[0], 17, buf), L(WORD(buf) == 0));
	tell("no more", sys(fcntl, fds[0], 4, 0));
	came = 0; sys(write, fds[1], "x", 1); nap(5); tell("  written, came", came);
	tell("a request that isn't; of no descriptor; of a place alone", sys(fcntl, f, 999), sys(fcntl, 77, 1), (g = file("/tmp/fd", PATH), sys(fcntl, g, 4, 0)));
	tell("the same file? the same table?", sys(kcmp, sys(getpid), sys(getpid), 0, fds[0], fds[0]), sys(kcmp, sys(getpid), 1, 0, fds[0], 0) != 0);
	tell("hints of a file's life: set, told, one that isn't", (((u64 *)buf)[0] = 2, sys(fcntl, f, 1036, buf)), (((u64 *)buf)[0] = 9, sys(fcntl, f, 1035, buf)), ((u64 *)buf)[0], (((u64 *)buf)[0] = 77, sys(fcntl, f, 1036, buf)));
}

void reading(void)
{
	i64 f = fresh("/tmp/rw", 36), g = file("/tmp/rw2", RDWR | CREAT | TRUNC), k, at;
	u8 a[4], b[8], c[40];
	struct vec v[3] = { { a, 4 }, { b, 8 }, { c, 40 } }, w[2] = { { "one", 3 }, { "three", 5 } }, bad[1] = { { a, ~0UL } };
	i32 q[2];
	tell("into three buffers, their first letters", sys(readv, f, v, 3), a[0], b[0], c[0]);
	tell("at 30: bytes; the place stays", sys(preadv, f, v, 3, 30, 0), sys(lseek, f, 0, 1));
	tell("refused: too long, too many, at less than none, an address", sys(readv, f, bad, 1), sys(readv, f, v, 2000), sys(preadv, f, v, 3, -5, 0), sys(readv, f, 16, 2));
	tell("many small ones", ({ struct vec m[20]; int i; for (i = 0; i < 20; i++) m[i].p = buf + i, m[i].n = 1; sys(lseek, f, 0, 0); sys(readv, f, m, 20); }), buf[19]);
	tell("written from two, at 10, at the end by flag", sys(writev, g, w, 2), sys(pwritev, g, w, 2, 10, 0), sys(pwritev2, g, w, 2, -1, 0, 16), sys(lseek, g, 0, 2));
	tell("read again by the place, a flag that isn't", (sys(lseek, g, 0, 0), sys(preadv2, g, v, 1, -1, 0, 0)), a[0], sys(preadv2, g, v, 1, -1, 0, 1 << 20));
	tell("without waiting", sys(preadv2, f, v, 1, 0, 0, 8));
	tell("pwrite, at less than none", sys(pwrite, g, "zz", 2, 3), sys(pwrite, g, "zz", 2, -1));
	tell("all or nothing: refused here", sys(pwritev2, g, w, 1, 0, 0, 64));
	tell("places: from the end, data, hole, beyond, a way that isn't", sys(lseek, f, -6, 2), sys(lseek, f, 0, 3), sys(lseek, f, 0, 4), sys(lseek, f, 99, 3), sys(lseek, f, 0, 9));
	tell("the place of a pipe, of a terminal, of /dev/zero, of /proc, of a directory", (sys(pipe2, q, 0), sys(lseek, q[0], 0, 0)), sys(lseek, 1, 5, 0), (k = file("/dev/zero", 0), sys(lseek, k, 5, 0)),
	     (at = file("/proc/version", 0), sys(lseek, at, 5, 0)), (shut(k), shut(at), k = file("/tmp", 0), sys(lseek, k, 0, 0)));
	shut(k);
	k = 4; tell("sendfile: from 4, all, the place after; into a pipe; from a pipe", sys(sendfile, g, f, &k, 100), k, sys(sendfile, q[1], f, 0, 0), (k = 0, sys(sendfile, q[1], f, &k, 5)), sys(sendfile, g, q[0], 0, 5));
	tell("  refused: onto itself to append, at less than none", ({ i64 h = file("/tmp/rw2", WRONLY | APPEND), r = sys(sendfile, h, f, 0, 5); shut(h); r; }), (k = -5, sys(sendfile, g, f, &k, 5)));
	tell("written where it can only be read, and the other way", ({ i64 h = file("/tmp/rw", RDONLY), r = sys(write, h, a, 1); shut(h); r; }), ({ i64 h = file("/tmp/rw", WRONLY), r = sys(read, h, a, 1); shut(h); r; }));
	tell("a directory read", ({ i64 h = file("/tmp", RDONLY), r = sys(read, h, a, 1); shut(h); r; }));
	/* longer than a file may be */
	{ u64 lim[2] = { 100, 100 }; on(XFSZ, comes, SIGINFO); came = 0; sys(setrlimit, 1, lim); sys(ftruncate, g, 0);
	  tell("no file longer than 100: written at 90, at 100, came; made longer", sys(pwrite, g, buf, 50, 90), sys(pwrite, g, buf, 50, 100), came, sys(ftruncate, g, 200)); }
	tell("a copy within the kernel, over itself", ({ i64 x = 0, y = 10; sys(copy_file_range, f, &x, f, &y, 20, 0); }));
	tell("what of a file is in memory", ({ u64 r[2] = { 0, 0 }, c5[5] = { 0 }; i64 e = sys(cachestat, f, r, c5, 0); e ? e : (i64)c5[0]; }));
}

static i64 how2(const char *p, u64 flags, u64 mode, u64 resolve) { u64 h[3] = { flags, mode, resolve }; i64 f = sys(openat2, -100, p, h, 24); return ok(shut(f)); }
void opening(void)
{
	i64 f = fresh("/tmp/o", 36), d, k;
	u64 st[20], big_[4] = { 0, 0, 0, 1 };
	sys(mkdir, "/tmp/dir", 0755); sys(mkdir, "/tmp/dir/in", 0755); sys(symlink, "in", "/tmp/dir/link"); sys(symlink, "/tmp/o", "/tmp/dir/far"); sys(symlink, "loop", "/tmp/dir/loop");
	d = file("/tmp/dir", DIRECTORY);
	tell("openat2: plainly; no links; beneath; as the root; not across a mount", how2("/tmp/o", 0, 0, 0), how2("/tmp/dir/link", 0, 0, 4), how2("/tmp/o", 0, 0, 8), how2("/tmp/o", 0, 0, 16), how2("/tmp/o", 0, 0, 1));
	tell("  refused: a flag, a mode without a new file, a longer question, a short one", how2("/tmp/o", 1UL << 40, 0, 0), how2("/tmp/o", 0, 0644, 0), sys(openat2, -100, "/tmp/o", big_, 32), sys(openat2, -100, "/tmp/o", big_, 8));
	{ u64 h[3] = { 0, 0, 8 }; tell("  from a directory: in it, by a link in it, out of it, by .., a loop", ok(shut(sys(openat2, d, "in", h, 24))), ok(shut(sys(openat2, d, "link", h, 24))), ok(shut(sys(openat2, d, "far", h, 24))), ok(shut(sys(openat2, d, "../o", h, 24))), ok(shut(sys(openat2, d, "loop", h, 24)))); }
	{ u64 h[3] = { 0, 0, 2 }; tell("  no links of /proc's kind", ok(shut(sys(openat2, -100, "/proc/self/exe", h, 24)))); h[2] = 32; tell("  only what is at hand", ok(shut(sys(openat2, d, "in", h, 24)))); }
	tell("creat; without a name, given one, again", ok(k = sys(creat, "/tmp/made", 0600)), (shut(k), ok(k = file("/tmp", RDWR | 020200000))), sys(linkat, k, "", -100, "/tmp/named", 0x1000), sys(linkat, k, "", -100, "/tmp/named", 0x1000));
	sys(write, k, "abc", 3); shut(k);
	tell("cut by name: to 2, of a directory, of none, to less than none", sys(truncate, "/tmp/named", 2), sys(truncate, "/tmp/dir", 0), sys(truncate, "/tmp/none", 0), sys(truncate, "/tmp/named", -1));
	tell("the place reserved: 20000, size; kept in size; a hole; beyond; ways that aren't", sys(fallocate, f, 0, 0, 20000), (sys(fstat, f, st), st[6]), sys(fallocate, f, 1, 0, 50000), sys(fallocate, f, 3, 4096, 4096), sys(fallocate, f, 0, 0, 0), sys(fallocate, f, 16, 0, 4096), sys(fallocate, f, 2, 0, 4096));
	tell("  of a pipe, of a directory", ({ i32 q[2]; sys(pipe2, q, 0); sys(fallocate, q[1], 0, 0, 10); }), sys(fallocate, d, 0, 0, 10));
	tell("the mode: by descriptor, by place, of a link itself, a flag that isn't", sys(fchmod, f, 0600), sys(fchmodat, d, "in", 0700), sys(fchmodat2, d, "link", 0777, 0x100), sys(fchmodat2, d, "in", 0700, 1));
	tell("  read again", (sys(fstat, f, st), (i64)(u32)st[3]), (sys(newfstatat, d, "in", st, 0), (i64)(u32)st[3]));
	tell("the owner: by place, of a link itself, told", sys(fchownat, d, "in", 5, 6, 0), sys(lchown, "/tmp/dir/link", 7, 8), (sys(lstat, "/tmp/dir/link", st), (i64)(st[3] >> 32)), (i64)(u32)st[4], sys(fchown, f, -1, -1));
	tell("may it: read, run, by the real user, of a link, a way that isn't", sys(faccessat2, -100, "/tmp/o", 4, 0), sys(faccessat2, -100, "/tmp/o", 1, 0), sys(faccessat2, -100, "/tmp/o", 2, 0x200), sys(faccessat2, d, "link", 4, 0x100), sys(faccessat2, d, "in", 8, 0));
	tell("nodes: a pipe, a file, a directory refused, the numbers 1 3", sys(mknodat, d, "fifo", 010600, 0), sys(mknodat, d, "plain", 0100600, 0), sys(mknodat, d, "no", 040700, 0), sys(mknodat, d, "null", 020600, 0x103));
	tell("  the device: written, read", ({ i64 h = file("/tmp/dir/null", RDWR), r = sys(write, h, buf, 9); shut(h); r; }), read_all("/tmp/dir/null"));
	tell("names: linked by its place, through a link, moved, exchanged, not over another", sys(linkat, d, "plain", d, "second", 0), sys(linkat, d, "far", d, "through", 0x400), sys(renameat, d, "second", d, "third"), sys(renameat2, d, "third", d, "in", 2), sys(renameat2, d, "in", d, "plain", 1));
	tell("  exchanged back; a directory into itself; over a full one", sys(renameat2, d, "third", d, "in", 2), sys(rename, "/tmp/dir", "/tmp/dir/in/x"), ({ sys(mkdir, "/tmp/e", 0755); sys(rename, "/tmp/e", "/tmp/dir"); }));
	tell("taken away: a file as a directory, a directory, a directory as a file", sys(unlinkat, d, "third", 0x200), sys(unlinkat, d, "in", 0x200), sys(unlinkat, -100, "/tmp/dir", 0));
	tell("by handle: length and kind told", ({ struct { u32 n; i32 t; u8 h[128]; } h = { 0, 0, { 0 } }; i32 m; i64 r = sys(name_to_handle_at, -100, "/disk", &h, &m, 0); r; }));
	{ static struct { u32 n; i32 t; u8 h[128]; } h; i32 m; i64 r, x; shut(fresh("/disk/handle", 5)); h.n = 128; r = sys(name_to_handle_at, -100, "/disk/handle", &h, &m, 0); x = file("/disk", DIRECTORY);
	  tell("  of a file on the disk: made, opened, read, spoilt", r, ok(k = sys(open_by_handle_at, x, &h, RDONLY)), sys(read, k, buf, 9), (shut(k), h.t = 77, sys(open_by_handle_at, x, &h, RDONLY))); shut(x);
	  h.n = 128; x = file("/tmp", DIRECTORY); r = sys(name_to_handle_at, -100, "/tmp/o", &h, &m, 0); tell("  of one in memory: made, opened", r, ok(shut(sys(open_by_handle_at, x, &h, RDONLY)))); shut(x); sys(unlink, "/disk/handle"); }
	{ static char deep[5000]; int i; for (i = 0; i < 4999; i++) deep[i] = i % 2 ? '/' : '.'; tell("a name too long, a part too long, none", ok(file(deep, 0)), (memset(deep, 'a', 300), deep[300] = 0, sys(chdir, "/tmp"), ok(file(deep, 0))), ok(file("", 0))); }
	tell("a descriptor for a directory: chdir, where", sys(fchdir, d), sys(getcwd, buf, 100), sys(getcwd, buf, 3));
	k = child(({ void c(void) { i64 r = sys(chroot, "/tmp/dir"), x; sys(chdir, "/"); x = file("/plain", 0); sys(chdir, "../../.."); s("another root: "); num(r); put(' '); num(ok(x)); put(' '); num(sys(getcwd, buf, 100)); put(' '); num(ok(file("/tmp/o", 0))); end(); } c; }));
	state(k, 0);
	k = child(({ void c(void) { sys(setresuid, 1000, 1000, 1000); tell("as another user: read what is not his, make a file, change a mode, a root, a link by descriptor", ok(file("/tmp/o", 0)), ok(file("/tmp/mine", CREAT | RDWR)), sys(chmod, "/tmp/o", 0777), sys(chroot, "/"), sys(linkat, -100, "/tmp/o", -100, "/tmp/stolen", 0)); tell("  take away another's from /tmp", sys(unlink, "/tmp/o")); } c; }));
	state(k, 0);
}

static i32 q[2];
static i64 fills(i64 x) { return sys(write, q[1], buf, x); }
static i64 drains(i64 x) { return sys(read, q[0], buf + 8192, x); }
static i64 opens(i64 how_) { i64 f = file("/tmp/fifo", how_), n; if (how_ == WRONLY) n = sys(write, f, "through", 7); else n = sys(read, f, buf, 99); shut(f); return n; }
void piping(void)
{
	i64 k, f, z = 0, n = 0;
	struct { i32 fd; u16 want, got; } p[2];
	sys(pipe2, q, 0);
	tell("a pipe's room: told, made 4096, told, made 300000, refused at 2 GiB more", sys(fcntl, q[0], 1032), sys(fcntl, q[1], 1031, 1), sys(fcntl, q[1], 1032), sys(fcntl, q[1], 1031, 300000), sys(fcntl, q[1], 1031, 1L << 31));
	sys(fcntl, q[1], 1031, 4096);
	start_thread(&th[0], fills, 12000); while (n < 12000) { k = sys(read, q[0], buf + 12000, 1000); if (k <= 0) break; n += k; }
	tell("12000 bytes through 4096: over, written, read", gone(&th[0]), th[0].result, n);
	start_thread(&th[0], drains, 100); nap(10); k = sys(write, q[1], "late", 4); tell("a reader that waits: written, over, read", k, gone(&th[0]), th[0].result);
	sys(write, q[1], buf, 4000); tell("made smaller than what it holds", (sys(fcntl, q[1], 1031, 16384), sys(write, q[1], buf, 9000)), sys(fcntl, q[1], 1031, 4096)); sys(ioctl, q[0], 0x541b, &z); tell("  it holds", (i64)(i32)z);
	while (z > 0) z -= sys(read, q[0], buf, 16384);
	tell("as packets: 3, 5; read by 100, by 2, the rest is lost", (sys(fcntl, q[1], 4, DIRECT), sys(write, q[1], "abc", 3)), sys(write, q[1], "defgh", 5), sys(read, q[0], buf, 100), sys(read, q[0], buf, 2)); sys(fcntl, q[1], 4, 0);
	p[0].fd = q[0]; p[0].want = 1; p[1].fd = q[1]; p[1].want = 4; tell("asked: files ready, each's state; closed by the writer", sys(poll, p, 2, 0), p[0].got, p[1].got, (sys(close, q[1]), sys(poll, p, 1, 0)), p[0].got, sys(read, q[0], buf, 9)); shut(q[0]);
	on(PIPE, comes, SIGINFO); came = 0; sys(pipe2, q, 0); shut(q[0]); tell("nobody reads: written, came", sys(write, q[1], buf, 1), came); shut(q[1]);
	tell("a flag that isn't; an address that isn't", sys(pipe2, q, 1), sys(pipe2, 16, 0));
	/* by name */
	sys(mknod, "/tmp/fifo", 010600, 0);
	tell("one with a name: to write without a reader, to read without waiting, both", ok(shut(file("/tmp/fifo", WRONLY | NONBLOCK))), ok(shut(file("/tmp/fifo", RDONLY | NONBLOCK))), ok(shut(file("/tmp/fifo", RDWR))));
	start_thread(&th[0], opens, RDONLY); nap(10); k = opens(WRONLY); tell("  the reader waits: written, over, read", k, gone(&th[0]), th[0].result);
	start_thread(&th[0], opens, WRONLY); nap(10); k = opens(RDONLY); tell("  the writer waits: read, over, written", k, gone(&th[0]), th[0].result);
	/* without copies */
	f = fresh("/tmp/sp", 9000); sys(pipe2, q, 0);
	tell("spliced: of a file, tee refused onto itself, to a file, back", sys(splice, f, 0, q[1], 0, 5000, 0), sys(tee, q[0], q[1], 10, 0), (z = 0, k = file("/tmp/sp2", RDWR | CREAT | TRUNC), sys(splice, q[0], 0, k, &z, 5000, 0)), z);
	tell("  refused: a place for a pipe, a flag, to append, no pipe", sys(splice, q[0], &z, k, 0, 1, 0), sys(splice, q[0], 0, k, 0, 1, 64), ({ i64 h = file("/tmp/sp2", WRONLY | APPEND), r; sys(write, q[1], "x", 1); r = sys(splice, q[0], 0, h, 0, 1, 0); shut(h); r; }), sys(splice, f, 0, k, 0, 1, 0));
	sys(read, q[0], buf, 1);
	tell("  into /dev/null, from /dev/zero", (sys(splice, f, 0, q[1], 0, 3000, 0), z = file("/dev/null", WRONLY), sys(splice, q[0], 0, z, 0, 3000, 0)), (shut(z), z = file("/dev/zero", RDONLY), sys(splice, z, 0, q[1], 0, 3000, 0)));
	shut(z); sys(read, q[0], buf, 3000);
	{ u8 *m = map(8192, 3); struct { void *p; u64 n; } v = { m, 4096 }; m[0] = 'g'; tell("  a page given away, moved into a file, its letter", sys(vmsplice, q[1], &v, 1, 8), (z = 8192, sys(splice, q[0], 0, k, &z, 4096, 1)), (sys(pread, k, buf, 1, 8192), buf[0])); }
	shut(k); k = file("/disk/sp", RDWR | CREAT | TRUNC); tell("  to a file on the disk past the cache, from it", (z = 0, sys(splice, f, &z, q[1], 0, 4096, 0)), sys(splice, q[0], 0, k, 0, 4096, 0), sys(fsync, k), ({ i64 h = file("/disk/sp", RDONLY | DIRECT), r = h < 0 ? h : sys(splice, h, 0, q[1], 0, 4096, 0); shut(h); r; }));
	shut(k); sys(unlink, "/disk/sp"); shut(q[0]); shut(q[1]); shut(f);
	tell("the most room for all: told, set, too little", L(read_all("/proc/sys/fs/pipe-max-size") > 0), say("/proc/sys/fs/pipe-max-size", "65536"), say("/proc/sys/fs/pipe-max-size", "0"), L(read_all("/proc/sys/fs/pipe-max-size") > 0 && same(text, "65536\n", 6))); say("/proc/sys/fs/pipe-max-size", "1048576");
	tell("what a pipe is called", ({ i64 r; sys(pipe2, q, 0); r = ({ static char nm_[16] = "fd/"; number_in(nm_ + 3, q[0]); sys(readlink, of(sys(getpid), nm_), buf, 99); }); r > 5 && same(buf, "pipe:", 5); }));
}

static i64 wakes(i64 x) { nap(20); return sys(write, q[1], "w", x); }
static i64 naps_(i64 x) { nap(20); return sys(kill, x, USR1); }
void lists(void)
{
	i64 d, n, k, names, f;
	static char nm[] = "/tmp/many/a00";
	u64 in[16] = { 0 }, out[16] = { 0 };
	ts_t t;
	i64 tv[2];
	struct { u64 m, n; } sm = { 0, 0 };
	struct { void *m; u64 n; } arg;
	sys(mkdir, "/tmp/many", 0755); for (k = 0; k < 60; k++) { nm[11] = '0' + k / 10; nm[12] = '0' + k % 10; shut(file(nm, CREAT | RDWR)); }
	d = file("/tmp/many", DIRECTORY); for (names = 0; (n = sys(getdents64, d, buf, 300)) > 0; ) for (k = 0; k < n; k += *(u16 *)(buf + k + 16)) names++;
	tell("60 files, by 300 bytes at a time: names, the end", names, n); sys(lseek, d, 0, 0);
	for (names = 0; (n = sys(getdents, d, buf, 1000)) > 0; ) for (k = 0; k < n; k += *(u16 *)(buf + k + 16)) names++;
	tell("  in the old way: names, the end", names, n); sys(lseek, d, 0, 0);
	tell("  no room for one, an address, no directory", sys(getdents64, d, buf, 10), sys(getdents, d, buf, 10), sys(getdents64, d, 16, 1000), sys(getdents64, 1, buf, 1000)); shut(d);
	d = file("/disk", DIRECTORY); for (names = 0; (n = sys(getdents, d, buf, 1000)) > 0; ) for (k = 0; k < n; k += *(u16 *)(buf + k + 16)) names++; tell("  the disk's: the end", n, L(names > 2)); shut(d);
	sys(unlink, nm); d = file("/tmp/many", DIRECTORY); sys(rmdir, "/tmp/many"); shut(d);
	d = file("/tmp/dir", DIRECTORY); sys(mkdir, "/tmp/gone", 0755); f = file("/tmp/gone", DIRECTORY); sys(rmdir, "/tmp/gone"); tell("  of one that is gone", sys(getdents64, f, buf, 1000)); shut(f); shut(d);
	/* waiting for one of many */
	sys(pipe2, q, 0); t = ms(5); in[0] = 1UL << q[0]; out[0] = 1UL << q[1];
	tell("select: nothing to read in 5 ms; what can be written, its bit", (tv[0] = 0, tv[1] = 5000, sys(select, 20, in, 0, 0, tv)), sys(select, 20, 0, out, 0, 0), L(out[0] == 1UL << q[1]));
	in[0] = 1UL << q[0]; start_thread(&th[0], wakes, 1); tell("  waits until it is written, its bit", sys(select, 20, in, 0, 0, 0), L(in[0] == 1UL << q[0]), gone(&th[0]));
	tell("  a descriptor that isn't; none at all; less than none; a time that isn't", (in[0] = 1UL << 60, sys(select, 64, in, 0, 0, 0)), (tv[1] = 1000, sys(select, 0, 0, 0, 0, tv)), sys(select, -1, 0, 0, 0, tv), (tv[1] = -1, sys(select, 0, 0, 0, 0, tv)));
	{ u64 lim[2] = { 1024, 1024 }; sys(setrlimit, 7, lim); sys(dup2, q[0], 1000); in[0] = 0; in[15] = 1UL << 40; tell("  one far up", sys(select, 1001, in, 0, 0, 0), L(in[15] == 1UL << 40)); shut(1000); in[15] = 0; }
	arg.m = &sm; arg.n = 8; on(USR1, comes, SIGINFO); came = 0; mask(0, BIT(USR1)); me(USR1); sys(read, q[0], buf, 1); in[0] = 1UL << q[0]; t = ms(3000);
	tell("pselect6: a signal let in for its time, came, held again", sys(pselect6, 20, in, 0, 0, &t, &arg), came, (me(USR1), nap(2), came)); mask(1, BIT(USR1));
	{ struct { i32 fd; u16 want, got; } p[3] = { { q[0], 1, 0 }, { -1, 1, 7 }, { 55, 1, 0 } }; tell("poll: of a file, of none, of one that isn't", sys(poll, p, 3, 0), p[0].got, p[1].got, p[2].got);
	  came = 0; start_thread(&th[0], naps_, sys(getpid)); tell("  cut short by a signal", sys(poll, p, 1, 5000), came, gone(&th[0])); on(CONT, 0, 0);
	  k = child(({ void c(void) { struct { i32 fd; u16 a, b; } z = { q[0], 1, 0 }; done(sys(poll, &z, 1, 60)); } c; })); nap(15); sys(kill, k, STOP); state(k, 2); sys(kill, k, CONT); end_of("  stopped in it and going on by itself", state(k, 0));
	  t = ms(2); tell("  ppoll: nothing, too many", sys(ppoll, p, 1, &t, 0, 8), sys(ppoll, p, 100000, &t, 0, 8)); }
}
