/* input.c: the first program of the boot with a keyboard and a mouse (plan/INPUT.md; our own writing), on B3's kernel. The monitor's script,
 * init/input.ps2, presses the keys and moves the mouse when a line of this program that it names has gone out; the program looks at the
 * devices in /sys, reads the keys as text from the first virtual terminal, sets what the drivers let one set, takes both devices from
 * their drivers and gives them back. An input device's number is another at each boot (the mouse is probed by a thread of its own, beside
 * the rest), so none is printed. What init.c's header says of the lines and of the printer holds here. */

#define begin begin_b2
#include "init.c"
#undef begin

#define PORT(n, rest) "/sys/devices/platform/i8042/serio" n "/" rest

static char path[256];

static i64 fput(const char *p, const char *s)   /* S written into the file, or the first error */
{
	i64 n = 0, f = open(p, WRONLY, 0);
	if (f < 0) return f;
	while (s[n]) n++;
	n = sys(NR_write, f, s, n);
	sys(NR_close, f);
	return n;
}
static void value(const char *what, const char *p)      /* WHAT and the file's text, its line's end left off */
{
	i64 f = open(p, RDONLY, 0), n;
	name(what);
	if (f < 0) { pnum(f); return; }
	n = sys(NR_read, f, &buf, 1024);
	sys(NR_close, f);
	if (n < 0) { pnum(n); return; }
	while (n && buf.b[n - 1] == '\n') n--;
	buf.b[n] = 0;
	put("'");
	put((char *)buf.b);
	put("'");
}
/* the port's input device's file REST, in path; 0 if the port has none. The device is the one name in the port's directory input */
static const char *of(char port, const char *rest)
{
	static const char dir[] = PORT("0", "input");
	i64 f, n, at = 0, i;
	u64 k = sizeof dir - 1;
	for (i = 0; dir[i]; i++) path[i] = dir[i];
	path[k] = 0;
	path[sizeof PORT("", "") - 2] = port;
	f = open(path, RDONLY | DIRECTORY, 0);
	if (f < 0) return 0;
	n = sys(NR_getdents64, f, big, 65536);
	sys(NR_close, f);
	for (; at < n; at += *(u16 *)(big + at + 16)) {
		u8 *s = big + at + 19;
		if (*s != 'i') continue;
		path[k++] = '/';
		while (*s) path[k++] = (char)*s++;
		path[k++] = '/';
		while (*rest) path[k++] = *rest++;
		path[k] = 0;
		return path;
	}
	return 0;
}
static void field(char port, const char *what) { const char *p = of(port, what); if (p) value(what, p); else { name(what); put("none"); } }
static int has(char port) { return of(port, "") != 0; }
static int waitfor(char port, int there)        /* until the port has an input device, or none: two thousand naps of a millisecond at most */
{
	int i;
	for (i = 0; i < 2000 && has(port) != there; i++) sleep1();
	return has(port) == there;
}
static u64 raised(void)                 /* how often the mouse's line interrupted, from /proc/interrupts */
{
	i64 f = open("/proc/interrupts", RDONLY, 0), n, all = 0;
	u64 v = 0;
	while (all < 65536 && (n = sys(NR_read, f, big + all, 65536 - all)) > 0) all += n;
	sys(NR_close, f);
	for (n = 0; n + 5 < all; n++)
		if ((!n || big[n - 1] == '\n') && same(big + n, "  12:", 5)) {
			for (n += 5; big[n] == ' '; n++) ;
			for (; big[n] >= '0' && big[n] <= '9'; n++) v = v * 10 + big[n] - '0';
			return v;
		}
	return ~0ul;
}

