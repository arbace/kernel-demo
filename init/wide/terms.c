/* Terminals: drivers/tty/tty_io, n_tty, tty_ioctl, tty_ldisc, tty_ldsem, tty_jobctrl, tty_buffer, pty, fs/devpts, the serial port's, and the screens (vt, keyboard, consolemap, selection). */
#include "abi.h"

static u8 buf[8192];
static struct thread th[2];
struct termios { u32 in, out, c, l; u8 line, cc[19]; };
struct termios2 { struct termios t; u32 ispeed, ospeed; };
enum { TCGETS = 0x5401, TCSETS, TCSETSW, TCSETSF, TCSBRK = 0x5409, TCXONC, TCFLSH, SCTTY = 0x540e, GPGRP = 0x540f, SPGRP, OUTQ, STI, GWINSZ, SWINSZ, INQ = 0x541b, SETD = 0x5423, NOTTY = 0x5422, GETSID = 0x5429 };
static i64 m, t;                       /* the one who writes the keys, and the terminal */
static i64 keys(const char *w) { return sys(write, m, w, length(w)); }
static i64 got(i64 f) { i64 n; memset(buf, 0, 200); n = sys(read, f, buf, 150); return n; }
/* what came, as text: what isn't a letter by its number */
static void show(const char *w, i64 n) { i64 i; s(w); s(": "); num(n); s(" \""); for (i = 0; i < n && i < 150; i++) { if (buf[i] >= ' ' && buf[i] < 127) put(buf[i]); else put('<'), num(buf[i]), put('>'); } put('"'); end(); }
static i64 pair(void)
{
	i32 n = 0, zero = 0;
	char nm[24] = "/dev/pts/";
	m = file("/dev/ptmx", RDWR | NOCTTY | NONBLOCK);
	if (m < 0) m = file("/dev/pts/ptmx", RDWR | NOCTTY | NONBLOCK);
	sys(ioctl, m, 0x80045430, &n); sys(ioctl, m, 0x40045431, &zero);
	number_in(nm + 9, n); t = file(nm, RDWR | NOCTTY);
	return ok(t);
}
static struct termios as; static void mode(u32 in, u32 out, u32 l) { as.in = in; as.out = out; as.l = l; sys(ioctl, t, TCSETS, &as); }
static i64 reads(i64 f) { i64 r = got(f); return r; }
static i64 late_keys(i64 x) { (void)x; nap(20); return keys("z"); }
void terminals(void)
{
	static i64 r;
	i64 k, p;
	struct termios lk;
	i32 n;
	static struct { u16 r, c, x, y; } w = { 30, 90, 0, 0 }, w2;
	sys(unshare, 0x20000); sys(mkdir, "/dev/pts", 0755);
	tell("devpts: mounted, a pair, locked, another", sys(mount, "devpts", "/dev/pts", "devpts", 0, "newinstance,ptmxmode=0666,mode=620,gid=5"), pair(), ({ i32 one = 1; sys(ioctl, m, 0x40045431, &one); n = 9; sys(ioctl, m, 0x80045430, &n); char nm[24] = "/dev/pts/"; number_in(nm + 9, n); file(nm, RDWR | NOCTTY); }), ({ i32 z = 0; sys(ioctl, m, 0x40045431, &z); n = -1; sys(ioctl, m, 0x80045439, &n); (i64)n; }));
	tell("  opened by its other half; a word of the mount told", ok(shut(sys(ioctl, m, 0x5441, RDWR | NOCTTY))), (read_all("/proc/self/mounts"), times("gid=5,mode=620,ptmxmode=666")));
	tell("its settings: asked, input, output, own", sys(ioctl, t, TCGETS, &as), as.in, as.out, as.l);
	/* a line at a time */
	keys("ab"); tell("not a whole line: waiting", ({ i32 q; sys(ioctl, t, INQ, &q); (i64)q; })); keys("c\n"); r = got(t); show("a line", r); r = got(m); show("  shown again", r);
	keys("abc\x7f" "d\n"); r = got(t); show("a letter taken back", r); r = got(m); show("  shown", r);
	keys("one two\x17" "three\x15" "four\n"); r = got(t); show("a word, a line taken back", r); r = got(m); show("  shown", r);
	keys("x\x16\x03y\x12\n"); r = got(t); show("taken as it is; shown once more", r); r = got(m); show("  shown", r);
	keys("no end\x04"); r = got(t); show("sent without its end", r); keys("\x04"); r = got(t); show("the end of all", r); got(m);
	keys("\ttab\x7f\x7f\x7f\x7f\n"); got(t); r = got(m); show("a tab taken back, shown", r);
	{ static char lng[5000]; memset(lng, 'l', 4999); k = 0; { i64 a = 0; while (a < 4999 && (r = sys(write, m, lng + a, 4999 - a)) > 0) { a += r; nap(1); while (sys(read, m, buf, 4096) > 0) ; } } sys(write, m, "\n", 1); nap(2); while ((r = sys(read, t, buf, 1000)) == 1000) k += r; tell("a line too long: what is left of it", k + r); while (sys(read, m, buf, 4096) > 0) ; }
	/* its other settings */
	mode(0x100 | 0x20 | 0x200 | 0x40, 5, 0x8a3b); keys("Up\nDOWN\r"); r = got(t); show("capitals made small, one end for the other", r); r = got(m); show("  shown", r);
	sys(write, t, "a\tb\nc\r", 6); r = got(m); show("written: an end as two", r); mode(0x500, 1 | 4 | 0x1800 | 2, 0x8a3b); sys(write, t, "a\tb\nc", 5); r = got(m); show("  tabs as blanks, small made capitals", r); mode(0x500, 1 | 8 | 0x10 | 0x20, 0x8a3b); sys(write, t, "\ra\rb\n", 5); r = got(m); show("  returns otherwise", r);
	mode(0, 0, 0); as.cc[6] = 3; as.cc[5] = 0; sys(ioctl, t, TCSETSW, &as); keys("abcd"); r = got(t); show("raw, at least three", r); as.cc[6] = 0; as.cc[5] = 1; sys(ioctl, t, TCSETSF, &as); tell("  a tenth of a second at most", sys(read, t, buf, 9)); start_thread(&th[0], late_keys, 0); tell("  a key within it", sys(read, t, buf, 9), gone(&th[0])); as.cc[6] = 5; as.cc[5] = 1; sys(ioctl, t, TCSETS, &as); keys("q"); tell("  five, or a pause", sys(read, t, buf, 9)); as.cc[6] = 1; as.cc[5] = 0; sys(ioctl, t, TCSETS, &as);
	{ struct { i32 fd; u16 a, b; } z[2] = { { (i32)t, 1, 0 }, { (i32)m, 4, 0 } }; k = sys(poll, z, 2, 0); keys("p"); r = sys(poll, z, 2, 100); tell("asked: ready to read, to write; before, after a key", k, r, z[0].b, z[1].b); got(t); }
	start_thread(&th[0], reads, t); nap(15); keys("late"); tell("a reader that waits", gone(&th[0]), th[0].result);
	mode(0x500, 5, 0x8a3b); keys("thrown away"); tell("thrown away: in, out, both, what isn't", sys(ioctl, t, TCFLSH, 0), sys(ioctl, t, TCFLSH, 1), sys(ioctl, t, TCFLSH, 2), sys(ioctl, t, TCFLSH, 7), ({ i32 q; sys(ioctl, t, INQ, &q); (i64)q; })); while (sys(read, m, buf, 4096) > 0) ;
	/* held and let go */
	r = sys(ioctl, t, TCXONC, 0); start_thread(&th[0], ({ i64 c(i64 x) { return sys(write, t, "held", x); } c; }), 4); nap(15); k = got(m); { i64 a = sys(ioctl, t, TCXONC, 1); i64 b = gone(&th[0]); tell("held: nothing comes; let go: comes; what isn't", r, k, a, b, got(m), sys(ioctl, t, TCXONC, 9)); }
	keys("\x13"); UNTIL(({ struct { i32 fd; u16 a, b; } z = { (i32)t, 4, 0 }; !sys(poll, &z, 1, 0); }), 1000); start_thread(&th[0], ({ i64 c(i64 x) { return sys(write, t, "keys", x); } c; }), 4); nap(15); k = got(m); keys("\x11"); tell("  by its keys", k, gone(&th[0]), got(m)); tell("  the other side held: off, on", sys(ioctl, t, TCXONC, 2), got(m), sys(ioctl, t, TCXONC, 3), got(m));
	i32 one = 1; r = sys(ioctl, m, 0x5420, &one); buf[0] = 9; keys("k\n"); got(t); k = got(m); tell("as packets: set, a first byte that tells", r, k, buf[0]); sys(ioctl, t, TCFLSH, 2); k = got(m); tell("  thrown away told", k, buf[0]); one = 0; sys(ioctl, m, 0x5420, &one); while (sys(read, m, buf, 4096) > 0) ;
	/* its size, speeds, disciplines */
	on(WINCH, comes, SIGINFO); r = sys(ioctl, m, SWINSZ, &w); memset(&w2, 0, 8); k = sys(ioctl, t, GWINSZ, &w2); tell("its size: set, told", r, k, w2.r, w2.c);
	{ struct termios2 a; r = sys(ioctl, t, 0x802c542a, &a); a.t.c = (a.t.c & ~0x100fu) | 0x1000; a.ispeed = a.ospeed = 12345; k = sys(ioctl, t, 0x402c542b, &a); sys(ioctl, t, 0x802c542a, &a); tell("a speed of its choice: asked, set, told", r, k, a.ospeed); }
	{ struct { u16 in, out, c, l; u8 line, cc[9]; } o; r = sys(ioctl, t, 0x5405, &o); k = sys(ioctl, t, 0x5406, &o); tell("the settings of old: asked, set, its discipline, softly", r, k, ({ i32 d = 9; sys(ioctl, t, 0x5424, &d) * 10 + d; }), ({ i32 q = 1; sys(ioctl, t, 0x541a, &q); }), ({ i32 q = 9; sys(ioctl, t, 0x5419, &q); (i64)q; })); }
	{ i32 d = 27; r = sys(ioctl, t, SETD, &d); d = 99; k = sys(ioctl, t, SETD, &d); d = 0; tell("another discipline: none of all, one that isn't, back", r, k, sys(ioctl, t, SETD, &d)); }
	tell("alone: set, opened again, told, given up", sys(ioctl, t, 0x540c), ({ i64 q = sys(fork); if (!q) { sys(setresuid, 7, 7, 7); done(-sys(ioctl, m, 0x5441, RDWR | NOCTTY)); } state(q, 0) >> 8; }), ({ i32 q = 0; sys(ioctl, t, 0x80045440, &q); (i64)q; }), sys(ioctl, t, 0x540d));
	tell("locks on its settings: asked, set; a break, a request that isn't; lines of a modem; a key put in", sys(ioctl, t, 0x5456, &lk), sys(ioctl, t, 0x5457, &lk), sys(ioctl, t, 0x5425, 0), sys(ioctl, t, 0x5480, 0), sys(ioctl, t, 0x5415, &n), sys(ioctl, t, STI, "a"));
	/* the terminal of a session */
	p = child(({ void c(void) {
		i64 a, b, j;
		i32 g = 0;
		sys(setsid); on(INT, comes, SIGINFO); on(QUIT, comes, SIGINFO); on(HUP, comes, SIGINFO); on(CONT, comes, SIGINFO); on(WINCH, comes, SIGINFO); on(TTOU, comes, SIGINFO);
		a = sys(ioctl, t, SCTTY, 0); b = sys(ioctl, t, GPGRP, &g); j = file("/dev/tty", RDWR); tell("a session's own: taken, its group, by name, its session", a, L(g == sys(getpid)), ok(j), ({ sys(ioctl, t, GETSID, &g); L(g == sys(getpid)); })); (void)b;
		mode(0x500, 5, 0x8a3b); came = 0; keys("\x03"); UNTIL(came, 500); tell("  by its keys: interrupted", came, came_sig); came = 0; keys("\x1c"); UNTIL(came, 500); tell("  quit", came, came_sig); came = 0; w.r = 31; sys(ioctl, m, SWINSZ, &w); UNTIL(came, 500); tell("  its size", came, came_sig); r = got(m); show("  shown", r);
		came = 0; tell("  a signal sent through it", ({ i32 q = INT; sys(ioctl, m, 0x40045436, q); }), L(UNTIL(came, 500)), came_sig);
		b = sys(fork); if (!b) { sys(setpgid, 0, 0); on(TTOU, 0, 0); on(TTIN, 0, 0); on(CONT, 0, 0); sys(read, t, buf, 1); as.l |= 0x100; done(14); }
		s("  a read behind the scenes: "); how(state(b, 2)); keys("r\n"); g = (i32)b; sys(ioctl, t, SPGRP, &g); sys(kill, -b, CONT); s("; brought to the front: "); how(state(b, 0)); end(); got(m);
		mask(0, BIT(TTOU)); g = (i32)sys(getpid); a = sys(ioctl, t, SPGRP, &g); mask(1, BIT(TTOU)); tell("  the front taken again; a group that isn't", a, ({ g = 99999; sys(ioctl, t, SPGRP, &g); }));
		mode(0x500, 5, 0x8a3b | 0x100); b = sys(fork); if (!b) { sys(setpgid, 0, 0); on(TTOU, 0, 0); sys(write, t, "x", 1); done(15); } s("  a write behind: "); how(state(b, 2)); sys(kill, b, KILL); state(b, 0); end();
		came = 0; keys("\x1a"); s("  nobody to stop: "); num(sys(kill, sys(getpid), 0)); end();
		came = 0; a = sys(vhangup); UNTIL(came, 500); tell("  hung up: told, read, written, asked, a new one", a, L(came > 0), sys(read, t, buf, 9), sys(write, t, "x", 1), sys(ioctl, t, TCGETS, &as), ok(file("/dev/tty", RDWR)));
		{ struct { i32 fd; u16 a, b; } z = { (i32)t, 1, 0 }; tell("  waited for", sys(poll, &z, 1, 0), z.b); }
		} c; })); state(p, 0);
	r = got(m); tell("its other half after that", r); { struct { i32 fd; u16 a, b; } z = { (i32)m, 1, 0 }; tell("  waited for", sys(poll, &z, 1, 0), z.b); } shut(t); shut(m);
	pair(); p = child(({ void c(void) { shut(m); sys(setsid); sys(ioctl, t, SCTTY, 0); for (;;) sys(pause); } c; })); nap(20); shut(t); shut(m); end_of("the one who writes goes: the session's first is told", state(p, 0));
	pair(); p = child(({ void c(void) { sys(setsid); sys(ioctl, t, SCTTY, 0); on(HUP, 0, 0); tell("the session gives it up", sys(ioctl, t, NOTTY), ok(file("/dev/tty", RDWR))); } c; })); state(p, 0);
	on(IO, comes, SIGINFO); came = 0; sys(fcntl, t, 8, sys(getpid)); sys(fcntl, t, 4, 020000); keys("s\n"); tell("a key told by a signal", L(UNTIL(came, 500)), came_sig); shut(t); shut(m);
	for (k = 0; k < 40; k++) { if (pair() != 1) break; } tell("forty pairs", k); tell("  how many there may be, are", L(read_all("/proc/sys/kernel/pty/max") > 0), read_all("/proc/sys/kernel/pty/nr") > 0 ? L(text[0] - '0') * 10 + text[1] - '0' : -1); for (k = 3; k < 100; k++) sys(close, k);
	tell("the drivers, the disciplines, the consoles", L(read_all("/proc/tty/drivers") > 0) + times("pty_slave"), L(read_all("/proc/tty/ldiscs") > 0), times("n_tty"), read_all("/proc/consoles") > 0 ? times("ttyS0") : -1, L(read_all("/sys/class/tty/console/active") > 0), times("ttyS0"));
}

