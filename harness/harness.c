/* The C-against-Rust harness (bin/run-k3 harness; plan/K3.md): a function of a kernel unit called in the reference's C object
   (its symbols prefixed c_) and in c2r's Rust object (r_), hosted, with the same arguments at the same addresses; the results,
   the memory, the calls out and the traps compared. Inputs are drawn by a fixed seed, so a run repeats.

   Usage: harness SEED CASES [BLOCKS HITS]. BLOCKS: a list of text addresses, one int3 planted at each and taken away at its first
   run; HITS: the ones run. The table (lib.h, written by hand from the functions' documented contracts) names each function
   with its result's kind and its arguments' kinds. The exit status is 1 when a function differs. */
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

typedef unsigned long u64;
typedef unsigned int u32;
typedef unsigned char u8;
typedef u64 (*fn)(u64, u64, u64, u64, u64, u64, u64, u64);

/* ---------------------------------------------------------------- the inputs */
static u64 rs;
static u64 rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs * 0x2545f4914f6cdd1dUL; }
static u64 below(u64 n) { return n ? (rnd() >> 16) % n : 0; }

/* the arena: pages, each followed by an unmapped one; a buffer ends at its page's end, so a byte read past it traps */
#define PG 4096
#define NPG 12
#define KEEP 1024   /* the bytes of a page compared, its last */
static u8 *arena;
static int used;
static u8 *page(int i) { return arena + 2 * PG * i; }
static u8 *buf(size_t n) { u8 *p = page(used++) + PG - n; for (size_t i = 0; i < n; i++) p[i] = rnd() >> 24; return p; }
/* bytes: half of them end up to 7 before the page does, so an end is not always a word's */
static u8 *bytes(size_t n) { return buf(n + (below(2) ? 0 : below(8))); }

/* a string, at its page's end or up to 15 bytes before it: a word read over the end is the kernel's fault to fix up (its exception
   table, which no hosted program has: a trap here), so both are drawn */
