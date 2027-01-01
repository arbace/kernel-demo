/* ko.c: a program of two parts for the boot `ko` (bin/boot-ko, init/init-ko.sh; our own writing): what the modules ext2, mbcache and virtio_blk do while a disk is mounted by them, each result alone a
 * number or a fixed function of what goes in, as units.c's header says, so that the transcript judges it. `ko files DIR` works in DIR, an ext2 of blocks of 1 KiB, and leaves it as it was; `ko disk DEVICE`
 * reads and writes the device under no mount and puts back what stood there. */
#include "units.c"

static u8 al[262144] __attribute__((aligned(4096)));                                                                      /* what goes past the cache lies on a page's start */
static u64 st[18], fs[16];
static i64 free_(void) { zero(fs, sizeof fs); return sys(NR_statfs, ".", fs) < 0 ? -1 : (i64)fs[3]; }                       /* free blocks */
static i64 nodes(void) { return sys(NR_statfs, ".", fs) < 0 ? -1 : (i64)fs[6]; }
static i64 blocks_(i64 f) { sys(NR_fstat, f, st); return st[8]; }                                                        /* in sectors */
static u32 mix(const u8 *b, u64 n) { u32 h = 2166136261u; while (n--) h = (h ^ *b++) * 16777619u; return h; }
static i64 setx(const char *f, const char *k, const void *v, u64 n, int how) { return sys(188, f, k, v, n, how); }
static i64 getx(const char *f, const char *k, u64 n) { return sys(191, f, k, big, n); }
static void made(const char *f) { sys(NR_close, open(f, WRONLY | CREAT, 0644)); }

