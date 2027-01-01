/* modules.c: the parts of units.c that want modules beside alp's own three (plan/alp.modules, plan/PROGRAMS.md "Modules"); included there. Where a
 * result is a fixed function of what goes in (a cipher, a digest, a compressed size, a key's name), it is printed whole, so the transcript judges it. */
static void hex(const char *s, const u8 *b, u32 n) { static const char d[] = "0123456789abcdef"; char c[2] = { 0, 0 }; name(s); while (n--) { c[0] = d[*b >> 4]; put(c); c[0] = d[*b++ & 15]; put(c); } }
static void fill(u8 *p, u32 n, u32 seed)        /* a text of words that come again, with some noise: the same for the same SEED */
{
	static const char w[] = "the kernel reads a page and writes a page again ";
	u32 i, k = seed;
	for (i = 0; i < n; i++) { if (i % 16 == 0) k = k * 1103515245 + 12345; p[i] = i % 64 < 6 ? (u8)(k >> (i % 16 + 8)) : (u8)w[(i + (k >> 16) % 5) % 48]; }
}
static int equal(const u8 *a, const u8 *b, u32 n) { while (n && *a == *b) a++, b++, n--; return !n; }

/* ---- a disk in memory, its pages compressed by zstd at each kind of its searches */
static void zram(void)
{
	static const char *how[] = { "algo=zstd level=-5", "algo=zstd level=1", "algo=zstd level=3", "algo=zstd level=5", "algo=zstd level=7", "algo=zstd level=10", "algo=zstd level=13", "algo=zstd level=16", "algo=zstd level=19", "algo=zstd level=22", "algo=zstd level=3 dict=/words", "algo=zstd level=99" };
	u8 *back = big + 131072; u32 i; i64 f;
	fill(big, 4096, 99); f = open("/words", WRONLY | CREAT, 0600); sys(NR_write, f, big, 4096); sys(NR_close, f);
	for (i = 0; i < sizeof how / sizeof *how; i++) {
		put(how[i]); put(":"); r("algorithm", fput("/sys/block/zram0/comp_algorithm", "zstd")); r("parameters", fput("/sys/block/zram0/algorithm_params", how[i])); r("size", fput("/sys/block/zram0/disksize", "1048576"));
		f = open("/dev/zram0", RDWR, 0); if (f < 0) { r("open", f); nl(); fput("/sys/block/zram0/reset", "1"); continue; }
		fill(big, 65536, i); r("write", sys(NR_write, f, big, 65536)); r("sync", sys(74, f)); r("forget", sys(NR_ioctl, f, 0x1261, 0));
		sys(NR_lseek, f, 0, 0); r("read", sys(NR_read, f, back, 65536)); yes("the same", equal(big, back, 65536)); sys(NR_close, f);
		{ i64 k = fget("/sys/block/zram0/mm_stat"), j = 0, w = 0, v[2] = { 0, 0 }; for (; j < k && w < 2; j++) { if (big[j] >= '0' && big[j] <= '9') { v[w] = v[w] * 10 + big[j] - '0'; if (big[j + 1] < '0') w++; } } r("bytes", v[0]); r("compressed", v[1]); }
		r("reset", fput("/sys/block/zram0/reset", "1")); nl();
	}
}

