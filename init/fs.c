/* fs.c: what a filesystem does on a day's work, for the boot `fs` (bin/boot-fs, init/init-fs.sh; our own writing): `fs PART` works in the directory it stands in, an ext4. Each result is a
 * number or a sum that follows from what goes in, not from where the kernel puts a block; what it leaves behind init-fs.sh sums file by file. `day` parts leave their files, `open` holds a file
 * without a name until the power goes. Sizes come as numbers after the part's name. */
#include "units.c"

static u8 al[1048576] __attribute__((aligned(4096)));
static u64 st[18], sf[16], X;
static u32 mix(u32 h, const u8 *b, u64 n) { while (n--) h = (h ^ *b++) * 16777619u; return h; }
#define H0 2166136261u
static u64 rnd(void) { X ^= X << 13; X ^= X >> 7; X ^= X << 17; return X; }
static void pat(u8 *b, u64 n, u64 seed) { u64 k, v = seed * 0x9e3779b97f4a7c15u + 1; for (k = 0; k < n; k++) { if (!(k & 7)) { v ^= v << 13; v ^= v >> 7; v ^= v << 17; } b[k] = v >> (k & 7) * 8; } }
static i64 size_(i64 f) { return sys(NR_fstat, f, st) < 0 ? -1 : (i64)st[6]; }
static i64 free_(void) { zero(sf, sizeof sf); return sys(NR_statfs, ".", sf) < 0 ? -1 : (i64)sf[3]; }
static char *path(char *p, const char *dir, const char *stem, i64 n, i64 pad)     /* DIR/STEMnnnnn____ */
{
	char *q = p; i64 k;
	while (*dir) *q++ = *dir++;
	while (*stem) *q++ = *stem++;
	for (k = 10000; k; k /= 10) *q++ = '0' + n / k % 10;
	while (pad--) *q++ = 'a' + (n + pad) % 26;
	*q = 0; return p;
}
static char pa[512], pb[512];
static i64 make(const char *f, const void *b, i64 n) { i64 d = open(f, WRONLY | CREAT | 01000, 0644), k; if (d < 0) return d; k = n ? sys(NR_write, d, b, n) : 0; sys(NR_close, d); return k; }
static u32 whole(i64 f)                                                                    /* the whole file, by a megabyte */
{
	u32 h = H0; i64 at = 0, n;
	while ((n = sys(NR_pread, f, al, sizeof al, at)) > 0) { h = mix(h, al, n); at += n; }
	return n < 0 ? 0 : h;
}
static void look(const char *d)                                                          /* the names of a directory, whatever their order */
{
	i64 f = open(d, RDONLY | DIRECTORY, 0), n, g, c = 0; u32 v = 0;
	while ((n = sys(NR_getdents64, f, big, 32768)) > 0) for (g = 0; g < n; g += *(u16 *)(big + g + 16)) { c++; v ^= mix(H0, big + g + 18, 1 + length((char *)big + g + 19)); }
	r("names", c); r("their sum", v); if (n < 0) r("error", n); sys(NR_close, f);
}
static i64 setx(const char *f, const char *k, const void *v, u64 n, int how) { return sys(188, f, k, v, n, how); }
static i64 getx(const char *f, const char *k) { return sys(191, f, k, al, 65536); }
static i64 arg_[4], g_;