static void files_(void)
{
	static const u32 at[] = { 0, 11, 12, 267, 268, 1000, 65803, 65804, 70000 };                  /* blocks: the direct ones, the first of each of the three trees */
	i64 f, g, free0 = free_(), nodes0 = nodes(), v, i, n; u32 k; char nm[8] = "n000"; u8 *p;
	put("the file system:"); r("type", fs[0]); r("block", fs[1]); r("blocks", fs[2]); r("free", free0); r("nodes", fs[5]); r("free", nodes0); r("longest name", fs[8]); nl();
	put("a file with holes:"); f = open("holes", RDWR | CREAT, 0600);
	for (k = 0; k < sizeof at / sizeof *at; k++) { fill(big, 1024, k); v = sys(NR_pwrite, f, big, 1024, (i64)at[k] * 1024); sys(74, f); if (v != 1024) r("write", v); each(at[k], blocks_(f)); }
	r("taken", free0 - free_()); nl(); put("read again:");
	sys(221, f, 0, 0, 4);
	for (k = 0; k < sizeof at / sizeof *at; k++) { zero(big, 1024); r("", sys(NR_pread, f, big, 1024, (i64)at[k] * 1024)); pnum(mix(big, 1024)); }
	r("a hole", sys(NR_pread, f, big, 4096, 500 * 1024)); r("its sum", mix(big, 4096)); r("past the end", sys(NR_pread, f, big, 10, 70001 * 1024)); r("the next data", sys(NR_lseek, f, 13 * 1024, 3)); r("the next hole", sys(NR_lseek, f, 0, 4));
	nl(); put("cut:");
	for (k = 8; k > 0; k -= 2) { r("", sys(NR_ftruncate, f, (i64)at[k] * 1024 - 1)); each(at[k], blocks_(f)); }
	r("made longer", sys(NR_ftruncate, f, 100000)); r("size", (sys(NR_fstat, f, st), st[6])); r("too long", sys(NR_ftruncate, f, 1L << 45)); r("reserved", sys(285, f, 0, 0, 65536)); r("a hole made", sys(285, f, 3, 0, 1024));
	sys(NR_close, f); r("away", sys(NR_unlink, "holes")); r("back", free_() - free0); nl();
	put("without the cache:"); f = open("direct", RDWR | CREAT | 040000, 0600); r("open", f < 0 ? f : 0); fill(al, 65536, 5); v = mix(al, 65536); r("write", sys(NR_pwrite, f, al, 65536, 4096)); zero(al, 65536); r("read", sys(NR_pread, f, al, 65536, 4096)); yes("the same", mix(al, 65536) == (u32)v);
	r("not a block's", sys(NR_pwrite, f, al + 1, 511, 0)); r("sectors", blocks_(f)); sys(NR_close, f); sys(NR_unlink, "direct"); nl();
	put("mapped:"); f = open("map", RDWR | CREAT, 0600); sys(NR_ftruncate, f, 20000); p = map(f, 20000, 1); fill(p, 20000, 7); v = mix(p, 20000); r("sync", sys(NR_msync, p, 20000, 4)); sys(NR_munmap, p, 20000); sys(221, f, 0, 0, 4); r("read", sys(NR_pread, f, big, 20000, 0)); yes("the same", mix(big, 20000) == (u32)v);
	r("sectors", blocks_(f)); sys(NR_close, f); sys(NR_unlink, "map"); nl();
	/* a value that several files have stands once on the disk: mbcache finds the block */
	put("the same words of three files:"); made("a"); made("b"); made("c"); fill(big + 4096, 600, 11); n = free_();
	r("set", setx("a", "user.words", big + 4096, 600, 0)); each(1, n - free_()); r("set", setx("b", "user.words", big + 4096, 600, 0)); each(2, n - free_()); r("set", setx("c", "user.words", big + 4096, 600, 0)); each(3, n - free_());
	big[4096] ^= 1; r("another in b", setx("b", "user.words", big + 4096, 600, 2)); each(4, n - free_()); big[4096] ^= 1; r("the first again", setx("b", "user.words", big + 4096, 600, 2)); each(5, n - free_());
	r("get", getx("c", "user.words", 1000)); r("its sum", mix(big, 600)); r("away", sys(197, "c", "user.words")); each(6, n - free_()); r("away", sys(197, "a", "user.words")); each(7, n - free_()); r("gone", getx("a", "user.words", 1000)); nl();
	put("other words:"); r("a second", setx("b", "user.more", "one", 3, 1)); r("made twice", setx("b", "user.more", "two", 3, 1)); r("changed", setx("b", "user.more", "three", 5, 2)); r("none to change", setx("b", "user.less", "x", 1, 2)); r("trusted", setx("b", "trusted.t", "tt", 2, 0)); r("security", setx("b", "security.s", "sss", 3, 0));
	r("list", v = sys(194, "b", big, 1000)); r("its sum", mix(big, v > 0 ? v : 0)); r("a small room", sys(194, "b", big, 5)); r("get", getx("b", "user.more", 100)); r("too small", getx("b", "user.more", 2)); r("length", getx("b", "user.more", 0)); r("too much", setx("b", "user.large", big + 8192, 1500, 0)); r("no such kind", setx("b", "other.x", "y", 1, 0)); nl();
	put("rights:"); { static const u8 acl[] = { 2, 0, 0, 0, 1, 0, 7, 0, 255, 255, 255, 255, 2, 0, 6, 0, 5, 0, 0, 0, 4, 0, 5, 0, 255, 255, 255, 255, 16, 0, 7, 0, 255, 255, 255, 255, 32, 0, 0, 0, 255, 255, 255, 255 };
		r("directory", sys(NR_mkdir, "d", 0755)); r("default", setx("d", "system.posix_acl_default", acl, sizeof acl, 0)); made("d/f"); r("the file's", v = getx("d/f", "system.posix_acl_access", 100)); hex("", big, v > 0 ? v : 0);
		sys(4, "d/f", st); r("mode", (u32)(st[3] & 07777)); r("chmod", sys(NR_chmod, "d/f", 0600)); r("then", v = getx("d/f", "system.posix_acl_access", 100)); hex("", big, v > 0 ? v : 0); r("bad", setx("d/f", "system.posix_acl_access", acl, 11, 0)); } nl();
	put("names:"); for (i = v = 0; i < 300; i++) { nm[1] = '0' + i / 100; nm[2] = '0' + i / 10 % 10; nm[3] = '0' + i % 10; f = open((copy(z, "d/", 2), copy((u8 *)z + 2, nm, 5), (char *)z), WRONLY | CREAT, 0644); v += f >= 0; sys(NR_close, f); }
	r("made", v); f = open("d", RDONLY, 0); for (n = v = i = 0; (n = sys(NR_getdents64, f, big, 1000)) > 0;) for (g = 0; g < n; g += *(u16 *)(big + g + 16)) { i++; v ^= mix(big + g + 19, length((char *)big + g + 19)); }
	r("seen", i); r("their sum", v); sys(NR_fstat, f, st); r("size", st[6]); sys(NR_close, f);
	r("full", sys(NR_rmdir, "d")); r("over another", sys(NR_rename, "d/n001", "d/n002")); r("gone", sys(NR_access, "d/n001", 0)); r("link", sys(NR_link, "d/n002", "e")); sys(4, "e", st); r("links", st[2]); r("directory over file", sys(NR_rename, "d", "e")); r("exchange", sys(316, -100, "d", -100, "e", 2));
	for (i = v = 0; i < 300; i++) { nm[1] = '0' + i / 100; nm[2] = '0' + i / 10 % 10; nm[3] = '0' + i % 10; v += sys(NR_unlink, (copy(z, "d/", 2), copy((u8 *)z + 2, nm, 5), (char *)z)) == 0; }
	r("away", v); r("and", sys(NR_unlink, "d/f")); r("empty", sys(NR_rmdir, "d")); sys(NR_unlink, "e"); nl();
	put("links:"); fill(big, 200, 3); for (i = 0; i < 200; i++) if (big[i] == '/' || !big[i]) big[i] = '_'; big[200] = 0; r("long", sys(NR_symlink, big, "l")); r("read", v = sys(NR_readlink, "l", big + 1000, 1000)); yes("the same", v == 200 && equal(big, big + 1000, 200)); sys(6, "l", st); r("sectors", st[8]);
	r("short", sys(NR_symlink, "a", "s")); r("read", sys(NR_readlink, "s", big, 100)); sys(6, "s", st); r("sectors", st[8]); r("a pipe", sys(NR_mknod, "p", 010600, 0)); r("without a name", (v = open(".", RDWR | 020200000, 0600)) < 0 ? v : 0); if (v >= 0) sys(NR_close, v); sys(NR_unlink, "l"); sys(NR_unlink, "s"); sys(NR_unlink, "p"); nl();
	put("marks:"); f = open("a", RDWR, 0); z[0] = 0; r("get", sys(NR_ioctl, f, 0x80086601, z)); r("", z[0]); z[0] = 0x20; r("append", sys(NR_ioctl, f, 0x40086602, z)); r("open", (v = open("a", WRONLY, 0)) < 0 ? v : 0); z[0] = 0x10; r("fixed", sys(NR_ioctl, f, 0x40086602, z)); r("away", sys(NR_unlink, "a")); z[0] = 0; r("none", sys(NR_ioctl, f, 0x40086602, z));
	z[0] = 77; r("version", sys(NR_ioctl, f, 0x40087602, z)); z[0] = 0; r("get", sys(NR_ioctl, f, 0x80087601, z)); r("", (u32)z[0]); z[0] = 16; r("window", sys(NR_ioctl, f, 0x40086606, z)); z[0] = 0; r("get", sys(NR_ioctl, f, 0x80086605, z)); r("", (u32)z[0]); r("no such", sys(NR_ioctl, f, 0x89f0, z)); sys(NR_close, f); nl();
	for (i = 'a'; i <= 'c'; i++) { nm[0] = i; nm[1] = 0; sys(NR_unlink, nm); }
	put("full:"); n = free_(); f = open("full", WRONLY | CREAT, 0600); for (v = 0; (i = sys(NR_write, f, big, 65536)) > 0;) v += i; r("written", v); r("then", i); r("free", free_()); sys(NR_close, f); sys(NR_unlink, "full"); r("back", free_() - n); nl();
	sys(NR_sync); put("at the end:"); r("blocks", free_() - free0); r("nodes", nodes() - nodes0); nl();
}