/* ---- a device over it, its halves changed for each other */
static u8 dm[16384] __attribute__((aligned(8)));
static i64 dmctl;
static i64 mapper(u32 nr, const char *named, u32 flags, u32 targets)
{
	u32 *w = (u32 *)dm;
	w[0] = 4; w[1] = 0; w[2] = 0; w[3] = sizeof dm; w[4] = 312; w[5] = targets; w[6] = 0; w[7] = flags; w[8] = 0; w[9] = 0;
	zero(dm + 40, 8 + 128 + 129); copy(dm + 48, named, length(named));
	return sys(NR_ioctl, dmctl, 0xc138fd00u | nr, dm);
}
static u32 target(u32 at, u64 from, u64 n, const char *type, const char *args)
{
	u32 size = (40 + length(args) + 8) & ~7u;
	zero(dm + at, size); *(u64 *)(dm + at) = from; *(u64 *)(dm + at + 8) = n; *(u32 *)(dm + at + 20) = size;
	copy(dm + at + 24, type, length(type)); copy(dm + at + 40, args, length(args));
	return at + size;
}
static void mapped(void)
{
	u32 at; i64 f;
	put("a mapped device:"); r("size", fput("/sys/block/zram0/disksize", "1048576")); ok("control", dmctl = open("/dev/mapper/control", RDWR, 0));
	zero(dm, sizeof dm); r("version", mapper(0, "", 0, 0)); r("create", mapper(3, "kd", 0, 0)); r("create it again", mapper(3, "kd", 0, 0));
	at = target(312, 0, 64, "linear", "/dev/zram0 64"); target(at, 64, 64, "linear", "/dev/zram0 0"); r("load", mapper(9, "kd", 0, 2));
	target(312, 0, 64, "none-such", ""); r("no such target", mapper(9, "kd", 0, 1));
	at = target(312, 0, 64, "linear", "/dev/zram0 64"); target(at, 64, 64, "linear", "/dev/zram0 0"); r("load", mapper(9, "kd", 0, 2));
	r("resume", mapper(6, "kd", 0, 0)); nl();
	put("through it:"); ok("open", f = open("/dev/dm-0", RDWR, 0)); fill(big, 65536, 7); r("write", sys(NR_write, f, big, 65536)); r("sync", sys(74, f)); sys(NR_close, f);
	ok("open", f = open("/dev/zram0", RDONLY, 0)); r("read", sys(NR_read, f, big + 131072, 65536)); yes("changed over", equal(big, big + 131072 + 32768, 32768) && equal(big + 32768, big + 131072, 32768)); sys(NR_close, f);
	r("table", mapper(12, "kd", 1 << 4, 0)); r("targets", *(u32 *)(dm + 20)); name("the first"); put((char *)dm + 312 + 40);
	r("status", mapper(12, "kd", 0, 0)); r("below it", mapper(11, "kd", 0, 0)); r("devices", *(u32 *)(dm + 312)); r("names", mapper(2, "", 0, 0)); r("kinds", mapper(13, "", 0, 0));
	r("suspend", mapper(6, "kd", 2, 0)); r("resume", mapper(6, "kd", 0, 0)); r("away", mapper(4, "kd", 0, 0)); r("away again", mapper(4, "kd", 0, 0)); sys(NR_close, dmctl); r("reset", fput("/sys/block/zram0/reset", "1")); nl();
}

/* ---- the ciphers' and digests' sockets, by the published examples (NIST SP 800-38A and 38B, RFC 1321) */
static const u8 akey[] = { 0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c }, plain[] = { 0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96, 0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a };
static void alg(const char *type, const char *named, const u8 *key, u32 keys, const u8 *in, u32 n, u32 out)
{
	static u8 a[88]; static u64 c[16]; u64 iov[2]; struct msg m = { 0, 0, iov, 1, c, 0, 0 }; u8 *b = (u8 *)c; i64 s, t; u32 i, back;
	zero(a, 88); *(u16 *)a = 38; copy(a + 2, type, length(type)); copy(a + 24, named, length(named));
	put(named); put(":"); s = sys(NR_socket, 38, 5, 0); r("bind", t = sys(49, s, a, 88)); if (t < 0) { sys(NR_close, s); nl(); return; }
	if (keys) { r("a key too short", opt(s, 279, 1, key, 3)); r("key", opt(s, 279, 1, key, keys)); }
	ok("accept", t = sys(43, s, 0, 0));
	if (type[0] == 'h') { r("send", sys(NR_write, t, in, n)); r("read", sys(NR_read, t, big, out)); hex("gives", big, out); }
	else for (back = 0; back < 2; back++) {
		zero(c, sizeof c); c[0] = 20; *(u32 *)(b + 8) = 279; *(u32 *)(b + 12) = 3; *(u32 *)(b + 16) = !back; m.controllen = 24;       /* which way; then the first block's vector, 0 to 15 */
		if (named[0] != 'e') { *(u64 *)(b + 24) = 36; *(u32 *)(b + 32) = 279; *(u32 *)(b + 36) = 2; *(u32 *)(b + 40) = 16; for (i = 0; i < 16; i++) b[44 + i] = i; m.controllen = 64; }
		iov[0] = (u64)(back ? big : in); iov[1] = n; r(back ? "back" : "send", sys(46, t, &m, 0)); r("read", sys(NR_read, t, big, n)); hex("gives", big, n);
	}
	sys(NR_close, t); sys(NR_close, s); nl();
}
static void algs(void)
{
	alg("skcipher", "ecb(aes-lib)", akey, 16, plain, 16, 16);              /* not on the kernel's list of names for these sockets: refused, until the machine's owner says otherwise */
	r("any name", fput("/proc/sys/crypto/af_alg_restrict", "0")); nl();
	alg("skcipher", "ecb(aes-lib)", akey, 16, plain, 16, 16); alg("skcipher", "cbc(aes-lib)", akey, 16, plain, 16, 16); alg("skcipher", "cbc(aes)", akey, 16, plain, 16, 16);
	alg("hash", "cmac(aes-lib)", akey, 16, plain, 16, 16); alg("hash", "md5", 0, 0, (const u8 *)"abc", 3, 16); alg("hash", "hmac(md5)", akey, 16, (const u8 *)"abc", 3, 16); alg("skcipher", "none-such", akey, 16, plain, 16, 16);
}