static char *text(const char *t) { size_t n = strlen(t) + 1; u8 *p = buf(n + (below(2) ? 0 : 7 + below(9))); memcpy(p, t, n); return (char *)p; }
static const char *const alpha[] = { "ab", "aAbBcC", "abcxyz ,.", "0123456789abcdefABCDEFxX", " \t\nab=\",-", "\x7f\x80\xc0\xe9\xff" "aZ@[`{" };
static char word[256], prev[256];
static char *str(void)
{
	const char *a = alpha[below(6)];
	size_t n = below(4) ? below(12) : below(48), k = strlen(a);
	for (size_t i = 0; i < n; i++) word[i] = a[below(k)];
	word[n] = 0;
	if (below(3) == 0) {         /* near the case's last string: the same, a part, a case changed, an end added */
		strcpy(word, prev);
		n = strlen(word);
		switch (below(4)) {
		case 0: break;
		case 1: if (n) { size_t s = below(n); memmove(word, word + s, n - s + 1); word[below(n - s + 1)] = 0; } break;
		case 2:              /* some letters' case, latin1's too; and, half the time, another difference at the end */
			for (size_t i = 0; i < n; i++) {
				u8 c = word[i] | 0x20;
				if (((c >= 'a' && c <= 'z') || (c >= 0xe0 && c != 0xf7 && c != 0xff)) && below(2)) word[i] ^= 0x20;
			}
			if (n && below(2)) word[n - 1]++;
			break;
		default: if (n < 60) strcat(word, "a"); break;
		}
	}
	strcpy(prev, word);
	return word;
}
static char *number(int suffix)
{
	static const u64 edge[] = { 0, 1, 7, 9, 10, 127, 128, 129, 255, 256, 32767, 32768, 32769, 65535, 65536, 2147483647, 2147483648u, 2147483649u,
		4294967295u, 4294967296u, 9223372036854775807u, 9223372036854775808u, 9223372036854775809u, 18446744073709551615u };
	u64 v = below(2) ? edge[below(24)] : rnd() >> below(64);
	char *w = word;
	if (below(8) == 0) *w++ = ' ';
	if (below(3) == 0) *w++ = below(3) ? '-' : '+';
	switch (below(4)) {
	case 0: w += sprintf(w, below(2) ? "0x%lx" : "0X%lX", v); break;
	case 1: w += sprintf(w, "0%lo", v); break;
	case 2: w += sprintf(w, "%lx", v); break;
	default: w += sprintf(w, "%lu", v); break;
	}
	if (below(10) == 0) w += sprintf(w, "%lu", rnd());         /* an overflow */
	if (suffix && below(2)) *w++ = "KkMmGgTtPpEeZ"[below(13)];
	if (below(4) == 0) *w++ = '\n';
	if (below(8) == 0) *w++ = "\n g,"[below(4)];
	*w = 0;
	if (below(20) == 0) strcpy(word, below(2) ? "" : "-");
	return word;
}
static char *options(void)
{
	char *w = word;
	for (int n = below(6); n >= 0; n--) {
		int a = below(12) ? (int)below(40) - 5 : (int[]){ 2147483647, -2147483647, -2147483647 - 1, 2147483600 }[below(4)];
		switch (below(6)) {
		case 0: w += sprintf(w, "%d-%d", a, below(12) ? (int)((u32)a + (u32)below(8) - 1) : 2147483647); break;
		case 1: w += sprintf(w, "0x%x", a & 0xfff); break;
		case 2: w += sprintf(w, "%s", (const char *[]){ "on", "off", "ab", "abc", "" }[below(5)]); break;
		default: w += sprintf(w, "%d", a); break;
		}
		if (n) *w++ = below(8) ? ',' : "- ;"[below(3)];
	}
	*w = 0;
	return word;
}
static char *arguments(void)
{
	char *w = word;
	if (below(40) == 0) return strcpy(word, below(2) ? "\"" : "\" a");       /* a quotation mark and nothing in it */
	for (int n = 1 + below(3); n; n--) {
		int q = below(4) == 0, v = below(4);
		if (q) *w++ = '"';
		for (int i = below(6) + 1; i; i--) *w++ = "abc.-_\xa0\xe9"[below(12) ? below(6) : 6 + below(2)];
		if (q && below(2)) *w++ = ' ';
		if (v) {
			*w++ = '=';
			if (v == 1) *w++ = '"';
			for (int i = below(6); i; i--) *w++ = below(12) ? "xyz=, "[below(v == 1 ? 6 : 5)] : "\xa0\xe9"[below(2)];
			if (v == 1 && below(8)) *w++ = '"';
		}
		if (q && below(8)) *w++ = '"';
		if (n > 1) *w++ = ' ';
		for (int i = below(3); i; i--) *w++ = ' ';
	}
	*w = 0;
	return word;
}