static void port(char n, const char *what)
{
	static const char *const files[] = { "description", "modalias", "id/type", "id/proto", "id/id", "id/extra", "bind_mode", "firmware_id" };
	static const char *const device[] = { "name", "phys", "uniq", "modalias", "properties", "inhibited", "id/bustype", "id/vendor", "id/product",
		"id/version", "capabilities/ev", "capabilities/key", "capabilities/rel", "capabilities/abs", "capabilities/msc", "capabilities/led",
		"capabilities/snd", "capabilities/ff", "capabilities/sw" };
	char p[80];
	u32 i, k;
	put(what);
	put(": port");
	for (i = 0; i < sizeof files / sizeof *files; i++) {
		static const char dir[] = PORT("0", "");
		for (k = 0; dir[k]; k++) p[k] = dir[k];
		p[sizeof PORT("", "") - 2] = n;
		const char *f = files[i];
		while (*f) p[k++] = *f++;
		p[k] = 0;
		value(files[i], p);
	}
	nl();
	put(what);
	put(": input device");
	for (i = 0; i < sizeof device / sizeof *device; i++) field(n, device[i]);
	nl();
}

static i64 tty;
static void typed(const char *what)     /* asks for keys by WHAT's line, and says what the terminal gives: a line, or nothing in half a second */
{
	struct pollfd p = { (i32)tty, 1, 0 };
	i64 n;
	put(what);
	nl();
	n = sys(NR_poll, &p, 1, 500);
	put("  read");
	if (n > 0) n = sys(NR_read, tty, &buf, 200);
	if (n <= 0) { put(" nothing "); pnum(n); nl(); return; }
	buf.b[n] = 0;
	r("bytes", n);
	put(":");
	for (i64 i = 0; i < n; i++) {
		if (buf.b[i] >= ' ' && buf.b[i] < 127) { char c[2] = { (char)buf.b[i], 0 }; put(c); }
		else { put("<"); pnum(buf.b[i]); put(">"); }
	}
	nl();
}
static void moved(const char *what)     /* asks for the mouse by WHAT's line, and says how many bytes interrupted: three a report */
{
	u64 was = raised(), now, i;
	put(what);
	nl();
	for (i = 0; i < 100; i++) sleep1();
	now = raised();
	put("  interrupts");
	r("of the mouse", (i64)(now - was));
	nl();
}
static void leds(const char *what, u64 v)
{
	u8 now = 0xff;
	name(what);
	pnum(sys(NR_ioctl, tty, 0x4b32, v));            /* KDSETLED */
	for (int i = 0; i < 20; i++) sleep1();
	sys(NR_ioctl, tty, 0x4b31, &now);               /* KDGETLED */
	r("they are", now);
}