/* ---- ext4 at /new: names and texts under a key, names whose case doesn't count, a file that is sealed by its digest, reads and writes past the cache */
static u32 karg[20 + 16];
static void secret(const char *dir, const char *file, int v)    /* a directory under a policy of version V, 1 or 2 */
{
	static u8 pol[24]; static char p[64]; u32 i; i64 d, f; u64 k = length(dir), n = length(file);
	put(dir); put(":"); r("mkdir", sys(NR_mkdir, dir, 0755)); ok("open", d = open(dir, RDONLY | DIRECTORY, 0));
	zero(karg, sizeof karg); karg[0] = v; karg[10] = 64; for (i = 0; i < 64; i++) ((u8 *)karg)[80 + i] = i * 7 + v;
	if (v == 1) copy(karg + 2, "kd-key-1", 8);
	r("a key", sys(NR_ioctl, d, 0xc0506617, karg)); hex("named", (u8 *)karg + 8, v == 1 ? 8 : 16);
	zero(pol, sizeof pol); pol[0] = v == 1 ? 0 : 2; pol[1] = 1; pol[2] = 4; pol[3] = 3; copy(pol + (v == 1 ? 4 : 8), karg + 2, v == 1 ? 8 : 16);
	r("a policy", sys(NR_ioctl, d, 0x800c6613, pol)); pol[1] = 99; r("another", sys(NR_ioctl, d, 0x800c6613, pol));
	zero(z, 64); z[0] = 24; r("asked", sys(NR_ioctl, d, 0xc0096616, z)); r("its version", ((u8 *)z)[8]);
	copy(p, dir, k); p[k] = '/'; copy(p + k + 1, file, n + 1);
	ok("create", f = open(p, RDWR | CREAT, 0600)); fill(big, 20000, v); r("write", sys(NR_write, f, big, 20000)); r("sync", sys(74, f)); r("its nonce", sys(NR_ioctl, f, 0x8010661b, z)); sys(NR_close, f);
	r("forget", fput("/proc/sys/vm/drop_caches", "3")); ok("open", f = open(p, RDONLY, 0)); r("read", sys(NR_read, f, big + 131072, 20000)); yes("the same", equal(big, big + 131072, 20000)); sys(NR_close, f);
	zero(karg + 10, 40); ((u32 *)z)[0] = 0; zero(z, 512); copy(z, karg, 40); r("the key is there", sys(NR_ioctl, d, 0xc080661a, z)); r("state", ((u32 *)z)[16]);
	r("the key away", sys(NR_ioctl, d, 0xc0406618, karg)); r("left", karg[10]); r("create without", open(p, RDWR | CREAT, 0600)); r("a new name without", (p[k + 1] = 'x', open(p, RDWR | CREAT, 0600))); sys(NR_close, d);
	d = open(dir, RDONLY | DIRECTORY, 0); r("names that are not told", sys(217, d, big, 4096) > 0); sys(NR_close, d); nl();
}
static void ext4(void)
{
	static u64 e[16], cl[11]; i64 f, d; u32 fl = 0; i32 pid = 3000, st;
	cl[4] = 17; cl[8] = (u64)&pid; cl[9] = 1; f = sys(435, cl, 88);         /* a process whose number is the same at each boot: the kernel tells it */
	if (f) { ok("process 3000", f == 3000 ? 0 : f); wait(f, &st, 0); stat(st); nl(); return; }
	r("the cache's drops untold", fput("/proc/sys/vm/drop_caches", "4")); nl();
	secret("/new/one", "a name of its own", 1); secret("/new/two", "another name, which is longer than the first one", 2);
	put("sealed:"); f = open("/new/sealed", WRONLY | CREAT, 0644); fill(big, 100000, 5); r("write", sys(NR_write, f, big, 100000));
	zero(e, 128); ((u32 *)e)[0] = 1; ((u32 *)e)[1] = 1; ((u32 *)e)[2] = 4096; ((u32 *)e)[3] = 4; e[2] = (u64)"salt"; r("while it's written", sys(NR_ioctl, f, 0x40806685, e)); sys(NR_close, f);
	f = open("/new/sealed", RDONLY, 0); r("seal", sys(NR_ioctl, f, 0x40806685, e)); r("again", sys(NR_ioctl, f, 0x40806685, e)); ((u16 *)z)[1] = 64; r("digest", sys(NR_ioctl, f, 0xc0046686, z)); hex("is", (u8 *)z + 4, ((u16 *)z)[1]);
	zero(e, 128); e[0] = 1; e[2] = 65536; e[3] = (u64)big + 131072; r("the tree", sys(NR_ioctl, f, 0xc0286687, e)); e[0] = 2; r("the descriptor", sys(NR_ioctl, f, 0xc0286687, e)); sys(NR_close, f);
	r("write", open("/new/sealed", WRONLY, 0)); r("forget", fput("/proc/sys/vm/drop_caches", "3")); f = open("/new/sealed", RDONLY, 0); r("read", sys(NR_read, f, big + 131072, 100000)); yes("the same", equal(big, big + 131072, 100000)); sys(NR_close, f); nl();
	put("case:"); r("mkdir", sys(NR_mkdir, "/new/fold", 0755)); d = open("/new/fold", RDONLY | DIRECTORY, 0); r("flags", sys(NR_ioctl, d, 0x80086601, &fl)); fl |= 0x40000000; r("fold", sys(NR_ioctl, d, 0x40086602, &fl)); sys(NR_close, d);
	ok("create", f = open("/new/fold/Gr\xc3\xbc\xc3\x9f" "e \xc3\x85ngstr\xc3\xb6m", WRONLY | CREAT | EXCL, 0600)); sys(NR_close, f); ok("found", shut(open("/new/fold/GRU\xcc\x88SSE a\xcc\x8aNGSTRO\xcc\x88M", RDONLY, 0))); r("not found", open("/new/fold/GRUSSE", RDONLY, 0));
	r("the same name", open("/new/fold/gr\xc3\xbcsse \xc3\xa5ngstr\xc3\xb6m", WRONLY | CREAT | EXCL, 0600)); r("no text", open("/new/fold/\xff\xfe", WRONLY | CREAT, 0600) >= 0); nl();
	put("past the cache:"); ok("open", f = open("/new/straight", RDWR | CREAT | 040000, 0600)); { u8 *p = map(-1, 65536, 0x22); fill(p, 65536, 3); r("write", sys(NR_write, f, p, 65536)); r("a hole", sys(NR_lseek, f, 262144, 0)); r("write", sys(NR_write, f, p, 65536)); r("not a block", sys(NR_write, f, p + 1, 100)); sys(NR_lseek, f, 0, 0); r("read", sys(NR_read, f, p, 65536)); fill(big, 65536, 3); yes("the same", equal(big, p, 65536)); }
	r("data after 0", sys(NR_lseek, f, 0, 3)); r("a hole after 0", sys(NR_lseek, f, 0, 4)); r("data after it", sys(NR_lseek, f, 70000, 3)); zero(z, 512); z[1] = ~0ul; ((u32 *)z)[6] = 4; r("extents", sys(NR_ioctl, f, 0xc020660b, z)); r("are", ((u32 *)z)[5]); r("deallocate", sys(285, f, 3, 4096, 8192)); r("shorten", sys(77, f, 5000)); sys(NR_close, f); nl();
	put("a file to swap to:"); r("swapon", sys(167, "/new/swap", 0)); r("swapoff", sys(168, "/new/swap")); nl(); quit(0);
}