/* ---------------------------------------------------------------- the calls out, the same for both sides, logged */
static char out[1 << 18];
static size_t outn;
static int failing;     /* the case's allocations and copies fail */
/* the kernel's formats take %Lx, which the C library here refuses (and prints nothing): read as %llx */
static const char *format(const char *f)
{
	static char g[512];
	size_t n = 0;
	int in = 0;
	for (; *f && n < sizeof g - 2; f++) {
		in = in ? !strchr("diouxXcsp%n", *f) : *f == '%';
		if (in && *f == 'L') g[n++] = 'l', g[n++] = 'l'; else g[n++] = *f;
	}
	if (*f) { fprintf(stderr, "harness: a format too long\n"); exit(2); }
	g[n] = 0;
	return g;
}
static int print(char *b, size_t n, const char *f, va_list ap)
{
	int r = vsnprintf(b, n, format(f), ap);
	if (r < 0) { fprintf(stderr, "harness: the format is refused: %s\n", f); exit(2); }
	return r;
}
static void vsay(const char *f, va_list ap)
{
	outn += print(out + outn, sizeof out - outn, f, ap);
	if (outn > sizeof out - 1024) outn = sizeof out - 1024;
}
static void say(const char *f, ...) { va_list ap; va_start(ap, f); vsay(f, ap); va_end(ap); }
static sigjmp_buf back;
static volatile int trapped;    /* 0, or the signal, or -1 for the Rust's panic */
void h_panic(const char *f, ...) { trapped = -1; siglongjmp(back, 1); }
int h__printk(const char *f, ...) { va_list ap; va_start(ap, f); vsay(f, ap); va_end(ap); return 0; }
int h_snprintf(char *b, size_t n, const char *f, ...) { va_list ap; va_start(ap, f); int r = print(b, n, f, ap); va_end(ap); return r; }
void *h_memcpy(void *d, const void *s, size_t n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *h_memset(void *d, int c, size_t n) { u8 *a = d; while (n--) *a++ = c; return d; }
void *h_memmove(void *d, const void *s, size_t n)
{
	u8 *a = d; const u8 *b = s;
	if (a < b) while (n--) *a++ = *b++; else while (n--) a[n] = b[n];
	return d;
}
u64 h__copy_from_user(void *d, const void *s, u64 n) { if (failing) return n; h_memcpy(d, s, n); return 0; }
u64 h_int_pow(u64 b, unsigned e) { u64 r = 1; while (e--) r *= b; return r; }
/* lib/vsprintf.c's, by their contract: the digits' value and the first character after them */
static unsigned digit(char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : 99; }
u64 h_simple_strtoull(const char *s, char **e, unsigned base)
{
	u64 v = 0;
	int x = s[0] == '0' && (s[1] | 32) == 'x' && digit(s[2]) < 16;
	if (!base) base = s[0] != '0' ? 10 : x ? 16 : 8;
	if (base == 16 && x) s += 2;
	for (; digit(*s) < base; s++) v = v * base + digit(*s);
	if (e) *e = (char *)s;
	return v;
}
long h_simple_strtol(const char *s, char **e, unsigned base) { return *s == '-' ? -h_simple_strtoull(s + 1, e, base) : h_simple_strtoull(s, e, base); }
char *h_skip_spaces(const char *s) { while (*s == ' ' || (*s >= 9 && *s <= 13) || (u8)*s == 0xa0) s++; return (char *)s; }
static u8 *heap;        /* the case's page for the unit's allocations */
static int bump;        /* a sequence's allocations: one after another */
static void *take(size_t n);
static void *give(size_t n) { return failing || n > PG ? 0 : bump ? take(n) : heap + PG - n; }
void *h___kmalloc_noprof(size_t n, u32 fl) { say("kmalloc %zu %x;", n, fl); return give(n); }
void *h___kmalloc_node_noprof(size_t n, u32 fl) { say("kmalloc_node %zu %x;", n, fl); return give(n); }
void h_kfree(const void *p) { say("kfree %p;", p); }
int h___devm_add_action(void *dev, void (*act)(void *), void *data) { say("devm %p %p;", dev, data); act(data); return below(2) ? 0 : -12; }

/* sort's callbacks, their calls part of the log */
static int at(const void *p) { return (const u8 *)p - arena; }
static int cmp(const void *a, const void *b) { say("c%d,%d;", at(a), at(b)); return *(const u8 *)a - *(const u8 *)b; }
static int cmp_r(const void *a, const void *b, const void *p) { say("p%p", p); return cmp(a, b); }
static void swap(void *a, void *b, int n) { say("s%d;", n); for (int i = 0; i < n; i++) { u8 t = ((u8 *)a)[i]; ((u8 *)a)[i] = ((u8 *)b)[i]; ((u8 *)b)[i] = t; } }
static void swap_r(void *a, void *b, int n, const void *p) { say("p%p", p); swap(a, b, n); }

/* ---------------------------------------------------------------- the table */
struct f { const char *unit, *name; fn c, r; char ret; const char *args; };
struct d { const char *name; const void *c, *r; size_t n; };
#define F(u, n, ret, args) extern void c_##n(void), r_##n(void);
#define D(n, size) extern const u8 c_##n[], r_##n[];
#include "lib.h"
#undef F
#undef D
static const struct f fs[] = {
#define F(u, n, ret, args) { #u, #n, (fn)c_##n, (fn)r_##n, ret, args },
#define D(n, size)
#include "lib.h"
#undef F
#undef D
};
static const struct d ds[] = {
#define F(u, n, ret, args)
#define D(n, size) { #n, c_##n, r_##n, size },
#include "lib.h"
};

/* the arguments of one case, by their kinds (lib.h's head) */
static void draw(const char *k, u64 *a)
{
	used = 0;
	size_t L = below(3) ? below(20) : below(80);
	unsigned W = 1 + (below(3) ? below(70) : below(260)), S = below(W);
	int size = (int[]){ 1, 2, 4, 8, 12, 16, 24 }[below(7)], num = below(3) ? below(9) : below(40);
	if (below(10) == 0) size = (int[]){ 136, 200, 128 }[below(3)], num = below(5);        /* past a signed byte's */
	size_t longs = (W + 63) / 64 * 8;
	const char *last = 0;
	failing = below(10) == 0;
	for (int i = 0; k[i]; i++) {
		u8 *p;
		switch (k[i]) {
		case 'S': a[i] = (u64)(last = text(str())); break;
		case 'N': a[i] = (u64)(last = text(number(0))); break;
		case 'K': a[i] = (u64)(last = text(number(1))); break;
		case 'O': a[i] = (u64)(last = text(options())); break;
		case 'A': a[i] = (u64)(last = text(arguments())); break;
		case 'v': a[i] = (u64)text((const char *[]){ "on", "off", "ab", "abc", "", "a" }[below(6)]); break;
		case 'D': {                                     /* a decimal fraction */
			char *w = word + sprintf(word, "%s%lu", (const char *[]){ "", "", "-", "+" }[below(4)], below(8) ? rnd() >> (30 + below(34)) : rnd());
			if (below(5)) w += sprintf(w, ".%lu%s", rnd() >> below(64), below(6) ? "" : ".5");
			strcpy(w, below(3) ? "" : below(2) ? "\n" : "x");
			a[i] = (u64)(last = text(word)); break;
		}
		case 'Z': a[i] = below(3) ? 200 : below(200); break;
		case 'Y': a[i] = (u64)(last = text(below(4) ? (const char *[]){ "y", "Yes", "1", "n", "No", "0", "on", "ON", "off", "oFf", "o", "t", "T", "f", "true", "" }[below(16)] : str())); break;
		case 'H': p = bytes(2 * L); for (size_t j = 0; j < 2 * L; j++) p[j] = below(60) ? "0123456789abcdefABCDEF"[below(22)] : rnd() >> 40; a[i] = (u64)p; break;
		case 'q': case 'o': {
			const char *t = below(16) ? text(k[i] == 'q' ? str() : options()) : 0;
			p = buf(8); *(const char **)p = t; a[i] = (u64)p; break;
		}
		case 'B': { const char *t = str(); size_t n = strlen(t) + 1; p = buf(200); memcpy(p, t, n); a[i] = (u64)p; break; }
		case 'M': p = bytes(L);
			if (i && k[i - 1] == 'M' && below(3)) { memcpy(p, (void *)a[i - 1], L); if (L && below(2)) p[below(L)]++; }
			a[i] = (u64)p; break;
		case 'I': p = bytes(L); memset(p, below(4) ? 0 : 0x5a, L); if (L && below(2)) p[below(L)]++; a[i] = (u64)p; break;
		case 'i': a[i] = below(4) ? 0 : 0x5a; break;
		case 'R': a[i] = (u64)buf(8); break;
		case 'r': a[i] = below(5) ? (u64)buf(8) : 0; break;
		case 'U': p = buf(4); *(u32 *)p = (u32[]){ 0, 0, 8, 10, 16 }[below(5)]; a[i] = (u64)p; break;
		case 'g':
			if (i && k[i - 1] == 'g' && below(12) == 0) { a[i] = a[i - 1]; break; }      /* the same bitmap twice */
			p = buf(longs);
			if (below(3) == 0) memset(p, below(2) ? 255 : 0, longs);
			else if (i && k[i - 1] == 'g' && below(2)) { memcpy(p, (void *)a[i - 1], longs); if (below(2)) p[below(longs)] ^= 1 << below(8); }
			a[i] = (u64)p; break;
		case 'a': a[i] = (u64)buf((W + 31) / 32 * 4); break;
		case 'j': a[i] = below(12); break;
		case 'J': a[i] = (u64)buf(4 * (a[i - 1] ? a[i - 1] : 1)); break;
		case 'V': p = bytes(num * size); if (below(3) == 0) for (int j = 0; j < num * size; j++) p[j] &= 3; a[i] = (u64)p; break;
		case '#': a[i] = num; break;
		case 'y': a[i] = size; break;
		case 'f': a[i] = (u64)cmp; break;
		case 'F': a[i] = below(2) ? (u64)swap : 0; break;
		case 'p': a[i] = (u64)cmp_r; break;
		case 'P': a[i] = below(2) ? (u64)swap_r : 0; break;
		case 'l': a[i] = below(4) ? strlen(last) : below(strlen(last) + 1); break;
		case 'L': a[i] = L; break;
		case 'n': a[i] = below(3) ? below(20) : below(100); break;
		case 'c': a[i] = below(6) && last && *last ? (u8)last[below(strlen(last))] : below(256); break;
		case 'b': a[i] = (u64[]){ 0, 0, 10, 16, 8, 2, 13 }[below(7)]; break;
		case 't': a[i] = (u64[]){ 10, 16, 8, 2 }[below(4)]; break;
		case 'w': a[i] = W; break;
		case 's': a[i] = S; break;
		case 'e': a[i] = below(W - S + 1); break;
		case 'k': a[i] = below(W); break;
		case 'm': a[i] = (u64[]){ 0, 1, 3, 7 }[below(4)]; break;
		case 'u': a[i] = below(9); break;
		case '1': a[i] = below(2); break;
		case '3': a[i] = below(4); break;
		case 'G': a[i] = (u64[]){ 0xcc0, 0x820, 0xdc0 }[below(3)]; break;
		case 'h': a[i] = (u64[]){ 16, 32, 5 }[below(3)]; break;
		case 'z': a[i] = (u64[]){ 1, 2, 4, 8, 3 }[below(5)]; break;
		case 'x': a[i] = below(256); break;
		default: fprintf(stderr, "harness: no kind %c\n", k[i]); exit(2);
		}
	}
	heap = page(NPG - 1);
}

/* ---------------------------------------------------------------- a call, its traps caught */
static u8 *text0, *text1, *orig, *hit;
static void on_signal(int sig, siginfo_t *si, void *uc)
{
	greg_t *g = ((ucontext_t *)uc)->uc_mcontext.gregs;
	u8 *pc = (u8 *)g[REG_RIP] - 1;
	if (sig == SIGTRAP && hit && pc >= text0 && pc < text1 && hit[pc - text0] == 1) {
		*pc = orig[pc - text0];
		hit[pc - text0] = 2;
		g[REG_RIP] = (greg_t)pc;
		return;
	}
	/* cli and sti, privileged here: part of the log, and passed over */
	if (sig == SIGSEGV && pc + 1 >= text0 && pc + 1 < text1 && (pc[1] == 0xfa || pc[1] == 0xfb)) {
		say(pc[1] == 0xfa ? "cli;" : "sti;");
		g[REG_RIP]++;
		return;
	}
	/* lidt and lgdt, privileged too: the table they name is part of the log, as it stands then */
	if (sig == SIGSEGV && pc + 1 >= text0 && pc + 1 < text1) {
		u8 *q = pc + 1;
		int rex = (*q & 0xf0) == 0x40 ? *q++ : 0;
		if (q[0] == 0x0f && q[1] == 0x01 && (q[2] >> 6) != 3 && ((q[2] >> 3 & 7) | 1) == 3) {
			static const int reg[16] = { REG_RAX, REG_RCX, REG_RDX, REG_RBX, REG_RSP, REG_RBP, REG_RSI, REG_RDI, REG_R8, REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15 };
			int mod = q[2] >> 6, rm = q[2] & 7, idt = (q[2] >> 3 & 7) == 3;
			u8 *e = q + 3 + (rm == 4), *a;
			int d = mod == 1 ? *(signed char *)e : mod == 2 || (mod == 0 && rm == 5) ? *(int *)e : 0;
			e += mod == 1 ? 1 : mod == 2 || (mod == 0 && rm == 5) ? 4 : 0;
			if (rm == 4 && q[3] >> 3 != 4) { trapped = sig; siglongjmp(back, 1); }        /* an index: not met */
			a = (mod == 0 && rm == 5 ? e : (u8 *)g[reg[(rm == 4 ? q[3] & 7 : rm) | (rex & 1) << 3]]) + d;
			u8 *base = *(u8 **)(a + 2);
			unsigned lim = *(unsigned short *)a;
			say("%s %u:", idt ? "lidt" : "lgdt", lim);
			for (unsigned i = 0; i <= lim; i++) say("%02x", base[i]);
			g[REG_RIP] = (greg_t)e;
			return;
		}
	}
	if (sig == SIGALRM && !bump) {
		char m[160];
		int n = snprintf(m, sizeof m, "harness: a call does not end: at %llx, the log's end: %.80s\n", (unsigned long long)g[REG_RIP], out + (outn > 80 ? outn - 80 : 0));
		if (write(1, m, n)) {}
		_exit(1);
	}
	trapped = sig;
	siglongjmp(back, 1);
}

static u64 call(fn f, const u64 *a, char ret)
{
	u64 rng = rs;                   /* the calls out draw the same for both sides */
	volatile u64 r = 0;
	outn = 0;
	out[0] = 0;
	trapped = 0;
	if (!sigsetjmp(back, 1)) r = f(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
	rs = rng;
	return trapped || ret == 'v' ? 0 : ret == 'b' ? (r & 0xff) : ret == 'i' ? (u32)r : r;
}

#include "seq.h"

int main(int argc, char **argv)
{
	if (argc != 3 && argc != 5) { fprintf(stderr, "usage: harness SEED CASES [BLOCKS HITS]\n"); return 2; }
	u64 seed = strtoull(argv[1], 0, 0), cases = strtoull(argv[2], 0, 0);
	int bad = 0, differ = 0;
	const char *only = getenv("HARNESS_ONLY");      /* one unit's functions and sequence alone, to the first difference: a mutant's run */
	setvbuf(stdout, 0, _IOLBF, 0);
	arena = mmap((void *)0x10000000, 2 * PG * NPG, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
	if (arena == MAP_FAILED) { perror("mmap"); return 2; }
	for (int i = 0; i < NPG; i++) mprotect(page(i) + PG, PG, PROT_NONE);
	static u8 stack[65536];
	sigaltstack(&(stack_t){ .ss_sp = stack, .ss_size = sizeof stack }, 0);
	struct sigaction sa = { .sa_sigaction = on_signal, .sa_flags = SA_SIGINFO | SA_ONSTACK };
	for (const int *s = (const int[]){ SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP, SIGALRM, 0 }; *s; s++) sigaction(*s, &sa, 0);
	extern u8 __executable_start[], etext[];
	text0 = __executable_start;
	text1 = etext;
	if (argc == 5) {
		size_t n = text1 - text0;
		orig = malloc(n);
		hit = calloc(n, 1);
		memcpy(orig, text0, n);
		u8 *m = (u8 *)((u64)text0 & -PG);
		if (mprotect(m, ((u64)text1 - (u64)m + PG - 1) & -PG, PROT_READ | PROT_WRITE | PROT_EXEC)) { perror("mprotect"); return 2; }
		FILE *f = fopen(argv[3], "r");
		u64 a;
		if (!f) { perror(argv[3]); return 2; }
		while (fscanf(f, "%lx", &a) == 1) {
			if (a < (u64)text0 || a >= (u64)text1) { fprintf(stderr, "harness: %lx is not in the text\n", a); return 2; }
			hit[a - (u64)text0] = 1;
			*(u8 *)a = 0xcc;
		}
		fclose(f);
	}
	for (size_t i = 0; i < sizeof ds / sizeof *ds; i++) {
		int same = !memcmp(ds[i].c, ds[i].r, ds[i].n);
		printf("data\t%s\t%zu bytes\t%s\n", ds[i].name, ds[i].n, same ? "same" : "DIFFERS");
		bad += !same;
	}
	static u8 before[NPG][KEEP], after[NPG][KEEP];
	static char outc[sizeof out];
	for (size_t i = 0; i < sizeof fs / sizeof *fs; i++) {
		const struct f *f = &fs[i];
		if (only && strcmp(only, f->unit)) continue;
		u64 traps = 0, wrong = 0;
		for (u64 n = 0; n < cases; n++) {
			u64 a[8] = { 0 };
			rs = (seed * 0x9e3779b97f4a7c15UL + (i + 1) * 0xbf58476d1ce4e5b9UL + n * 0x94d049bb133111ebUL) | 1;
			rnd(), rnd(), rnd();
			prev[0] = 0;
			memset(page(NPG - 1) + PG - KEEP, 0xa5, KEEP);
			draw(f->args, a);
			alarm(20);
			for (int p = 0; p < NPG; p++) memcpy(before[p], page(p) + PG - KEEP, KEEP);
			u64 rc = call(f->c, a, f->ret);
			int tc = trapped;
			memcpy(outc, out, outn + 1);
			for (int p = 0; p < NPG; p++) memcpy(after[p], page(p) + PG - KEEP, KEEP), memcpy(page(p) + PG - KEEP, before[p], KEEP);
			u64 rr = call(f->r, a, f->ret);
			int tr = trapped, mem = 0;
			for (int p = 0; p < NPG; p++) if (memcmp(after[p], page(p) + PG - KEEP, KEEP)) mem |= 1 << p;
			traps += !!tc;
			const char *why = !!tc != !!tr ? "a trap" : tc ? 0 : rc != rr ? "the result" : strcmp(outc, out) ? "the calls out" : mem ? "the memory" : 0;
			if (why && ++wrong <= 2) printf("  %s: case %lu: %s: C %lx (trap %d), Rust %lx (trap %d), pages %x\n", f->name, n, why, rc, tc, rr, tr, mem);
			if (only && wrong) break;
		}
		alarm(0);
		printf("%s\t%s\t%lu cases\t%lu traps\t%s", f->unit, f->name, cases, traps, wrong ? "DIFFERS" : "same");
		if (wrong) printf(" in %lu", wrong), differ++;
		printf("\n");
	}
	int seqd = sequences(seed, cases, only);
	if (argc == 5) {
		FILE *f = fopen(argv[4], "w");
		if (!f) { perror(argv[4]); return 2; }
		for (u8 *p = text0; p < text1; p++) if (hit[p - text0] == 2) fprintf(f, "%lx\n", (u64)p);
		fclose(f);
	}
	printf("harness: %zu functions, %d differ; %zu data objects, %d differ; %zu sequences, %d differ\n", sizeof fs / sizeof *fs, differ, sizeof ds / sizeof *ds, bad,
	       sizeof seqs / sizeof *seqs, seqd);
	return bad || differ || seqd;
}