void port(void)
{
	struct termios a;
	struct termios2 b;
	u32 c[4] = { 0 }, ser[18];
	i64 f = file("/dev/ttyS0", RDWR | NOCTTY | NONBLOCK), g, r;
	i32 q = 0;
	tell("the port: opened, asked, its line's state, what waits to go", ok(f), sys(ioctl, f, TCGETS, &a), ({ i64 e = sys(ioctl, f, 0x5459, &q); e; }), q & 1, sys(ioctl, f, OUTQ, &q));
	sys(ioctl, f, TCSBRK, 1); r = sys(ioctl, f, TCSETSW, &a); a.c = (a.c & ~0x30u) | 0x20 | 0x100 | 0x40; g = sys(ioctl, f, TCSETSW, &a); sys(ioctl, f, TCGETS, &a); a.c = (a.c & ~0x170u) | 0x30; sys(ioctl, f, TCSETSW, &a); tell("  its settings: the same, seven bits with a parity and two ends, back", r, g, sys(ioctl, f, TCSETSW, &a));
	tell("  the modem's lines: told, set, on, off", sys(ioctl, f, 0x5415, &q), sys(ioctl, f, 0x5418, &q), ({ i32 z = 2; sys(ioctl, f, 0x5416, &z); }), ({ i32 z = 2; sys(ioctl, f, 0x5417, &z); }));
	tell("  how often what came: asked, its errors; a break on, off; held, let go", sys(ioctl, f, 0x545d, c), 0, sys(ioctl, f, 0x5427), sys(ioctl, f, 0x5428), sys(ioctl, f, TCXONC, 0), sys(ioctl, f, TCXONC, 1), sys(ioctl, f, TCFLSH, 0));
	r = sys(ioctl, f, 0x802c542a, &b); g = b.ospeed; b.t.c = (b.t.c & ~0x100fu) | 15; tell("  its speed: asked, set, told, back", r, sys(ioctl, f, 0x402c542d, &b), ({ sys(ioctl, f, 0x802c542a, &b); (i64)b.ospeed; }), ({ b.t.c = (b.t.c & ~0x100fu) | 0x1000; b.ispeed = b.ospeed = (u32)g; sys(ioctl, f, 0x402c542d, &b); }));
	r = sys(ioctl, f, 0x541e, ser); tell("  what the port is: asked, its place, the same set; a wait for its lines refused", r, ser[2], sys(ioctl, f, 0x541f, ser), ({ struct { u32 fl, u, h; u32 p[5]; } rs; sys(ioctl, f, 0x542e, &rs); }));
	tell("  waited for", ({ struct { i32 fd; u16 a, b; } z = { (i32)f, 5, 0 }; sys(poll, &z, 1, 0) * 100 + z.b; }), sys(read, f, buf, 9)); shut(f);
	for (r = g = 0; r < 4; r++) { static const char *w[] = { "/sys/class/tty/ttyS0/type", "/sys/class/tty/ttyS0/line", "/sys/class/tty/ttyS0/rx_trig_bytes", "/sys/class/tty/ttyS0/custom_divisor" }; g = g * 2 + (read_all(w[r]) > 0); } tell("  its files", g, say("/sys/class/tty/ttyS0/rx_trig_bytes", "8"), say("/sys/class/tty/ttyS0/rx_trig_bytes", "14"), L(read_all("/proc/tty/driver/serial") > 0), times("0: uart:"));
	f = file("/dev/ttyS3", RDWR | NOCTTY | NONBLOCK); tell("one that has no port", f < 0 ? f : (r = sys(ioctl, f, TCGETS, &a), sys(write, f, "x", 1))); (void)r; shut(f);
}