/* ---- a group whose disk has a latency to keep */
static void latency(void)
{
	static char s[64]; i64 n, f, i; u8 *p = map(-1, 65536, 0x22);
	put("latency:"); r("io", fput("/sys/fs/cgroup/cgroup.subtree_control", "+io")); r("a group", sys(NR_mkdir, "/sys/fs/cgroup/kd", 0755)); n = fget("/sys/block/vda/dev"); copy(s, big, n - 1); copy(s + n - 1, " target=100", 12); r("keep", fput("/sys/fs/cgroup/kd/io.latency", s) > 0);
	r("enter", fput("/sys/fs/cgroup/kd/cgroup.procs", "0")); f = open("/dev/vda", RDONLY | 040000, 0); for (n = i = 0; i < 64; i++) n += sys(NR_read, f, p, 65536); r("read", n); sys(NR_close, f); yes("told", fget("/sys/fs/cgroup/kd/io.stat") > 0); r("leave", fput("/sys/fs/cgroup/cgroup.procs", "0")); r("away", sys(84, "/sys/fs/cgroup/kd")); nl();
}

/* ---- devices of a program's own: packets that go from one to the other, a bridge */
static u32 total(const u8 *p, u32 n, u32 s) { u32 i; for (i = 0; i < n; i++) s += i & 1 ? p[i] : p[i] << 8; while (s >> 16) s = (s & 65535) + (s >> 16); return s; }
static void sum(u8 *at, u32 s) { s = ~s; at[0] = s >> 8; at[1] = s; }
static i64 device(const char *named, u32 kind, u32 addr)
{
	i64 f = open("/dev/net/tun", RDWR | NONBLOCK, 0), s = sys(NR_socket, 2, 2, 0), e;
	zero(z, 64); copy(z, named, length(named)); ((u16 *)z)[8] = kind | 0x1000; e = sys(NR_ioctl, f, 0x400454ca, z); r(named, f < 0 ? f : e);
	if (addr) { zero(z + 2, 16); ((u16 *)z)[8] = 2; ((u32 *)z)[5] = addr; r("address", sys(NR_ioctl, s, 0x8916, z)); ((u32 *)z)[5] = 0x00ffffff; r("mask", sys(NR_ioctl, s, 0x891c, z)); }
	sys(NR_ioctl, s, 0x8913, z); ((u16 *)z)[8] |= 1; r("up", sys(NR_ioctl, s, 0x8914, z)); sys(NR_close, s);
	return f;
}
static i64 next(i64 f, u32 at, u32 want)        /* the next packet whose byte AT is WANT, into big: its length, or 0 when none comes in 2 seconds */
{
	struct pollfd p = { f, 1, 0 }; i64 n; u32 i;
	for (i = 0; i < 200; i++) { if (sys(NR_poll, &p, 1, 2000) != 1) return 0; n = sys(NR_read, f, big, 4096); if (n > (i64)at && big[at] == want) return n; }
	return 0;
}
static u32 packet(u8 *p, u32 from, u32 to, u8 ttl, u8 proto, u32 n)     /* an IPv4 head over N bytes; addresses as the machine holds them */
{
	zero(p, 20); p[0] = 0x45; p[2] = (n + 20) >> 8; p[3] = n + 20; p[8] = ttl; p[9] = proto; *(u32 *)(p + 12) = from; *(u32 *)(p + 16) = to; sum(p + 10, total(p, 20, 0));
	return n + 20;
}
static void tuns(void)
{
	i64 a, b, s; u32 n, i; u8 *p = buf.b;
	put("two devices:"); fput("/proc/sys/net/ipv6/conf/default/disable_ipv6", "1"); r("forward", fput("/proc/sys/net/ipv4/ip_forward", "1")); a = device("kd0", 1, 0x0100010a); b = device("kd1", 1, 0x0100020a); nl();
	put("forwarded:"); zero(p, 64); p[20] = 5; p[22] = 6; p[25] = 16; copy(p + 28, "a packet", 8); n = packet(p, 0x0200010a, 0x0200020a, 9, 17, 16); r("in", sys(NR_write, a, p, n)); r("out", next(b, 0, 0x45)); r("hops left", big[8]); r("sum", total(big, 20, 0)); yes("the same", equal(big + 20, p + 20, 16));
	n = packet(p, 0x0200010a, 0x0200020a, 1, 17, 16); r("no hop left, in", sys(NR_write, a, p, n)); r("back", next(a, 9, 1)); r("type", big[20]);
	n = packet(p, 0x0200010a, 0x0200090a, 9, 17, 16); r("no way, in", sys(NR_write, a, p, n)); r("back", next(a, 9, 1)); r("type", big[20]);
	zero(p, 64); p[20] = 8; copy(p + 28, "an echo.", 8); sum(p + 22, total(p + 20, 16, 0)); n = packet(p, 0x0200010a, 0x0100010a, 9, 1, 16); r("an echo, in", sys(NR_write, a, p, n)); r("back", next(a, 9, 1)); r("type", big[20]); nl();
	put("ways asked:"); nls = sys(NR_socket, 16, 3, 0); for (i = 0; i < 4; i++) { static const u8 pr[] = { 6, 17, 1, 99 }; u32 to = 0x0200020a; zero(req, 64); req[16] = 2; req[17] = 32; each(pr[i], ask(26, 0, attr(attr(28, 1, &to, 4), 27, pr + i, 1))); } nl();
	put("a bridge:"); s = sys(NR_socket, 2, 2, 0); r("make", sys(NR_ioctl, s, 0x89a0, "kdbr\0\0\0\0\0\0\0\0\0\0\0")); a = device("kd2", 2, 0); b = device("kd3", 2, 0);
	for (i = 2; i < 4; i++) { zero(z, 64); copy(z, i == 2 ? "kd2" : "kd3", 3); sys(NR_ioctl, s, 0x8933, z); n = ((u32 *)z)[4]; zero(z, 64); copy(z, "kdbr", 4); ((u32 *)z)[4] = n; r("a port", sys(NR_ioctl, s, 0x89a2, z)); }
	zero(z, 64); copy(z, "kdbr", 4); ((u16 *)z)[8] = 1; r("up", sys(NR_ioctl, s, 0x8914, z)); r("asks", fput("/sys/class/net/kdbr/bridge/multicast_snooping", "1")); nl();
	put("frames:"); zero(p, 128); for (i = 0; i < 6; i++) p[i] = 255; copy(p + 6, "\2kd-02", 6); p[12] = 0x88; p[13] = 0xb5; copy(p + 14, "to all", 6); r("in", sys(NR_write, a, p, 60)); r("out", next(b, 13, 0xb5)); yes("the same", equal(big, p, 60));
	copy(p, "\1\0\136\1\1\1", 6); p[12] = 8; p[13] = 0; zero(p + 14, 80); p[34] = 0x16; copy(p + 38, "\357\1\1\1", 4); sum(p + 36, total(p + 34, 8, 0)); packet(p + 14, 0x0200030a, 0x010101ef, 1, 2, 8); r("a group joined, 4", sys(NR_write, a, p, 60));
	copy(p, "\63\63\377\0\0\11", 6); p[12] = 0x86; p[13] = 0xdd; zero(p + 14, 90); p[14] = 0x60; p[19] = 32; p[20] = 0; p[21] = 1; p[22] = 0xfe; p[23] = 0x80; p[37] = 2; p[38] = 0xff; p[39] = 2; p[51] = 0xff; p[53] = 9;
	p[54] = 58; copy(p + 56, "\5\2\0\0\1", 5); p[62] = 131; copy(p + 70, p + 38, 16); sum(p + 64, total(p + 62, 24, total(p + 22, 32, 24 + 58))); r("a group joined, 6", sys(NR_write, a, p, 86));
	zero(req, 64); req[16] = 7; r("groups", ask(86, 0x300, 24)); r("the table's bytes", first[0] | first[1] << 8); sys(NR_close, nls); zero(z, 64); copy(z, "kdbr", 4); r("down", sys(NR_ioctl, s, 0x8914, z)); r("away", sys(NR_ioctl, s, 0x89a1, "kdbr\0\0\0\0\0\0\0\0\0\0\0")); sys(NR_close, a); sys(NR_close, b); sys(NR_close, s); nl();
}