static void disk_(const char *dev)
{
	static const u32 at[] = { 2, 3, 1000, 20000, 32760 };                                    /* sectors */
	i64 f = open(dev, RDWR | 040000, 0), k, v; u64 range[2] = { 8 << 20, 65536 };
	put(dev); r(":", f < 0 ? f : 0); z[0] = 0; r("size", sys(NR_ioctl, f, 0x80081272, z)); r("", z[0]); z[0] = 0; r("sector", sys(NR_ioctl, f, 0x1268, z)); r("", (u32)z[0]); z[0] = z[1] = 0; r("shape", sys(NR_ioctl, f, 0x301, z)); hex("", (u8 *)z, 4);
	r("read only", (z[0] = 0, sys(NR_ioctl, f, 0x125e, z), (u32)z[0])); r("no such", sys(NR_ioctl, f, 0x5310, z)); nl();
	put("sectors:");
	for (k = 0; k < 5; k++) {
		r("read", sys(NR_pread, f, al + 131072, 4096, (i64)at[k] * 512)); fill(al, 4096, at[k]); v = mix(al, 4096); r("write", sys(NR_pwrite, f, al, 4096, (i64)at[k] * 512)); r("sync", sys(74, f));
		zero(al, 4096); sys(NR_pread, f, al, 4096, (i64)at[k] * 512); yes("the same", mix(al, 4096) == (u32)v); zero(al, 8192); sys(NR_pread, f, al, 8192, (i64)(at[k] - 1) * 512); yes("in its place", mix(al + 512, 4096) == (u32)v); sys(NR_pwrite, f, al + 131072, 4096, (i64)at[k] * 512);
	}
	nl(); put("a long one:"); r("read", sys(NR_pread, f, al + 131072, 131072, 8 << 20)); fill(al, 131072, 9); v = mix(al, 131072); r("write", sys(NR_pwrite, f, al, 131072, 8 << 20)); zero(al, 131072); r("read", sys(NR_pread, f, al, 131072, 8 << 20)); yes("the same", mix(al, 131072) == (u32)v);
	r("thrown away", sys(NR_ioctl, f, 0x1277, range)); r("zeros", sys(NR_ioctl, f, 0x127f, range)); r("read", sys(NR_pread, f, al, 65536, 8 << 20)); r("sum", mix(al, 65536)); r("back", sys(NR_pwrite, f, al + 131072, 131072, 8 << 20)); r("sync", sys(74, f)); r("past the end", sys(NR_pread, f, al, 4096, 1L << 40)); sys(NR_close, f); nl();
}

static void begin_ko(u64 *sp) __attribute__((used));
static void begin_ko(u64 *sp)
{
	char **args = (char **)(sp + 1);
	self = args[0]; isinit = 1; guard(); settle();
	if (sp[0] == 3 && same((u8 *)args[1], "files", 6)) { i64 e = sys(NR_chdir, args[2]); if (e) { r("ko: no directory", e); nl(); quit(2); } files_(); }
	else if (sp[0] == 3 && same((u8 *)args[1], "disk", 5)) disk_(args[2]);
	else quit(2);
	settle(); quit(0);
}
__asm__(".text\n.globl ko_start\nko_start:\tmovq %rsp, %rdi\n\tandq $-16, %rsp\n\tcall begin_ko\n");