/* ---- screens and keys; the keyboard's own events come from the program input.c */
static i64 v; static u32 cell(i64 g, i64 n) { u32 c = 0; sys(pread, g, &c, 4, n * 4); return c; }
static i64 draw(const char *w) { return sys(write, v, w, length(w)); }
static i64 answer(void) { i64 n; nap(3); memset(buf, 0, 60); n = sys(read, v, buf, 59); return n; }
void screens(void)
{
	i64 g, h, r, k, cols, p;
	i32 q;
	struct { u16 r, c, x, y; } w;
	struct termios a;
	v = file("/dev/tty2", RDWR | NOCTTY | NONBLOCK); g = file("/dev/vcsu2", RDONLY); h = file("/dev/vcsa2", RDWR);
	tell("a screen: opened, its letters, its colours", ok(v), ok(g), ok(h)); if (v < 0) return;
	sys(ioctl, v, GWINSZ, &w); cols = w.c; tell("  rows, columns", w.r, w.c);
	draw("\033c\033[2J\033[Habc\033[5;10HX\033[A\033[2DY\033[BZ\033[3CW"); tell("the place moved: letters", cell(g, 0), cell(g, 4 * cols + 9), cell(g, 3 * cols + 8), cell(g, 4 * cols + 9 + 0), cell(g, 4 * cols + 13));
	draw("\033[H0123456789\033[1;3H\033[2P"); r = cell(g, 2); draw("\033[2@"); k = cell(g, 2); draw("\033[3X"); tell("  two taken out, two put in, three wiped", r, k, cell(g, 5), cell(g, 4), cell(g, 7)); draw("\033[1;4H\033[K\033[1;2H\033[1K"); tell("  to the line's end, from its start", cell(g, 0), cell(g, 2), cell(g, 9));
	draw("\033[H1\r\n2\r\n3\r\n4\033[1;1H\033[L"); r = cell(g, 0); draw("\033[M"); tell("  a line put in, taken out", r, cell(g, 0), cell(g, cols)); draw("\033[2;3r\033[2;1H\033D\033D"); r = cell(g, cols); draw("\033M\033M\033M"); tell("  rolled in a region", r, cell(g, 3 * cols), cell(g, cols)); draw("\033[r\033[J");
	draw("\033[H\033[1;4;5;7;31;42mA\033[0;2;3;21;38;5;200mB\033[0;38;2;10;200;30;48;5;17mC\033[0;27;24;25;22;39;49;91;104mD\033[m"); for (k = 0, s("  colours:"); k < 4; k++) { u16 c = 0; sys(pread, h, &c, 2, 4 + 2 * k); put(' '); num(c >> 8); } end();
	draw("\033[H\033(0lqk\033(B\033)0\016x\017y"); tell("  another set of letters", cell(g, 0), cell(g, 1), cell(g, 3), cell(g, 4)); draw("\033%@\033[H\344\033%G\033[1;2H\303\244\342\202\254\360\237\230\200\377!"); tell("  one byte or several", cell(g, 0), cell(g, 1), cell(g, 2), cell(g, 3)); draw("\033[?7l\033[1;999Hab\033[?7h"); tell("  no new line at the edge", cell(g, cols - 1), cell(g, cols)); draw("\033[4h\033[HI\033[4l"); tell("  letters put between", cell(g, 0));
	sys(ioctl, v, TCGETS, &a); a.l = 0; a.cc[6] = 0; sys(ioctl, v, TCSETS, &a); draw("\033[3;4H\033[6n"); r = answer(); { i64 n = r; s("  where it is, asked: "); num(n); for (k = 1; k < n; k++) put(buf[k]); draw("\033[5n"); n = answer(); s("; well: "); num(n); for (k = 1; k < n; k++) put(buf[k]); draw("\033[c"); n = answer(); s("; what it is: "); num(n); for (k = 1; k < n; k++) put(buf[k]); draw("\033Z"); s("; "); num(answer()); end(); }
	draw("\0337\033[9;9H\0338!"); tell("  its place kept", cell(g, 2 * cols + 3)); draw("\033[3g\033[1;5H\033H\033[H\tT\033[Z\033[20h\033[20l"); tell("  a stop for tabs", cell(g, 4)); draw("\033[?25l\033[?25h\033[?6h\033[?6l\033[?1h\033[?1l\033[?5h\033[?5l\033[?9h\033[?1000h\033[?1000l\033[7l\033[7h\033]P1ff0000\033]R"); draw("\033#8"); tell("  filled with E", cell(g, 0), cell(g, 5 * cols + 5)); draw("\033c\033]0;t\007"); tell("  as at first", cell(g, 0)); draw("\033[1;1]\033[10;500]\033[11;50]\033[9;0]\033[14;0]\033[13]\033[?17;0;64c\033[3J");
	{ u8 e[8]; r = sys(pread, h, e, 4, 0); e[2] = 3; e[3] = 2; k = sys(pwrite, h, e, 4, 0); tell("  by its file: rows, columns, the place set, a letter put in, by its number", r, e[0], e[1], k, ({ u16 c = 0x4100 | 'q'; sys(pwrite, h, &c, 2, 4); }), cell(g, 0), ({ i64 u = file("/dev/vcsu2", RDWR), x; u32 c = 0x41; x = sys(pwrite, u, &c, 4, 4); shut(u); x; }), sys(lseek, h, 0, 2) == 4 + 2 * w.r * w.c); }
	/* its requests */
	{ struct { u16 act, sig, st; } z; r = sys(ioctl, v, 0x5603, &z); k = z.act; } tell("which is in front; another brought: asked, waited; one that isn't; a free one", r, k, sys(ioctl, v, 0x5606, 2), sys(ioctl, v, 0x5607, 2), sys(ioctl, v, 0x5606, 99), sys(ioctl, v, 0x5600, &q), ({ struct { u16 act, sig, st; } z; sys(ioctl, v, 0x5603, &z); (i64)z.act; }));
	{ u8 md[8] = { 1, 0, USR1, 0, USR2, 0, 0, 0 }, o[8]; on(USR1, comes, SIGINFO); on(USR2, comes, SIGINFO); r = sys(ioctl, v, 0x5601, o); k = sys(ioctl, v, 0x5602, md); came = 0; p = sys(ioctl, v, 0x5606, 1); UNTIL(came, 500); tell("  one who is asked to let it go: before, set, asked, told, refuses, lets go", r, k, p, came_sig, sys(ioctl, v, 0x5605, 0), ({ came = 0; sys(ioctl, v, 0x5606, 1); UNTIL(came, 500); sys(ioctl, v, 0x5605, 1); }), sys(ioctl, v, 0x5607, 1)); came = 0; sys(ioctl, v, 0x5606, 2); UNTIL(came, 500); tell("  and is told when it comes back", came_sig, sys(ioctl, v, 0x5605, 2)); md[0] = 0; sys(ioctl, v, 0x5602, md); sys(ioctl, v, 0x5606, 1); sys(ioctl, v, 0x5607, 1); }
	tell("  no change allowed, allowed; its size, a wrong one; one let go", sys(ioctl, v, 0x560b, 0), sys(ioctl, v, 0x5606, 2), sys(ioctl, v, 0x560c, 0), ({ struct { u16 r, c, x; } z = { w.r, w.c, 0 }; sys(ioctl, v, 0x5609, &z); }), ({ struct { u16 r, c, x; } z = { 9, 9, 0 }; sys(ioctl, v, 0x5609, &z); }), ({ i64 f = file("/dev/tty9", RDWR | NOCTTY); shut(f); f = -1; UNTIL(!(f = sys(ioctl, v, 0x5608, 9)), 2000); f; }), sys(ioctl, v, 0x5608, 2));
	tell("the keys: how they come, raw, by number, as letters, what isn't; meta; lights", ({ sys(ioctl, v, 0x4b44, &q); (i64)q; }), sys(ioctl, v, 0x4b45, 0), sys(ioctl, v, 0x4b45, 2), sys(ioctl, v, 0x4b45, 3), sys(ioctl, v, 0x4b45, 77), ({ sys(ioctl, v, 0x4b62, &q); (i64)q; }), sys(ioctl, v, 0x4b63, 3), ({ u8 l = 9; sys(ioctl, v, 0x4b64, &l) * 100 + l; }), sys(ioctl, v, 0x4b65, 2), sys(ioctl, v, 0x4b65, 0), ({ u8 l = 9; sys(ioctl, v, 0x4b31, &l); }), sys(ioctl, v, 0x4b32, 7), sys(ioctl, v, 0x4b32, 0xff));
	{ struct { u8 tb, ix; u16 val; } e = { 0, 30, 0 }; r = sys(ioctl, v, 0x4b46, &e); k = e.val; e.val = 0x0b62; p = sys(ioctl, v, 0x4b47, &e); e.val = 0; sys(ioctl, v, 0x4b46, &e); tell("  a key's meaning: told, set, told, back; a table that isn't", r, k, p, e.val, (e.val = (u16)k, sys(ioctl, v, 0x4b47, &e)), (e.tb = 200, e.ix = 1, e.val = 0x0b62, sys(ioctl, v, 0x4b47, &e)), sys(ioctl, v, 0x4b46, &e)); e.tb = 200; e.ix = 0; e.val = 0x27e; sys(ioctl, v, 0x4b47, &e); }
	{ static struct { u8 n; u8 t[512]; } e; e.n = 0; r = sys(ioctl, v, 0x4b48, &e); s("  what a key says: "); num(r); for (k = 0; e.t[k]; k++) if (e.t[k] > 31) put(e.t[k]); e.n = 0; memcpy(e.t, "\033[[A", 5); s("; set: "); num(sys(ioctl, v, 0x4b49, &e)); end(); }
	{ static struct { u32 n; u8 d[256][3]; } o; static struct { u32 n; u32 d[256][3]; } u; r = sys(ioctl, v, 0x4b4a, &o); k = sys(ioctl, v, 0x4bfa, &u); tell("  letters made of two: told, how many the same, set, set in the new way", r, k, L(o.n == u.n), sys(ioctl, v, 0x4b4b, &o), sys(ioctl, v, 0x4bfb, &u)); }
	{ struct { i32 d, p; } e = { 250, 33 }; u32 c[2] = { 30, 0 }; r = sys(ioctl, v, 0x4b52, &e); k = sys(ioctl, v, 0x4b4c, c); tell("  how fast they repeat, a code of one, a sound, a bell of it", r <= 0, k <= 0, sys(ioctl, v, 0x4b2f, 0), sys(ioctl, v, 0x4b30, 0)); }
	tell("  drawn on or written: told, drawn, back, what isn't", ({ sys(ioctl, v, 0x4b3b, &q); (i64)q; }), sys(ioctl, v, 0x4b3a, 1), sys(ioctl, v, 0x4b3a, 0), sys(ioctl, v, 0x4b3a, 9), ({ u8 z = 0; sys(ioctl, v, 0x4b33, &z) * 100 + z; }));
	{ static u16 un[256]; static u8 old[256]; static struct { u16 n; struct { u16 u, f; } *e; } m_; static struct { u16 u, f; } ent[2048]; r = sys(ioctl, v, 0x4b69, un); k = sys(ioctl, v, 0x4b6a, un); m_.n = 2048; m_.e = (void *)ent; p = sys(ioctl, v, 0x4b66, &m_); tell("  which letter is which: told, set, the old way both, all of them told, wiped, set", r, k, sys(ioctl, v, 0x4b40, old), sys(ioctl, v, 0x4b41, old), p, L(m_.n > 200), sys(ioctl, v, 0x4b68, 0), sys(ioctl, v, 0x4b67, &m_)); }
	{ static u8 f_[512 * 32]; struct { u32 op, fl, w, h, n; void *d; } e = { 1, 0, 8, 32, 512, f_ }; r = sys(ioctl, v, 0x4b72, &e); tell("  the letters' shapes: told or refused, set", r <= 0, e.n >= 256, ({ e.op = 9; sys(ioctl, v, 0x4b72, &e); }) < 0); { static u8 cm[48]; tell("  colours: told, set", sys(ioctl, v, 0x4b70, cm), sys(ioctl, v, 0x4b71, cm)); } }
	{ struct { u8 op, pad; u16 x1, y1, x2, y2, how_; } __attribute__((packed)) e = { 2, 0, 1, 1, 3, 1, 0 }; u8 *z = buf + 1; draw("\033c\033[2J\033[Hpick me"); sys(ioctl, v, 0x5606, 2); sys(ioctl, v, 0x5607, 2); memcpy(z, &e, 0); z[0] = 2; ((u16 *)(void *)(z + 1))[0] = 1; ((u16 *)(void *)(z + 1))[1] = 1; ((u16 *)(void *)(z + 1))[2] = 4; ((u16 *)(void *)(z + 1))[3] = 1; ((u16 *)(void *)(z + 1))[4] = 0; r = sys(ioctl, v, 0x541c, z); buf[0] = 3; k = sys(ioctl, v, 0x541c, buf); nap(3); memset(buf, 0, 20); p = sys(read, v, buf, 19); s("  marked and put in as keys: "); num(r); put(' '); num(k); put(' '); num(p); put(' '); s((char *)buf); end();
	  for (s("  the rest of its own requests:"), k = 6; k < 20; k++) { buf[0] = k; buf[1] = 0; r = k == 14 || k == 4 ? 0 : sys(ioctl, v, 0x541c, buf); put(' '); num(k == 6 || k == 12 || k == 7 ? (r >= 0) : r); } end(); buf[0] = 4; sys(ioctl, v, 0x541c, buf); sys(ioctl, v, 0x5606, 1); sys(ioctl, v, 0x5607, 1); }
	tell("told in /sys: the console's driver, one bound", L(read_all("/sys/class/vtconsole/vtcon0/name") > 0), read_all("/sys/class/vtconsole/vtcon0/bind")); { struct { i32 fd; u16 a, b; } z = { (i32)g, 2, 0 }; r = sys(poll, &z, 1, 0); draw("news"); k = sys(poll, &z, 1, 500); tell("  a change waited for", r, k, z.b); }
	shut(g); shut(h); shut(v);
}