/* ---- packets under a key between this machine and itself */
struct xsel { u8 daddr[16], saddr[16]; u16 dport, dmask, sport, smask, family; u8 dlen, slen, proto; i32 ifindex; u32 user; };
struct xid { u8 daddr[16]; u32 spi; u8 proto; };
struct xsa { struct xsel sel; struct xid id; u8 saddr[16]; u64 lft[8], cur[4]; u32 stats[3], seq, reqid; u16 family; u8 mode, window, flags; };
struct xpol { struct xsel sel; u64 lft[8], cur[4]; u32 priority, index; u8 dir, action, flags, share; };
struct xtmpl { struct xid id; u16 family; u8 saddr[16]; u32 reqid; u8 mode, share, optional; u32 aalgos, ealgos, calgos; };
static void xfrm(void)
{
	static struct xsa sa; static struct xpol pol; static struct xtmpl t; static struct { char name[64]; u32 bits; u8 key[32]; } a; u32 v6, i, dir; u8 me[16]; i64 at;
	lo(0); r("on the loopback device too", fput("/proc/sys/net/ipv4/conf/lo/disable_xfrm", "0")); r("and judged", fput("/proc/sys/net/ipv4/conf/lo/disable_policy", "0")); nl();
	nls = sys(NR_socket, 16, 3, 6);
	for (v6 = 0; v6 < 2; v6++) {
		zero(me, 16); if (v6) me[15] = 1; else { me[0] = 127; me[3] = 1; }
		put(v6 ? "a key, 6:" : "a key, 4:");
		zero(&sa, sizeof sa); copy(sa.id.daddr, me, 16); copy(sa.saddr, me, 16); sa.id.spi = 0x00010000; sa.id.proto = 50; for (i = 0; i < 4; i++) sa.lft[i] = ~0ul; sa.reqid = 7; sa.family = v6 ? 10 : 2; sa.window = 32; sa.sel.family = sa.family;
		copy(req + 16, &sa, sizeof sa); at = 16 + sizeof sa;
		zero(&a, sizeof a); copy(a.name, "hmac(sha256)", 12); a.bits = 256; for (i = 0; i < 32; i++) a.key[i] = i; at = attr(at, 1, &a, 68 + 32);
		zero(&a, sizeof a); copy(a.name, "cbc(aes)", 8); a.bits = 128; copy(a.key, akey, 16); at = attr(at, 2, &a, 68 + 16);
		r("told", ask(16, 0x400, at)); copy(req + 16, &sa, sizeof sa); r("without one", ask(16, 0x400, 16 + sizeof sa));
		for (dir = 0; dir < 2; dir++) {
			zero(&pol, sizeof pol); copy(pol.sel.daddr, me, 16); copy(pol.sel.saddr, me, 16); pol.sel.family = sa.family; pol.sel.dlen = pol.sel.slen = v6 ? 128 : 32; pol.sel.proto = 17; for (i = 0; i < 4; i++) pol.lft[i] = ~0ul; pol.dir = !dir;
			zero(&t, sizeof t); copy(t.id.daddr, me, 16); t.id.proto = 50; copy(t.saddr, me, 16); t.family = sa.family; t.reqid = 7; t.aalgos = t.ealgos = t.calgos = ~0u;
			copy(req + 16, &pol, sizeof pol); r(dir ? "in" : "out", ask(19, 0x400, attr(16 + sizeof pol, 5, &t, sizeof t)));
		}
		nl(); datagrams(v6, 5040 + v6);
		put("the key's:"); zero(req + 16, 64); r("keys", ask(18, 0x300, 16)); { struct xsa *s = (struct xsa *)(first + 16); yes("used", s->cur[1] > 0); r("refused", s->stats[1] + s->stats[2]); } zero(req + 16, 64); r("policies", ask(21, 0x300, 16));
		zero(req + 16, 64); r("policies away", ask(29, 0, 16)); zero(req + 16, 64); req[16] = 50; r("keys away", ask(28, 0, 17)); nl();
	}
	sys(NR_close, nls);
}