static void names(void)                                                                  /* a directory whose index has more than one level where blocks are small */
{
	i64 k, v, n = arg_[0], f;
	put("many names:"); r("mkdir", sys(NR_mkdir, "many", 0755)); r("mkdir", sys(NR_mkdir, "other", 0755));
	for (k = v = 0; k < n; k++) { f = open(path(pa, "many/", "n", k, 40 + k % 150), WRONLY | CREAT | EXCL, 0644); v += f >= 0; if (f >= 0) sys(NR_close, f); }
	r("made", v); look("many");
	for (k = v = 0; k < n; k += 7) v += open(path(pa, "many/", "n", k, 40 + k % 150), WRONLY | CREAT | EXCL, 0644) == -17;
	r("there already", v); r("not there", sys(NR_access, "many/n", 0));
	for (k = v = 0; k < n; k += 3) v += sys(NR_unlink, path(pa, "many/", "n", k, 40 + k % 150)) == 0;
	r("unlinked", v);
	for (k = 1, v = 0; k < n; k += 6) { path(pa, "many/", "n", k, 40 + k % 150); v += sys(NR_rename, pa, path(pb, "other/", "moved", k, 100)) == 0; }
	r("moved", v);
	for (k = 2, v = 0; k + 3 < n; k += 30) { path(pa, "many/", "n", k, 40 + k % 150); v += sys(NR_rename, pa, path(pb, "many/", "n", k + 3, 40 + (k + 3) % 150)) == 0; }
	r("put over another", v); look("many"); look("other");
	r("a directory moved", (sys(NR_mkdir, "many/d", 0700), sys(NR_mkdir, "many/d/e", 0700), sys(NR_rename, "many/d", "other/d"))); r("into itself", sys(NR_rename, "other/d", "other/d/e/f"));
	sys(4, "other/d", st); r("its links", st[2]); r("full", sys(NR_rmdir, "other/d")); r("exchanged", sys(316, -100, "many", -100, "other", 2)); r("whiteout", sys(316, -100, path(pa, "other/", "n", 4, 44), -100, "other/gone", 4));
	r("back", sys(316, -100, "many", -100, "other", 2)); r("not over", sys(316, -100, "many", -100, "other", 1)); look("many"); look("other"); nl();
}
static void links(void)
{
	static const u16 len[] = { 1, 59, 60, 61, 200, 1000, 4000 }; u64 k; i64 v, f;
	put("links:"); sys(NR_mkdir, "links", 0755); make("links/file", "one file with many names\n", 25);
	for (k = v = 0; k < 500; k++) v += sys(NR_link, "links/file", path(pa, "links/", "hard", k, 0)) == 0;
	sys(4, "links/file", st); r("hard", v); r("links", st[2]); r("of a directory", sys(NR_link, "links", "l2"));
	for (k = v = 0; k < 500; k += 2) v += sys(NR_unlink, path(pa, "links/", "hard", k, 0)) == 0;
	sys(4, "links/file", st); r("then", st[2]);
	for (k = 0; k < sizeof len / 2; k++) { pat(al, len[k], k); for (v = 0; v < len[k]; v++) al[v] = 'a' + al[v] % 26; al[len[k]] = 0; path(pa, "links/", "soft", k, 0); each(len[k], sys(NR_symlink, al, pa)); f = sys(NR_readlink, pa, big, 5000); r("", f > 0 ? mix(H0, big, f) : f); }
	r("followed", sys(NR_symlink, "file", "links/to")); r("", (f = open("links/to", RDONLY, 0)) < 0 ? f : size_(f)); sys(NR_close, f); r("round", sys(NR_symlink, "round", "links/round")); r("", open("links/round", RDONLY, 0));
	r("a pipe", sys(NR_mknod, "links/pipe", 010600, 0)); r("a device", sys(NR_mknod, "links/dev", 020600, 0x12345678)); sys(4, "links/dev", st); x("", st[5]); nl();
}
static void words(void)                                                                  /* extended attributes and rights */
{
	static const u16 len[] = { 0, 4, 60, 90, 200, 900, 3000, 4000, 16000, 60000 }; u64 k; i64 v, i; char nm[16] = "user.w0";
	static const u8 acl[] = { 2, 0, 0, 0, 1, 0, 7, 0, 255, 255, 255, 255, 2, 0, 6, 0, 5, 0, 0, 0, 2, 0, 4, 0, 6, 0, 0, 0, 4, 0, 5, 0, 255, 255, 255, 255, 8, 0, 6, 0, 9, 0, 0, 0, 16, 0, 7, 0, 255, 255, 255, 255, 32, 0, 0, 0, 255, 255, 255, 255 };
	put("words:"); sys(NR_mkdir, "words", 0755); make("words/a", "a", 1);
	for (k = 0; k < sizeof len / 2; k++) { nm[6] = '0' + k; pat(big, len[k], k); each(len[k], v = setx("words/a", nm, big, len[k], 1)); if (!v) { v = getx("words/a", nm); r("", v < 0 ? v : (i64)mix(H0, al, v)); } }
	r("list", v = sys(194, "words/a", al, 65536)); for (i = 0, k = 0; i < v; i += length((char *)al + i) + 1) k ^= mix(H0, al + i, length((char *)al + i)); r("", k); nl();
	put("the same words in many files:"); pat(big, 1500, 77);
	for (k = v = 0; k < 200; k++) { make(path(pa, "words/", "f", k, 0), &k, 1 + k % 5); v += setx(pa, "user.same", big, 1500, 0) == 0; v += setx(pa, "user.own", &k, 8, 0) == 0; v += setx(pa, "trusted.t", "t", 1, 0) == 0; }
	r("set", v); for (k = v = 0; k < 200; k += 4) { path(pa, "words/", "f", k, 0); v += sys(197, pa, "user.same") == 0; v += setx(pa, "user.own", big, 300, 2) == 0; }
	r("changed", v); for (k = v = 0; k < 200; k++) { path(pa, "words/", "f", k, 0); i = getx(pa, "user.same"); v = v * 31 + (i < 0 ? i : (i64)mix(H0, al, i)); i = getx(pa, "user.own"); v = v * 31 + (i < 0 ? i : (i64)mix(H0, al, i)); }
	r("their sum", (u32)v); r("not there", setx("words/a", "user.none", "x", 1, 2)); r("there", setx("words/a", "user.w1", "x", 1, 1)); r("a long name", setx("words/a", path(pa, "user.", "l", 0, 240), "x", 1, 0)); r("too long", setx("words/a", path(pa, "user.", "l", 0, 260), "x", 1, 0)); nl();
	put("rights:"); sys(NR_mkdir, "words/d", 0755); r("default", setx("words/d", "system.posix_acl_default", acl, sizeof acl, 0)); r("own", setx("words/d", "system.posix_acl_access", acl, sizeof acl, 0));
	make("words/d/f", "x", 1); sys(NR_mkdir, "words/d/e", 0777); for (i = 0; i < 2; i++) { const char *n = i ? "words/d/e" : "words/d/f"; v = getx(n, "system.posix_acl_access"); r("get", v); r("", v > 0 ? (i64)mix(H0, al, v) : 0); v = getx(n, "system.posix_acl_default"); r("default", v); sys(4, n, st); r("mode", (u32)st[3] & 07777); }
	r("chmod", sys(NR_chmod, "words/d/f", 0640)); v = getx("words/d/f", "system.posix_acl_access"); r("then", v > 0 ? (i64)mix(H0, al, v) : v); r("away", sys(197, "words/d", "system.posix_acl_default")); r("bad", setx("words/d/f", "system.posix_acl_access", acl, 13, 0)); nl();
}
static void rangs(const char *w, i64 f) { u64 at = 0, k = 0; u32 h = H0; i64 a, b; put(w); sys(74, f); r("size", size_(f)); while (k < 5000 && (a = sys(NR_lseek, f, at, 3)) >= 0) { b = sys(NR_lseek, f, a, 4); u64 q[2] = { a, b }; h = mix(h, (u8 *)q, 16); k++; at = b; } r("pieces", k); r("where", h); r("sum", whole(f)); }
static void holes(void)
{
	i64 f = open("holes", RDWR | CREAT, 0644), k, v, b = arg_[0], top = arg_[1];             /* the block, the furthest place in MiB */
	put("a file with holes:");
	for (k = v = 0; k < 1500; k++) { pat(al, b, k); v += sys(NR_pwrite, f, al, b, k * 2 * b) == b; }
	r("every other block", v); rangs(":", f); nl();
	put("ranges:"); r("reserve", sys(285, f, 0, 100 * b, 50 * b)); r("past the end", sys(285, f, 1, 4000 * b, 100 * b)); r("punch", sys(285, f, 3, 300 * b + 100, 901 * b)); rangs(":", f); nl();
	put(" "); r("zero", sys(285, f, 0x10, 20 * b + 7, 33 * b)); r("zero past the end", sys(285, f, 0x10, 2990 * b, 60 * b)); rangs(":", f); nl();
	put(" "); r("collapse", sys(285, f, 8, 64 * b, 512 * b)); r("not by blocks", sys(285, f, 8, 1, b)); rangs(":", f); nl();
	put(" "); r("insert", sys(285, f, 0x20, 128 * b, 256 * b)); rangs(":", f); nl();
	put("written into what's reserved:"); for (k = v = 0; k < 40; k += 3) { pat(al, 3000, k); v += sys(NR_pwrite, f, al, 3000, (100 + k) * b + 500) == 3000; } r("", v); rangs(":", f); nl();
	put("cut and longer:"); r("cut", sys(NR_ftruncate, f, 1001 * b + 123)); r("longer", sys(NR_ftruncate, f, 1500 * b + 1)); rangs(":", f); r("cut", sys(NR_ftruncate, f, 77)); r("longer", sys(NR_ftruncate, f, 5000)); rangs(":", f); nl(); sys(NR_close, f);
	put("far apart:"); f = open("far", RDWR | CREAT, 0644); for (k = 1; k <= top; k *= 3) { pat(al, 5000, k); each(k, sys(NR_pwrite, f, al, 5000, k * 1048576 - 2500)); }
	sys(74, f); v = size_(f); r("size", v); for (k = 1, v = H0; k <= top; k *= 3) { sys(NR_pread, f, al, 8192, k * 1048576 - 4096); v = mix(v, al, 8192); } r("sum", v); r("too far", sys(NR_pwrite, f, al, 1, 1L << 45)); r("cut", sys(NR_ftruncate, f, 1048576)); rangs(":", f); nl(); sys(NR_close, f);
}
static void small(void)                                                                  /* what fits the inode and what doesn't, grown and cut */
{
	static const u16 to[] = { 1, 60, 61, 100, 150, 156, 157, 160, 200, 1000, 4095, 4096, 4097, 9000 }; u64 k; i64 f, v; u32 h = H0; u8 *p;
	put("small files:"); sys(NR_mkdir, "small", 0755); f = open("small/grows", RDWR | CREAT, 0644);
	for (k = 0, v = 0; k < sizeof to / 2; k++) { pat(al, to[k] - v, k); r("", sys(NR_pwrite, f, al, to[k] - v, v)); v = to[k]; each(v, whole(f)); if (k == 3) { sys(74, f); sys(221, f, 0, 0, 4); } } nl();
	put(" cut:"); for (k = sizeof to / 2 - 1; k > 1; k -= 2) { sys(NR_ftruncate, f, to[k] - 1); each(to[k] - 1, whole(f)); } r("longer", sys(NR_ftruncate, f, 140)); r("", whole(f)); sys(NR_close, f);
	for (k = 0; k < 150; k++) { pat(al, k, k); make(path(pa, "small/", "s", k, 0), al, k); } sys(NR_sync); fput("/proc/sys/vm/drop_caches", "3\n");
	for (k = 0; k < 150; k++) { f = open(path(pa, "small/", "s", k, 0), RDWR, 0); h = mix(h, (u8 *)&k, 1) ^ whole(f); if (k % 10 == 3) { p = map(f, 4096, 1); if (!bad(p)) { p[0] ^= 1; sys(NR_munmap, p, 4096); } } if (k % 10 == 4) sys(NR_pwrite, f, "way past the end", 16, 70000); if (k % 10 == 5) sys(285, f, 3, 5, 20); sys(NR_close, f); }
	r("read again", h); for (k = 0, h = H0; k < 150; k++) { f = open(path(pa, "small/", "s", k, 0), RDONLY, 0); h = mix(h, (u8 *)&k, 1) ^ whole(f); sys(NR_close, f); } r("after changes", h);
	sys(NR_mkdir, "small/dir", 0755); for (k = 0; k < 12; k++) make(path(pa, "small/dir/", "x", k, k), "", 0); look("small/dir"); for (k = 0; k < 12; k += 2) sys(NR_unlink, path(pa, "small/dir/", "x", k, k)); look("small/dir"); r("full", sys(NR_rmdir, "small/dir")); nl();
}
static void many(void)                                                                   /* made, synced now and then, read, most of them deleted */
{
	i64 k, v = 0, n = arg_[0], f; u32 h = H0;
	put("many files:"); X = 88172645463325252u; sys(NR_mkdir, "files", 0755); for (k = 0; k < 20; k++) sys(NR_mkdir, path(pa, "files/", "d", k, 0), 0755);
	for (k = 0; k < n; k++) {
		i64 s = rnd() % (k % 50 ? 6000 : 200000); char q[32]; path(q, "files/", "d", k % 20, 0); pat(al, s, k); f = open(path(pa, q, "/f", k, 0), WRONLY | CREAT, 0600); v += sys(NR_write, f, al, s) == s;
		if (k % 97 == 1) sys(74, f); 
		if (k % 97 == 50) sys(75, f);
		if (k % 193 == 9) sys(277, f, 0, 0, 7);
		if (k % 701 == 5) sys(306, f);
		if (k % 13 == 0) sys(NR_chown, pa, 1000, 1000);
		if (k % 11 == 0) sys(NR_pwrite, f, "in between", 10, s / 2);
		sys(NR_close, f);
	}
	r("written", v); for (k = 0; k < n; k++) { char q[32]; path(q, "files/", "d", k % 20, 0); f = open(path(pa, q, "/f", k, 0), RDONLY, 0); h = mix(h, (u8 *)&k, 2) ^ whole(f); sys(NR_close, f); } r("read", h);
	for (k = v = 0; k < n; k++) if (k % 7) { char q[32]; path(q, "files/", "d", k % 20, 0); v += sys(NR_unlink, path(pa, q, "/f", k, 0)) == 0; }
	r("deleted", v); r("a directory", sys(NR_rmdir, "files/d00000")); nl();
}
static void large(void)                                                                  /* more than the guest can keep in its memory */
{
	i64 mb = arg_[0], k, v, f = open("large", RDWR | CREAT, 0644); u8 *p; i64 d;
	put("a large file:"); for (k = v = 0; k < mb; k++) { pat(al, sizeof al, k); v += sys(NR_write, f, al, sizeof al) == sizeof al; } r("written", v); r("sync", sys(74, f)); r("sum", whole(f)); nl();
	put(" changed:"); X = 12345; for (k = v = 0; k < 600; k++) { i64 at = rnd() % (mb * 1048576 - 9000), n = 1 + rnd() % 9000; pat(big, n, k); v += sys(NR_pwrite, f, big, n, at) == n; } r("by writes", v);
	p = map(f, mb * 1048576, 1); if (!bad(p)) { for (k = 0; k < 500; k++) p[rnd() % (mb * 1048576)] = k; r("mapped", sys(NR_msync, p, mb * 1048576, 4)); sys(NR_munmap, p, mb * 1048576); } else r("mapped", (i64)p);
	d = open("large", RDWR | 040000, 0); r("past the cache", d < 0 ? d : 0); for (k = v = 0; k < 40; k++) { pat(al, 262144, k); v += sys(NR_pwrite, d, al, 262144, (rnd() % (mb * 4 - 1)) * 262144) == 262144; } r("", v);
	r("longer", sys(NR_pwrite, d, al, 65536, mb * 1048576)); r("not a sector", sys(NR_pwrite, d, al + 1, 100, 0)); r("read", sys(NR_pread, d, al, 1048576, 1048576)); r("", mix(H0, al, 1048576)); r("sync", sys(75, d)); sys(NR_close, d); r("sum", whole(f)); sys(NR_close, f); nl();
	put(" full:"); f = open("full", WRONLY | CREAT, 0644); r("too much", sys(285, f, 0, 0, 1L << 42)); d = free_(); for (k = 0; (v = sys(NR_write, f, al, 1048576)) == 1048576; k++) ; for (; v > 0; v = sys(NR_write, f, al, 1048576)) ; r("then", v); r("sync", sys(74, f)); yes("filled", free_() < d / 4); sys(NR_close, f); r("away", sys(NR_unlink, "full")); sys(NR_sync); yes("back", free_() >= d - 64); nl();
}
static i64 flags(const char *n, u64 v) { i64 f = open(n, RDONLY, 0), e; z[0] = v; e = sys(NR_ioctl, f, 0x40086602, z); sys(NR_close, f); return e; }
static u64 flag(const char *n) { i64 f = open(n, RDONLY, 0), e; z[0] = 0; e = sys(NR_ioctl, f, 0x80086601, z); sys(NR_close, f); return e < 0 ? e : (i64)(u32)z[0]; }
static void marks(void)
{
	static const u32 fl[] = { 0x8, 0x40, 0x80, 0x10, 0x20, 0x4000, 0x1000, 0x20000000, 0x100, 0x800000 }; u64 k; i64 f, g, v; static u32 m[64];
	put("marks:"); make("marks", "marked\n", 7); sys(NR_mkdir, "marked", 0755); x("at first", flag("marks"));
	for (k = 0; k < sizeof fl / 4; k++) { u64 was = flag("marks"); x("set", fl[k]); r("", flags("marks", was | fl[k])); x("", flag("marks")); g = open("marks", WRONLY, 0); if (g < 0) r("open", g); else { sys(NR_pwrite, g, "M", 1, 0); sys(NR_close, g); } r("", flags("marks", was)); }
	r("dir", flags("marked", 0x10000 | 0x20000)); sys(NR_mkdir, "marked/d", 0755); make("marked/f", "x", 1); x("", flag("marked/d")); x("", flag("marked/f")); nl();
	put("journaled data:"); f = open("jdata", RDWR | CREAT, 0644); r("set", flags("jdata", flag("jdata") | 0x4000)); for (k = v = 0; k < 30; k++) { pat(al, 10000, k); v += sys(NR_pwrite, f, al, 10000, k * 7000) == 10000; } r("written", v); { u8 *p = map(f, 40960, 1); if (!bad(p)) { for (k = 0; k < 40960; k += 100) p[k] = k; sys(NR_msync, p, 40960, 4); sys(NR_munmap, p, 40960); } } r("cut", sys(NR_ftruncate, f, 100001)); r("sum", whole(f)); r("sync", sys(74, f)); r("off", flags("jdata", flag("jdata") & ~0x4000ul)); r("sum", whole(f)); sys(NR_close, f); nl();
	put("a project:"); f = open("marks", RDWR, 0); zero(m, 256); r("get", sys(NR_ioctl, f, 0x801c581f, m)); m[3] = 42; r("set", sys(NR_ioctl, f, 0x401c5820, m)); zero(m, 256); sys(NR_ioctl, f, 0x801c581f, m); r("", m[3]); m[3] = 0; sys(NR_ioctl, f, 0x401c5820, m); nl();
	put("asked of the file system:"); zero(al, 8192); r("version", v = sys(NR_ioctl, f, 0x40087602, (z[0] = 77, z))); r("get", sys(NR_ioctl, f, 0x80087601, (z[0] = 0, z))); if (!v) r("", (u32)z[0]);   /* (else a random number) */
	 r("state", sys(NR_ioctl, f, 0x40046629, (z[0] = 0, z))); r("label", sys(NR_ioctl, f, 0x81009431, al)); put(" "); put((char *)al);
	r("set", sys(NR_ioctl, f, 0x41009432, "a day")); zero(al, 256); sys(NR_ioctl, f, 0x81009431, al); put(" "); put((char *)al); r("uuid", (z[0] = 16, z[1] = z[2] = 0, sys(NR_ioctl, f, 0x8008662c, z))); hex("", (u8 *)(z + 1), 16);
	z[0] = 0; z[1] = ~0ul; z[2] = 0; r("trim", sys(NR_ioctl, f, 0xc0185879, z)); r("window", sys(NR_ioctl, f, 0x40086606, (z[0] = 16, z))); r("get", sys(NR_ioctl, f, 0x80086605, (z[0] = 0, z))); r("tuned", sys(NR_ioctl, f, 0x80e8662d, al)); r("freeze", sys(NR_ioctl, f, 0xc0045877, (z[0] = 0, z))); r("thaw", sys(NR_ioctl, f, 0xc0045878, (z[0] = 0, z)));
	r("checkpoint", sys(NR_ioctl, f, 0x4004662b, (z[0] = 4, z))); r("", sys(NR_ioctl, f, 0x4004662b, (z[0] = 0, z))); r("zeroed", sys(NR_ioctl, f, 0x4004662b, (z[0] = 2, z))); r("no such", sys(NR_ioctl, f, 0x89f0, z)); sys(NR_close, f); nl();
	put("a map of the whole:"); f = open(".", RDONLY, 0); zero(al, 65536); { u32 *h = (u32 *)al; h[2] = 500; for (k = 0; k < 8; k++) ((u64 *)(al + 40 + 24 * 0))[k] = 0; h[1] = 0; { u64 *lo = (u64 *)(al + 64), *hi = (u64 *)(al + 128); (void)lo; hi[0] = 0xffffffffu | 0xffffffff00000000u; hi[1] = hi[2] = hi[3] = hi[4] = ~0ul; hi[5] = hi[6] = hi[7] = 0; } } v = sys(NR_ioctl, f, 0xc0c0583b, al); r("", v < 0 ? v : 0); yes("entries", ((u32 *)al)[3] > 3); sys(NR_close, f); nl();
	put("extents moved and turned:"); pat(al, 65536, 5); make("from", al, 65536); pat(al, 65536, 6); make("donor", al, 65536); sys(NR_sync); f = open("from", RDWR, 0); g = open("donor", RDWR, 0);
	{ u64 q[5] = { (u32)g, 2, 2, 5, 0 }; q[0] = (u64)(u32)g << 32; r("moved", sys(NR_ioctl, f, 0xc028660f, q)); r("", q[4]); } r("", whole(f)); r("", whole(g)); r("precached", sys(NR_ioctl, f, 0x6612, 0)); zero(al, 4096); ((u64 *)al)[1] = ~0ul; ((u32 *)al)[6] = 50; r("known", sys(NR_ioctl, f, 0xc020662a, al)); r("", ((u32 *)al)[5] > 0); zero(al, 4096); ((u64 *)al)[1] = ~0ul; ((u32 *)al)[6] = 50; r("where", sys(NR_ioctl, f, 0xc020660b, al)); r("", ((u32 *)al)[5] > 0);
	zero(al, 4096); ((u64 *)al)[1] = ~0ul; ((u32 *)al)[4] = 2; ((u32 *)al)[6] = 5; r("the words", sys(NR_ioctl, f, 0xc020660b, al)); r("forgotten", sys(NR_ioctl, f, 0x6628, 0)); r("reserved", sys(NR_ioctl, f, 0x660c, 0)); r("migrate", sys(NR_ioctl, f, 0x6609, 0)); r("", whole(f)); x("", flag("from")); r("to blocks", flags("from", flag("from") & ~0x80000ul)); x("", flag("from")); r("", whole(f)); r("sync", sys(74, f)); r("to extents", flags("from", flag("from") | 0x80000)); r("", whole(f)); r("boot", sys(NR_ioctl, f, 0x6611, 0)); r("size", size_(f)); r("boot", sys(NR_ioctl, f, 0x6611, 0)); r("size", size_(f)); r("", whole(f)); r("shared", sys(NR_ioctl, f, 0x40049409, g)); r("copied", sys(NR_copy_file_range, g, (z[0] = 0, z), f, (z[1] = 65536, z + 1), 30000, 0)); r("", whole(f)); sys(NR_close, f); sys(NR_close, g); nl();
	put("without a name:"); f = open(".", RDWR | 020200000, 0600); r("open", f < 0 ? f : 0); if (f >= 0) { sys(NR_write, f, "no name", 7); path(pa, "", "/proc/self/fd/", 0, 0); { char *q = pa + 14; if (f > 9) *q++ = '0' + f / 10; *q++ = '0' + f % 10; *q = 0; } r("named", sys(265, -100, pa, -100, "named", 0x400)); sys(NR_close, f); f = open("named", RDONLY, 0); r("", whole(f)); sys(NR_close, f); } nl();
}
static void grow(void) { i64 f = open(".", RDONLY, 0); put("a larger file system:"); zero(sf, sizeof sf); sys(NR_statfs, ".", sf); r("blocks", sf[2]); z[0] = arg_[0]; r("resize", sys(NR_ioctl, f, 0x40086610, z)); zero(sf, sizeof sf); sys(NR_statfs, ".", sf); r("blocks", sf[2]); z[0] = arg_[0] - 100; r("smaller", sys(NR_ioctl, f, 0x40086610, z)); sys(NR_close, f); nl(); }
static void both(void)                                                                   /* processes at work beside each other */
{
	i64 k, v = 0, j, f; i32 how; put("four at once:"); sys(NR_mkdir, "both", 0777);
	for (j = 0; j < 4; j++) if (!sys(NR_fork)) { for (k = 0; k < 400; k++) { pat(al, 3000 + 50 * j, k * 4 + j); make(path(pa, "both/", "abcd" + j, k, 0), al, 3000 + 50 * j); if (k % 5 == 4) sys(NR_unlink, path(pa, "both/", "abcd" + j, k - 3, 0)); if (k % 40 == 0) { f = open(pa, RDWR | CREAT, 0644); sys(74, f); sys(NR_close, f); } if (k % 9 == 0) sys(NR_rename, path(pa, "both/", "abcd" + j, k, 0), path(pb, "both/", "abcd" + j, k + 10000, 0)); } quit(0); }
	while (wait(-1, &how, 0) > 0) v += how == 0;
	r("ended well", v); look("both"); nl();
}
static void open_(void)                                                                  /* files that are away while they are held, one that is half cut, then nothing but the power's end */
{
	i64 f[3], k, g; static char nm[] = "held0"; put("held without a name:");
	for (k = 0; k < 3; k++) { nm[4] = '0' + k; f[k] = open(nm, RDWR | CREAT, 0644); pat(al, 1048576, k); for (g = 0; g < 5; g++) sys(NR_write, f[k], al, 1048576); sys(74, f[k]); r("", sys(NR_unlink, nm)); }
	g = open("last", WRONLY | CREAT, 0644); r("last", sys(NR_write, g, "the last that was synced\n", 25)); r("sync", sys(74, g)); r("read", sys(NR_pread, f[1], al, 100, 1048576 * 4)); r("", mix(H0, al, 100)); nl();
	make("never", "this may be there or not\n", 25); settle(); sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); quit(4);
}
static void again(void)                                                                  /* a file in the blocks that a directory had, when the journal still has the directory's: its replay must leave them alone */
{
	i64 k, v = 0, f; put("blocks used again:"); settle(); sys(NR_mkdir, "gone", 0755); for (k = 0; k < 3000; k++) v += make(path(pa, "gone/", "g", k, 200), "", 0) == 0; r("made", v); f = open("gone", RDONLY, 0); r("sync", sys(74, f)); sys(NR_close, f);        /* (the journal alone: a sync would write the directory to its place, too) */
	f = open("fill", RDWR | CREAT, 0644); for (k = 0, g_ = 1 << 28; g_ >= 4096; g_ >>= 1) while (!sys(285, f, 0, k, g_)) k += g_; yes("full", k > 0); sys(74, f); sys(NR_close, f);
	for (k = v = 0; k < 3000; k++) v += sys(NR_unlink, path(pa, "gone/", "g", k, 200)) == 0;
	r("away", v); r("", sys(NR_rmdir, "gone")); f = open(".", RDONLY, 0); r("sync", sys(74, f)); sys(NR_close, f);
	f = open("fresh", RDWR | CREAT, 0644); for (k = v = 0; k < 75; k++) { pat(al, 4096, k + 900); v += sys(NR_write, f, al, 4096) == 4096; } r("written", v); r("sync", sys(74, f)); r("", whole(f)); make("last", "after the directory\n", 20); nl();
	f = open("last", RDWR, 0); sys(74, f); settle(); sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); quit(4);
}
static i64 fiemap(i64 f, u32 how, u32 *n) { i64 e; zero(al, 4096); ((u64 *)al)[1] = ~0ul; ((u32 *)al)[4] = how; ((u32 *)al)[6] = 50; e = sys(NR_ioctl, f, 0xc020660b, al); *n = ((u32 *)al)[5]; return e; }
static void cold(void) { sys(NR_sync); fput("/proc/sys/vm/drop_caches", "3\n"); }
static void acl_(const char *f, const char *k) { i64 v = getx(f, k); r("", v > 0 ? (i64)mix(H0, al, v) : v); }
static void odd(void)                                                                    /* what a day seldom asks: rights read from the disk, handles, places in a directory */
{
	static u32 h[3][40]; static const char *const nm[] = { "links/file", "links", "many" }; i64 f, g, k, v = 0, d = open(".", RDONLY, 0), m; u32 n;
	cold(); put("rights from the disk:"); acl_("words/d/f", "system.posix_acl_access"); acl_("words/d/e", "system.posix_acl_default");
	r("chmod", sys(NR_chmod, "words/d/e", 0705)); acl_("words/d/e", "system.posix_acl_access"); r("trusted", getx("words/f00003", "trusted.t")); r("security", setx("words/a", "security.x", "abc", 3, 0)); r("get", getx("words/a", "security.x")); nl();
	put("handles:"); for (k = 0; k < 3; k++) { h[k][0] = 128; r("", sys(303, -100, nm[k], h[k], &m, 0)); r("", h[k][0]); }
	cold(); for (k = 0; k < 3; k++) { f = sys(304, d, h[k], k ? RDONLY | DIRECTORY : RDONLY); r("open", f < 0 ? f : 0); if (!k && f >= 0) r("", whole(f)); if (f >= 0) sys(NR_close, f); }
	h[0][3] ^= 0x5555; f = sys(304, d, h[0], RDONLY); r("another", f < 0 ? f : 0); h[1][2] = 99999999; f = sys(304, d, h[1], RDONLY); r("none", f < 0 ? f : 0); nl();
	put("places in a directory:"); f = open("many", RDONLY | DIRECTORY, 0); for (k = 0; k < 3 && (g = sys(NR_getdents64, f, big, 4096)) > 0; k++) v = sys(NR_lseek, f, 0, 1);
	r("", k); r("back", sys(NR_lseek, f, 0, 0)); yes("to", sys(NR_lseek, f, v, 0) == v); g = sys(NR_getdents64, f, big, 4096); yes("more", g > 0); yes("end", sys(NR_lseek, f, 0, 2) > 0); r("bad", sys(NR_lseek, f, -5, 0)); sys(NR_close, f); nl();
	put("where small ones lie:"); f = open("small/s00020", RDONLY, 0); r("", fiemap(f, 0, &n)); r("", n); x("", n ? ((u32 *)al)[8 + 10] : 0); r("words", fiemap(f, 2, &n)); r("", n); r("turned", sys(NR_ioctl, f, 0x6609, 0)); sys(NR_close, f); f = open("words/f00003", RDONLY, 0); r("words", fiemap(f, 2, &n)); r("", n); sys(NR_close, f); nl();
	f = open(".", RDONLY, 0); put("of the whole:"); z[0] = arg_[0]; r("extend", sys(NR_ioctl, f, 0x40086607, z)); zero((u8 *)z, 64); ((u32 *)z)[0] = 77; r("add", sys(NR_ioctl, f, 0x40286608, z)); zero(al, 232); r("tune", sys(NR_ioctl, f, 0x40e8662e, al)); nl(); sys(NR_close, f); sys(NR_close, d);
}
static void sealed(void)                                                                 /* verity: files whose tree of sums is written once */
{
	static const u32 len[] = { 0, 1, 4096, 5000, 700000 }; i64 k, f; put("sealed files:"); sys(NR_mkdir, "sealed", 0755);
	for (k = 0; k < 5; k++) {
		pat(al, len[k], k + 50); path(pa, "sealed/", "v", k, 0); make(pa, al, len[k]); f = open(pa, RDONLY, 0); zero((u8 *)z, 128); ((u32 *)z)[0] = 1; ((u32 *)z)[1] = 1; ((u32 *)z)[2] = 4096; ((u32 *)z)[3] = 4; z[2] = (u64)"salt"; each(len[k], sys(NR_ioctl, f, 0x40806685, z));
		zero((u8 *)z, 128); ((u16 *)z)[1] = 64; r("", sys(NR_ioctl, f, 0xc0046686, z)); hex("", (u8 *)z + 4, 8); sys(NR_close, f);
	}
	cold(); for (k = 0; k < 5; k++) { f = open(path(pa, "sealed/", "v", k, 0), RDONLY, 0); r("read", f < 0 ? f : (i64)whole(f)); zero((u8 *)z, 128); ((u32 *)z)[0] = 1; ((u32 *)z)[1] = 1; ((u32 *)z)[2] = 4096; r("again", sys(NR_ioctl, f, 0x40806685, z)); sys(NR_close, f); r("write", open(pa, WRONLY, 0)); }
	f = open(path(pa, "sealed/", "v", 4, 0), RDONLY, 0); zero((u8 *)z, 64); z[0] = 1; z[2] = 4096; z[3] = (u64)big; r("tree", sys(NR_ioctl, f, 0xc0286687, z)); r("", mix(H0, big, 4096)); sys(NR_close, f); nl();
}
static u64 kb[40]; static u8 id[16];
static i64 key(i64 f) { zero((u8 *)kb, sizeof kb); ((u32 *)kb)[0] = 2; ((u32 *)kb)[10] = 64; pat((u8 *)kb + 80, 64, 4711); return sys(NR_ioctl, f, 0xc0506617, kb); }
static void locked(void)                                                                 /* names and contents under a key; what's on the disk is of random numbers and isn't said */
{
	static u8 pol[24]; i64 f = open(".", RDONLY, 0), g, v, k, t, e; u32 n; put("locked files:"); k = sys(NR_mkdir, "locked", 0755); r("key", key(f)); copy(id, (u8 *)kb + 8, 16); hex("", id, 16); if (k) nl(); else {      /* (there already: a later start) */
	pol[0] = 2; pol[1] = 1; pol[2] = 4; pol[3] = 3; copy(pol + 8, id, 16); g = open("locked", RDONLY, 0); r("policy", sys(NR_ioctl, g, 0x800c6613, pol)); r("again", sys(NR_ioctl, g, 0x800c6613, pol)); zero(al, 64); ((u64 *)al)[0] = 24; r("get", sys(NR_ioctl, g, 0xc0096616, al)); hex("", al + 8, 24); sys(NR_close, g);
	for (v = 0; v < 30; v++) { pat(al, v * 700 + 1, v); make(path(pa, "locked/", "k", v, v * 3), al, v * 700 + 1); }
	r("link", sys(NR_symlink, "k00000 and a long way to it, longer than sixty letters so that it has a block of its own", "locked/link")); r("short", sys(NR_symlink, "k0", "locked/short")); r("moved", sys(NR_rename, path(pa, "locked/", "k", 3, 9), "locked/other name"));
	r("from outside", sys(NR_rename, "links/hard00001", "locked/in")); r("dir", sys(NR_mkdir, "locked/d", 0755)); r("", make("locked/d/f", "deep", 4)); nl(); }
	for (k = 0; k < 2; k++) {
		if (k) r(" key again", key(f));
		cold(); look("locked"); for (v = 0, n = H0; v < 30; v++) if (v != 3) { g = open(path(pa, "locked/", "k", v, v * 3), RDONLY, 0); n = mix(n, (u8 *)&v, 1) ^ whole(g); sys(NR_close, g); }
		r("sums", n); g = sys(NR_readlink, "locked/link", big, 500); r("link", g); r("", g > 0 ? (i64)mix(H0, big, g) : 0); r("", sys(NR_readlink, "locked/short", big, 500)); sys(6, "locked/link", st); r("its size", st[6]);
		zero((u8 *)kb, 64); ((u32 *)kb)[0] = 2; copy((u8 *)kb + 8, id, 16); r("key away", sys(NR_ioctl, f, 0xc0406618, kb)); r("", ((u32 *)kb)[10]); g = open("locked", RDONLY | DIRECTORY, 0); for (v = 0; (t = sys(NR_getdents64, g, big, 32768)) > 0;) for (e = 0; e < t; e += *(u16 *)(big + e + 16)) v++;
		r("names", v); sys(NR_close, g); r("open", open("locked/in", RDONLY, 0)); r("make", open("locked/new", WRONLY | CREAT, 0644)); yes("link", sys(NR_readlink, "locked/link", big, 500) > 0); nl();
	}
	sys(NR_close, f);
}
static void down(void) { i64 f = open("before", RDWR | CREAT, 0644), d = open(".", RDONLY, 0); put("shut down:"); sys(NR_write, f, "synced", 6); r("", sys(74, f)); ((u32 *)z)[0] = arg_[0]; r("", sys(NR_ioctl, d, 0x8004587d, z)); r("write", sys(NR_write, f, "x", 1)); r("make", open("no", WRONLY | CREAT, 0644)); r("sync", sys(74, f)); r("again", sys(NR_ioctl, d, 0x8004587d, z)); nl(); }
static void quick(void)                                                                  /* many syncs of small changes, each a fast commit of its own, then the power's end: all of it must be there */
{
	i64 k, v = 0, f; put("small changes, each synced:"); sys(NR_mkdir, "quick", 0755); settle(); sys(NR_sync);
	for (k = 0; k < 60; k++) {
		f = open(path(pa, "quick/", "q", k, 0), RDWR | CREAT, 0644); pat(al, 40000, k); v += sys(NR_write, f, al, 1 + k * 600) > 0; v += sys(74, f) == 0;
		if (k % 3 == 0) { v += sys(NR_link, pa, path(pb, "quick/", "l", k, 0)) == 0; v += sys(74, f) == 0; }
		if (k % 6 == 0) { v += sys(NR_unlink, pa) == 0; v += sys(74, f) == 0; }
		if (k % 6 == 1) { v += sys(NR_rename, pa, path(pb, "quick/", "r", k, 0)) == 0; v += sys(74, f) == 0; }
		if (k % 6 == 2) { v += sys(NR_ftruncate, f, k * 100) == 0; v += sys(74, f) == 0; }
		if (k % 6 == 4) { v += sys(285, f, 3, 4096, 8192) == 0; v += sys(NR_pwrite, f, "far", 3, 500000 + k) == 3; v += sys(75, f) == 0; }
		if (k % 6 == 5) { v += sys(285, f, 1, 0, 200000) == 0; v += sys(NR_chmod, pa, 0600) == 0; v += sys(74, f) == 0; }
		sys(NR_close, f);
	}
	r("done", v); make("last", "nothing after this\n", 19); f = open("last", RDWR, 0); r("sync", sys(74, f)); nl(); settle(); sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); quit(4);
}
static const struct { const char *n; void (*f)(void); } parts[] = { { "names", names }, { "links", links }, { "words", words }, { "holes", holes }, { "small", small }, { "many", many }, { "large", large }, { "marks", marks }, { "grow", grow }, { "both", both }, { "open", open_ }, { "quick", quick }, { "again", again }, { "odd", odd }, { "sealed", sealed }, { "locked", locked }, { "down", down } };
static void begin_fs(u64 *sp) __attribute__((used));
static void begin_fs(u64 *sp)
{
	char **a = (char **)(sp + 1), *p; u64 k, n;
	self = a[0]; isinit = 1; guard(); sys(37, 200); settle();
	for (k = 2; k < sp[0] && k < 6; k++) for (p = a[k]; *p; p++) arg_[k - 2] = arg_[k - 2] * 10 + *p - '0';
	for (n = 0; sp[0] > 1 && n < sizeof parts / sizeof *parts; n++) if (same((u8 *)a[1], parts[n].n, length(parts[n].n) + 1)) { parts[n].f(); settle(); quit(0); }
	quit(2);
}
__asm__(".text\n.globl fs_start\nfs_start:\tmovq %rsp, %rdi\n\tandq $-16, %rsp\n\tcall begin_fs\n");