void begin(u64 *sp)
{
	static const char *const made[] = { "imps", "exps", "logitech", "thinkps", "cypress", "alps", "focaltech", "synaptics", "byd" };
	(void)sp;
	(void)begin_b2;
	isinit = sys(NR_getpid) == 1;
	if (!isinit) { put("input: process 1 alone runs this"); nl(); quit(1); }
	sys(NR_mkdir, "/dev", 0755);
	sys(NR_mkdir, "/proc", 0555);
	sys(NR_mkdir, "/sys", 0555);
	sys(NR_mount, "devtmpfs", "/dev", "devtmpfs", 2, 0);
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	sys(NR_mount, "sysfs", "/sys", "sysfs", 14, 0);
	waitfor('0', 1);
	waitfor('1', 1);
	settle();
	put("arbace input:");
	yes("a keyboard", has('0'));
	yes("a mouse", has('1'));
	ok("the terminal", tty = open("/dev/tty1", RDWR | NOCTTY, 0));
	nl();
	if (!has('0') && !has('1')) goto end;
	port('0', "keyboard");
	port('1', "mouse");
	put("keyboard: driver");
	value("set", PORT("0", "set"));
	value("extra", PORT("0", "extra"));
	value("scroll", PORT("0", "scroll"));
	value("softrepeat", PORT("0", "softrepeat"));
	value("softraw", PORT("0", "softraw"));
	value("force_release", PORT("0", "force_release"));
	value("err_count", PORT("0", "err_count"));
	value("function_row_physmap", PORT("0", "function_row_physmap"));
	nl();
	put("mouse: driver");
	value("protocol", PORT("1", "protocol"));
	value("rate", PORT("1", "rate"));
	value("resolution", PORT("1", "resolution"));
	value("resetafter", PORT("1", "resetafter"));
	value("resync_time", PORT("1", "resync_time"));
	nl();

	typed("keys: a word");
	typed("keys: capitals and digits");
	typed("keys: a line corrected");
	typed("keys: arrows");
	typed("keys: none");
	moved("mouse: moves");
	moved("mouse: buttons");
	moved("mouse: still");

	put("lights:");
	leds("scroll", 1);
	leds("all", 7);
	leds("none", 0);
	leds("as the keys have them", 8);
	nl();

	put("inhibited:");
	r("the keyboard", fput(of('0', "inhibited"), "1"));
	field('0', "inhibited");
	r("the mouse", fput(of('1', "inhibited"), "1"));
	nl();
	typed("keys: while inhibited");
	put("inhibited no more:");
	r("the keyboard", fput(of('0', "inhibited"), "0"));
	r("the mouse", fput(of('1', "inhibited"), "0"));
	nl();
	typed("keys: again");

	put("set:");
	r("rate", fput(PORT("1", "rate"), "40"));
	value("now", PORT("1", "rate"));
	r("resolution", fput(PORT("1", "resolution"), "50"));
	value("now", PORT("1", "resolution"));
	r("resetafter", fput(PORT("1", "resetafter"), "3"));
	value("now", PORT("1", "resetafter"));
	r("no number", fput(PORT("1", "rate"), "fast"));
	r("repeat by the kernel", fput(PORT("0", "softrepeat"), "1"));
	value("now", PORT("0", "softrepeat"));
	yes("and an input device", waitfor('0', 1));
	r("two", fput(PORT("0", "softrepeat"), "2"));
	settle();
	nl();
	put("protocol:");
	r("bare", fput(PORT("1", "protocol"), "bare"));
	value("now", PORT("1", "protocol"));
	r("none such", fput(PORT("1", "protocol"), "none-such"));
	r("any", fput(PORT("1", "protocol"), "auto"));
	value("now", PORT("1", "protocol"));
	field('1', "name");
	settle();
	nl();

	/* asked for by name, a maker's protocol is tried on a mouse that has none: refused, but for one whose question a plain mouse answers right */
	for (u32 i = 0; i < sizeof made / sizeof *made; i++) {
		put("protocol by name:");
		r(made[i], fput(PORT("1", "protocol"), made[i]));
		value("now", PORT("1", "protocol"));
		value("rate", PORT("1", "rate"));
		settle();
		nl();
	}
	put("protocol:");
	r("bare", fput(PORT("1", "protocol"), "bare"));
	value("now", PORT("1", "protocol"));
	settle();
	nl();
	moved("mouse: plain again");

	put("taken away:");
	r("the mouse", fput(PORT("1", "drvctl"), "none"));
	yes("gone", waitfor('1', 0));
	r("the keyboard", fput(PORT("0", "drvctl"), "none"));
	yes("gone", waitfor('0', 0));
	nl();
	typed("keys: to nobody");
	put("given back:");
	r("the mouse to a keyboard's driver", fput(PORT("1", "drvctl"), "atkbd"));
	r("to no driver's", fput(PORT("1", "drvctl"), "none-such"));
	r("the mouse", fput(PORT("1", "drvctl"), "psmouse"));
	yes("there", waitfor('1', 1));
	r("the keyboard", fput(PORT("0", "drvctl"), "atkbd"));
	yes("there", waitfor('0', 1));
	r("all once more", fput(PORT("0", "drvctl"), "reconnect"));
	field('0', "name");
	field('1', "name");
	settle();
	nl();
	typed("keys: the last");
	moved("mouse: the last");
end:
	settle();
	put("arbace input: the end");
	nl();
	sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc, 0);
	for (;;) sys(NR_pause);
}
