/* The generated harness's runner (bin/run-kh; plan/KHARNESS.md): the calls of one kernel unit made in ONE side's object, gcc's or c2r's
   Rust, on inputs drawn by their C types, in a process of its own. Two processes given the same SPEC and the same cases see the same
   world at the same addresses: arguments, the unit's imports (functions that log and answer, variables), the callbacks. What each call
   returned, wrote, called and whether it ended is written as four hashes a call; bin/lib/kh.py compares the two files.

     run SPEC SIDE gen CASES OUT HITS N SEED      N cases a function; an input that reaches a new block is kept and changed further
     run SPEC SIDE replay CASES OUT HITS          the cases of another run
     run SPEC SIDE show CASES K                   case K in words
     run SPEC SIDE check CASES OUT F FROM         the cases of another run against its OUT, function F's first: the number of the first one from
                                                  FROM on (in that order) whose call differs where the other side's ended, status 1; a planted fault's run

   SPEC: the types, imports, functions, dictionary (both sides'); SIDE: this executable's addresses. Nothing here names the kernel's
   code: what a function is given beyond its types is harness/gen/world.tsv's, through kh.py. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <errno.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/personality.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>

typedef unsigned long u64;
typedef long i64;
typedef unsigned int u32;
typedef unsigned char u8;

#define PG 4096UL
#define DATA0 0x5a000000UL              /* the imported variables: kh.py gives each its place */
#define DATAN 0x04000000UL
#define ARENA 0x60000000UL
#define PAGES 0x62000000UL              /* a structure of 64 bytes for each page of the arena: the unit's vmemmap_base, and ARENA its page_offset_base (world.tsv) */
#define PAGEOF(a) (PAGES + ((u64)(a) - ARENA) / PG * 64)
#define STACK 0x70000000UL
#define STACKN 0x20000UL
#define IMG0 0x41000000UL
#define IMGN 0x07000000UL
#define TABLES 0x7c000000000UL            /* KH_TABLES: kh.py (undefined) knows the place and the step */
#define STUB0 0x48000000UL              /* the imports' functions, 16 bytes each (stub.S) */
#define MAXCALLS 6

static void die(const char *f, ...) { va_list a; va_start(a, f); fprintf(stderr, "kh run: "); vfprintf(stderr, f, a); fputc('\n', stderr); exit(2); }

/* ------------------------------------------------------------- the types */
enum { HNONE, HLEN, HBITS, HCONST, HRANGE, HFMT, HARGS, HZERO, HSTR, HREF, HOBJ, HTAG, HCHAIN, HALONE, HMASK, HBYTES, HOWN, HUP, HKIDS };
struct ty { char k; int size, to, n, mem, nmem, cons, sgn, sem; };     /* k: v i e p s a f x; a structure's to and cons: where the ones it lies in stand in M, how many */
struct mem { int off, bitoff, bits, ty, hint; i64 a, b; };
struct stub { char name[64]; int ty, flags; };                          /* 1 noreturn, 2 pure, 4 fills the structure on the stack it is given, 8 gives an entry of a tree: a structure's address or, one time in six, a number, its lowest bit set */
struct ext { u64 at; int ty, size, zero; u64 val; };        /* zero: 1 zeros, 2 the number val, 3 an array of no bound, every element drawn, 4 the preempt count: val, one case in six in an interrupt, a soft or a hard one, 5 a number below val */
struct func { char name[80]; int ty, on; u64 at; };                      /* on: 1 its cases are drawn, 2 an earlier call of a case */
static struct ty *T; static int nT;
static struct mem *M; static int nM;
static struct stub *S; static int nS;
static struct ext *X; static int nX;
static struct table { u64 at; int ty, off, here; } W[16]; static int nW;
static struct own { u64 at; int ty, rw; } *Z; static int nZ;          /* the unit's own constant tables: a pointer to such a structure may be one */
static struct { u64 at; int ty; } *H; static int nH;               /* its own variables that can be written, of any type */
static struct { u64 at; int size; } *N; static int nN;             /* its own integers that can be written */
static struct func *F; static int nF;
static u64 *D; static int nD;
static struct { int own, n, m; u64 k[1024]; struct { int off; u64 v; } f[1024]; } *FN; static int curf;
/* the numbers and masks each function's code tests with, its own before those of what it calls; those it tests a member at an offset with; the function being called */
static char (*Q)[128]; static int nQ;
static int *cbs;                        /* a function type's callbacks: the first stub, or -1 */
enum { SNONE, SLIST, SHEAD, SCALM, SVALIST, SPAGE, SUP, SNODE, SQSTR, SSEQ, SSIGN };          /* SUP: an element of an array in another structure, never by itself */

struct sym { u64 at, size, id; };
static struct sym *Y; static int nY;    /* this side's symbols by address, the id joint */
static struct sym *C; static int nC;    /* the variables compared, in the ids' order */
static u64 *B; static int nB;           /* the blocks watched */
static u64 *E; static int nE;           /* the exception table */
static u64 *P; static int nP;           /* every pushf and popf: made here, where the interrupt flag is the case's and the arithmetic's flags are none; and every load of a segment register: told, not made (the runner's own thread stands on fs) */
static int iflag;
static u64 text0, text1, data0, data1, sdata0, sdata1;

static void load(const char *spec, const char *side)
{
	FILE *f = fopen(spec, "r");
	if (!f) die("%s: %s", spec, strerror(errno));
	if (fscanf(f, "%d %d %d %d %d %d %d", &nT, &nM, &nS, &nX, &nF, &nD, &nQ) != 7) die("%s: its head", spec);
	T = calloc(nT + 1, sizeof *T); M = calloc(nM + 1, sizeof *M); S = calloc(nS + 1, sizeof *S); X = calloc(nX + 1, sizeof *X);
	F = calloc(nF + 1, sizeof *F); D = calloc(nD + 1, sizeof *D); Q = calloc(nQ + 1, sizeof *Q); cbs = calloc(nT + 1, sizeof *cbs);
	for (int i = 0; i < nT; i++) {
		struct ty *t = T + i;
		if (fscanf(f, " %c %d %d %d %d %d %d %d %d %d", &t->k, &t->size, &t->to, &t->n, &t->mem, &t->nmem, &t->cons, &t->sgn, &t->sem, &cbs[i]) != 10) die("type %d", i);
	}
	for (int i = 0; i < nM; i++) if (fscanf(f, "%d %d %d %d %d %ld %ld", &M[i].off, &M[i].bitoff, &M[i].bits, &M[i].ty, &M[i].hint, &M[i].a, &M[i].b) != 7) die("member %d", i);
	for (int i = 0; i < nS; i++) if (fscanf(f, "%63s %d %d", S[i].name, &S[i].ty, &S[i].flags) != 3) die("import %d", i);
	for (int i = 0; i < nX; i++) if (fscanf(f, "%lx %d %d %d %lx", &X[i].at, &X[i].ty, &X[i].size, &X[i].zero, &X[i].val) != 5) die("variable %d", i);
	for (int i = 0; i < nF; i++) if (fscanf(f, "%79s %d %d", F[i].name, &F[i].ty, &F[i].on) != 3) die("function %d", i);
	FN = calloc(nF + 1, sizeof *FN);
	for (int i = 0; i < nF; i++) { if (fscanf(f, "%d %d %d", &FN[i].own, &FN[i].n, &FN[i].m) != 3 || FN[i].n > 1024 || FN[i].m > 1024) die("the numbers of function %d", i);
		for (int j = 0; j < FN[i].n; j++) if (fscanf(f, "%lx", &FN[i].k[j]) != 1) die("a number of function %d", i);
		for (int j = 0; j < FN[i].m; j++) if (fscanf(f, "%d %lx", &FN[i].f[j].off, &FN[i].f[j].v) != 2) die("a member's number of function %d", i); }
	for (int i = 0; i < nD; i++) if (fscanf(f, "%lx", &D[i]) != 1) die("number %d", i);
	for (int i = 0; i < nQ; i++) {                          /* a string, in hex */
		char h[260]; if (fscanf(f, " x%255s", h) != 1) die("string %d", i);
		for (int j = 0; h[2 * j] && j < 127; j++) sscanf(h + 2 * j, "%2hhx", (u8 *)&Q[i][j]);
	}
	fclose(f);
	if (!(f = fopen(side, "r"))) die("%s: %s", side, strerror(errno));
	int nf;
	if (fscanf(f, "%d %d %d %d %d %d %lx %lx %lx %lx %lx %lx", &nf, &nY, &nC, &nB, &nE, &nP, &text0, &text1, &data0, &data1, &sdata0, &sdata1) != 12 || nf != nF) die("%s: its head", side);
	Y = calloc(nY + 1, sizeof *Y); C = calloc(nC + 1, sizeof *C); B = calloc(nB + 1, sizeof *B); E = calloc(nE + 1, sizeof *E);
	for (int i = 0; i < nF; i++) if (fscanf(f, "%lx", &F[i].at) != 1) die("an address");
	for (int i = 0; i < nY; i++) if (fscanf(f, "%lx %lx %lx", &Y[i].at, &Y[i].size, &Y[i].id) != 3) die("a symbol");
	for (int i = 0; i < nC; i++) if (fscanf(f, "%lx %lx %lx", &C[i].at, &C[i].size, &C[i].id) != 3) die("a compared variable");
	for (int i = 0; i < nB; i++) if (fscanf(f, "%lx", &B[i]) != 1) die("a block");
	for (int i = 0; i < nE; i++) if (fscanf(f, "%lx", &E[i]) != 1) die("an exception entry");
	P = calloc(nP + 1, sizeof *P); for (int i = 0; i < nP; i++) if (fscanf(f, "%lx", &P[i]) != 1) die("a flags' instruction");
	if (fscanf(f, "%d", &nW) != 1 || nW > 16) die("the tables");
	for (int i = 0; i < nW; i++) if (fscanf(f, "%lx %d %d %d", &W[i].at, &W[i].ty, &W[i].off, &W[i].here) != 4) die("a table");
	if (fscanf(f, "%d", &nZ) != 1) die("the unit's own");
	Z = calloc(nZ + 1, sizeof *Z); for (int i = 0; i < nZ; i++) if (fscanf(f, "%lx %d", &Z[i].at, &Z[i].ty) != 2) die("one of the unit's own"); else Z[i].rw = Z[i].ty >> 20, Z[i].ty &= 0xfffff;   /* rw: a table of world.tsv's, not constant */
	if (fscanf(f, "%d", &nN) != 1) die("the unit's integers");
	N = calloc(nN + 1, sizeof *N); for (int i = 0; i < nN; i++) if (fscanf(f, "%lx %d", &N[i].at, &N[i].size) != 2 || N[i].size > 8) die("one of its integers");
	if (fscanf(f, "%d", &nH) != 1) die("the unit's variables");
	H = calloc(nH + 1, sizeof *H); for (int i = 0; i < nH; i++) if (fscanf(f, "%lx %d", &H[i].at, &H[i].ty) != 2) die("one of its variables");
	fclose(f);
}

/* ------------------------------------------------------------- the tape: a draw is a function of the case, its stream and its place */
/* nov: how many draws are given; from bit 8 on, how deep its pointers go when not DEPTH; bit 16: the unit's own integers are drawn too (run-kh own); bits 17 and 18: a side leaves the case out; bit 19: lent memory; bit 20: counts and indexes at the edges and beyond */
struct cas { u32 f, nov; u64 seed; struct { u64 key, val; } ov[8]; };
static struct cas *cur;
static u64 stream, place;
static u64 mix(u64 x) { x ^= x >> 30; x *= 0xbf58476d1ce4e5b9UL; x ^= x >> 27; x *= 0x94d049bb133111ebUL; return x ^ x >> 31; }
static u64 rnd(void)
{
	u64 key = stream << 24 | (place++ & 0xffffff);
	for (u32 i = 0; i < (cur->nov & 255); i++) if (cur->ov[i].key == key) return cur->ov[i].val;
	return mix(cur->seed + mix(key + 0x9e3779b97f4a7c15UL));
}
static u64 below(u64 n) { return n ? (rnd() >> 11) % n : 0; }

/* ------------------------------------------------------------- the arena: every object ends (its alignment apart) at an unmapped page */
struct class { u64 at, pages; int n, open, used; };        /* open: the slots always mapped, the rest while a case has them */
static struct class cl[3] = { { 0, 1, 1024, 600, 0 }, { 0, 8, 128, 40, 0 }, { 0, 65, 24, 6, 0 } };     /* (mapping one costs more than clearing it: with 64, 8 and 2 a case of 400 objects spent four fifths of its time in mprotect) */
struct obj { u8 *p; size_t n; int ty; u8 *b; size_t l; };          /* p, n: the object; b, l: the slot it lies in */
static struct obj O[2048]; static int nO;
static jmp_buf back;
static u32 on[4096]; static int non;    /* the functions called */
static u32 ini[4096]; static int nini;  /* those that set an object up, by their names: often a case's first call */
static u8 *data_was, *sdata_was;
static volatile int outcome = -1;            /* 0 ended, a signal, or: */
enum { ENDLESS = 100, NORETURN, UNKNOWN, FULL, GCCS };
static char why[200];
static void stop(int o, const char *w) { outcome = o; snprintf(why, sizeof why, "%s", w); longjmp(back, 1); }
static u64 arena1;                      /* the end of the page structures */
static u8 *slot_at(int c, int i) { return (u8 *)(cl[c].at + (u64)i * (cl[c].pages + 1) * PG); }
/* Lent memory (a case with bit 19): where a pointer would be null because the drawing goes no deeper or the arena is full, it gets an address of its own, and what lies there is drawn when
 * somebody first touches it. The address says the type (LENT + type << 32 | twelve drawn bits << 20), and what is drawn there is a function of the case and the address alone: two
 * sides that touch such places in another order, or one side that touches more of them, have the same memory. A place counts in the comparison once it has changed. */
#define LENT 0x200000000000UL
#define LENTN 0x200000000000UL          /* 2^13 types, 2^12 places of each, a megabyte a place */
#define LENTW 0x400000000000UL          /* so far behind each such page lies what it held at first */
struct part { u8 *p; size_t n; int ty; u8 *b; size_t l; };
static struct part L[4096]; static int nL;
static u8 *lend, *lend0;                /* while such a place is drawn: its next free byte */
static u8 *lend_take(size_t n, int align, int ty)
{
	size_t l = (n + PG - 1) & -PG; if (!l) l = PG;
	if (nL == 4096 || lend + l + PG > lend0 + (1UL << 20)) stop(FULL, "a lent place is full");
	int fl = MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE;
	if (mmap(lend, l, PROT_READ | PROT_WRITE, fl, -1, 0) != (void *)lend || mmap(lend + LENTW, l, PROT_READ | PROT_WRITE, fl, -1, 0) != (void *)(lend + LENTW)) stop(FULL, "no lent place");
	u8 *p = lend + l - ((n + align - 1) & -(u64)align);
	L[nL++] = (struct part){ p, n, ty, lend, l }; lend += l + PG;
	return p;
}
static struct part *part_of(u64 v) { for (int i = nL; i--; ) if (v - (u64)L[i].b < L[i].l) return L + i; return 0; }
static int lent_there(u64 v);           /* the place of an address drawn, if it is one; 0: nothing is there */
static u8 *take(size_t n, int align, int ty)
{
	if (lend) return lend_take(n, align, ty);
	int c = n <= PG ? 0 : n <= 8 * PG ? 1 : 2;
	if (n > 65 * PG) stop(FULL, "an object too large");
	while (c < 3 && cl[c].used == cl[c].n) c++;
	if (c == 3 || nO == 2048) stop(FULL, "the arena is full");
	int s = cl[c].used++;
	if (s >= cl[c].open) mprotect(slot_at(c, s), cl[c].pages * PG, PROT_READ | PROT_WRITE);
	u8 *p = slot_at(c, s) + cl[c].pages * PG - ((n + align - 1) & -(u64)align);
	O[nO++] = (struct obj){ p, n, ty, slot_at(c, s), cl[c].pages * PG };
	return p;
}
/* the structures of an object's pages, for one that lies in the arena itself */
static u64 *pages_of(const struct obj *o, size_t *n) { *n = (u64)o->b < PAGES ? o->l / PG * 8 : 0; return (u64 *)PAGEOF(o->b); }
static int tpage = -1;                  /* struct page itself, when the unit has it */
/* a page's structure (or a folio's, or several in a row) stands where the kernel's arithmetic puts it, for pages of the arena taken for it */
static u8 *take_page(size_t n, int ty)
{
	size_t np = (n + 63) / 64; u8 *d = take(np * PG, PG, -1), *p = (u8 *)PAGEOF(d);
	if (nO == 2048) stop(FULL, "the arena is full");
	O[nO++] = (struct obj){ p, n, ty, p, np * 64 };
	return p;
}
static int wild;                        /* a call of the last case ended elsewhere: it may have written anywhere */
static void arena_reset(void)
{
	if (wild) madvise((void *)DATA0, DATAN, MADV_DONTNEED);
	memset((void *)PAGES, 0, arena1 - PAGES);
	for (int c = 0; c < 3; c++) {
		size_t z = cl[c].pages * PG;
		/* a wild index may have written into a slot no object had */
		for (int i = 0; i < cl[c].open; i++) if (c == 0 || c == 1 && (wild || i < cl[c].used)) memset(slot_at(c, i), 0, z); else if (c > 1 && (wild || i < cl[c].used)) madvise(slot_at(c, i), z, MADV_DONTNEED);
		for (int i = cl[c].open; i < cl[c].used; i++) { madvise(slot_at(c, i), z, MADV_DONTNEED); mprotect(slot_at(c, i), z, PROT_NONE); }
	}
	for (int i = 0; i < nL; i++) munmap(L[i].b, L[i].l), munmap(L[i].b + LENTW, L[i].l);
	nL = 0; lend = 0;
	wild = 0;
	nO = 0; for (int i = 0; i < 3; i++) cl[i].used = 0;
}
static struct obj *obj_of(u64 v)
{
	if (v - LENT < LENTN) { static struct obj o; struct part *q = part_of(v); if (!q) return 0; o = (struct obj){ q->p, q->n, q->ty, q->b, q->l }; return &o; }
	for (int i = 0; i < nO; i++) { u8 *s = O[i].b; if (v >= (u64)s && v < (u64)s + O[i].l) return O + i; }
	return 0;
}
/* bytes readable at v (a stub reads what a pointer names only where something is) */
static size_t room(u64 v)
{
	if (v >= STACK && v < STACK + STACKN) return STACK + STACKN - v;
	if (v >= DATA0 && v < DATA0 + DATAN) return DATA0 + DATAN - v;
	if (v >= data0 && v < data1) return data1 - v;
	if (v >= ARENA && v < STACK) { struct obj *o = obj_of(v); return o ? (u64)o->b + o->l - v : 0; }
	if (v - LENT < LENTN) { struct part *q = part_of(v); if (!q && !lend && lent_there(v)) q = part_of(v); return q ? (u64)q->b + q->l - v : 0; }
	return 0;
}

/* ------------------------------------------------------------- the draws, by type */
static int calm;                        /* the object's or the call's kind: small numbers, or any */
static u64 seen[16]; static u32 nseen;  /* the case's numbers so far: a bound and what it bounds lie near each other more often than chance has it */
static u64 note(u64 v) { seen[nseen++ % 16] = v; return v; }
static u8 *held;                        /* the object being drawn */
/* a member the function (or one it calls) tests: with one of the numbers it is tested with, one beside it, each of its flags set or clear, or any number */
static u64 number(int size, int sgn);
static u64 tested(int size, int sgn, const u8 *p)
{
	int n = 0, none = 0; u64 v = 0, k = size >= 8 ? -1UL : (1UL << 8 * size) - 1; long off = held ? p - held : -1;
	if (off >= 0 && off < 1 << 20) for (int j = 0; j < FN[curf].m; j++) if (FN[curf].f[j].off == off) { if (FN[curf].f[j].v & k) n++; else if (!FN[curf].f[j].v) none = 1; }
	if (none && below(n ? 4 : 2) == 0) return note(0);           /* asked whether it is zero */
	if (!n || below(3) == 0) return number(size, sgn);
	int how = below(6), one = below(n);
	for (int j = 0; j < FN[curf].m; j++) if (FN[curf].f[j].off == off && FN[curf].f[j].v & k) { if (how < 2 ? !one-- : below(2)) v |= FN[curf].f[j].v; }
	if (how == 1) v += below(3) - 1; else if (how == 5) v = ~v;
	return note((u32)v - IMG0 < IMGN ? v ^ 0x80000000UL : v);
}
static int edging(void) { return cur->nov >> 20 & 1; }
/* a case with bit 20: what may count or index an array is, one time in four, below zero or above every whole there is */
static u64 edge(int size)
{
	static const i64 e[] = { -1, -2, -8, 0x7fffffff, -0x80000000L, 0x7fff, 0x8000, 0xffff, 0xff, 0x80, 1 << 20, 4097 };
	return (u64)e[below(sizeof e / sizeof *e)] & (size >= 8 ? -1UL : (1UL << 8 * size) - 1);
}
static u64 number(int size, int sgn)
{
	u64 v;
	if (edging() && below(4) == 0) return edge(size);
	if (nseen && below(6) == 0) {
		v = seen[below(nseen < 16 ? nseen : 16)] + below(7) - 3;
		return (u32)v - IMG0 < IMGN ? v ^ 0x80000000UL : v;
	}
	if (FN[curf].n && below(3) == 0) {      /* what the function itself asks for: one of its numbers, or some of its flags together, the others clear, or the reverse */
		const u64 *k = FN[curf].k; int m = FN[curf].own && below(4) ? FN[curf].own : FN[curf].n;
		switch (below(6)) {
		case 0: case 1: v = k[below(m)]; break;
		case 2: v = k[below(m)] + below(3) - 1; break;
		case 5: v = ~(k[below(m)] | (below(2) ? k[below(m)] : 0)); break;
		default: v = 0; for (int j = 1 + below(4); j; j--) v |= k[below(m)]; break;
		}
		return note((u32)v - IMG0 < IMGN ? v ^ 0x80000000UL : v);
	}
	switch (below(calm ? 12 : 20)) {
	case 0: case 1: case 2: case 3: v = 0; break;
	case 4: case 5: case 6: v = 1 + below(3); break;
	case 7: case 8: v = below(20); break;
	case 9: v = 1UL << below(size * 8); break;
	case 10: v = nD ? D[below(nD)] + (below(3) ? 0 : below(3) - 1) : below(300); break;
	case 11: v = below(300); break;
	case 12: v = -1UL - below(3); break;
	case 13: v = (1UL << (size * 8 - 1)) - below(2); break;
	case 14: v = (1UL << below(size * 8)) - 1; break;
	case 15: case 16: v = -(u64)below(below(3) ? 140 : 4096); break;
	case 17: v = rnd() >> below(64); break;
	default: v = rnd(); break;
	}
	return note((u32)v - IMG0 < IMGN ? v ^ 0x80000000UL : v);  /* no number is by chance an address of the image: those are compared by name */
}
static void put(u8 *p, int size, u64 v) { memcpy(p, &v, size > 8 ? 8 : size); }

static const char *const alpha[] = { "ab", "aAbBcCzZ", "abcxyz ,.", "0123456789abcdefABCDEFxX", " \t\nab=\",-", "a/.", "0123456789", "\x7f\x80\xc0\xe9\xff" "aZ@[`{" };
static char said[8][100]; static int nsaid;     /* the case's strings so far */
static u8 *string(int writable, size_t *cap)
{
	char w[1024]; size_t n = 0;
	switch (below(14)) {
	case 13: {                              /* what a kernel's parsers read: a card's address, a network's, a list of ranges, an identifier; one in three with a slip */
		u32 v[8]; for (int i = 0; i < 8; i++) v[i] = below(5) ? below(256) : (u32)number(4, 0);
		switch (below(6)) {
		case 0: case 1: { int c = below(5) ? ':' : '-'; n = sprintf(w, below(3) ? "%02x%c%02x%c%02x%c%02x%c%02x%c%02x" : "%02X%c%02X%c%02X%c%02X%c%02X%c%02X", v[0] & 255, c, v[1] & 255, c, v[2] & 255, c, v[3] & 255, c, v[4] & 255, c, v[5] & 255); break; }
		case 2: n = sprintf(w, below(2) ? "%u.%u.%u.%u" : "%u.%u.%u.%u/%u", v[0], v[1], v[2], v[3], v[4] & 31); break;
		case 3: n = sprintf(w, below(2) ? "%x:%x::%x:%x" : "%x:%x:%x:%x:%x:%x:%x:%x", v[0] & 0xffff, v[1] & 0xffff, v[2] & 0xffff, v[3] & 0xffff, v[4] & 0xffff, v[5] & 0xffff, v[6] & 0xffff, v[7] & 0xffff); break;
		case 4: n = sprintf(w, below(2) ? "%u-%u,%u" : "%u-%u:%u/%u,%u", v[0] & 63, (v[0] & 63) + (v[1] & 31), v[2] & 63, v[3] & 63, v[4] & 63); break;
		default: n = sprintf(w, "%08x-%04x-%04x-%04x-%04x%08x", v[0], v[1] & 0xffff, v[2] & 0xffff, v[3] & 0xffff, v[4] & 0xffff, v[5]);
		}
		if (!below(3)) w[below(n)] = "0:.-gz,\0"[below(8)];
		if (!below(6)) w[n++] = '\n';
		w[n] = 0; n = strlen(w); break; }
	case 12: if (nsaid) { n = strlen(strcpy(w, said[below(nsaid)])); goto same; } /* one of the case's again: a name and what is looked up */ /* fall through */
	case 8: if (nsaid) {                    /* a part of one of the case's, or that one again */
		const char *q = said[below(nsaid)]; size_t k = strlen(q), a = below(2) ? 0 : below(k + 1), b = below(2) ? k : a + below(k - a + 1);
		memcpy(w, q + a, b - a); n = b - a; break; } /* fall through */
	case 9: case 10: {                      /* words and numbers in a list, as options and tables are written */
		static const char seps[] = ",,,, =:;-.\n/"; char sep = seps[below(sizeof seps - 1)];
		for (int i = 1 + below(5); i; i--) {
			if (nsaid && below(3) == 0) n += sprintf(w + n, "%.40s", said[below(nsaid)]);
			else if (nQ && below(3) == 0) n += sprintf(w + n, "%.40s", Q[below(nQ)]);
			else if (below(2)) n += sprintf(w + n, below(3) ? "%ld" : "0x%lx", (long)(int)(below(6) ? note(below(40) - 4) : number(4, 1)));
			else if (below(3) == 0) n += sprintf(w + n, "%s", (const char *[]){ "%d", "%s", "%u", "%x", "%o", "%%", "%5s", "%2d" }[below(8)]);
			else w[n++] = "abcxyz\"'"[below(8)];
			if (i > 1) w[n++] = below(6) ? sep : seps[below(sizeof seps - 1)];
		}
		break; }
	case 0: case 1: if (nQ) { n = strlen(strcpy(w, Q[below(nQ)])); break; } /* fall through */
	case 2: case 11: { static const char *const f[] = { "%lu", "%ld", "0x%lx", "0%lo", "%lx" }; n = sprintf(w, f[below(5)], number(8, 0)); break; }
	default: { const char *a = alpha[below(8)]; size_t k = strlen(a); n = below(4) ? below(12) : below(12) ? below(90) : 90 + below(300); for (size_t i = 0; i < n; i++) w[i] = a[below(k)]; }
	}
	/* one of the dictionary's inside a text, an end added, a character changed */
	if (n < 200 && nQ && below(5) == 0) { const char *q = Q[below(nQ)]; size_t k = strlen(q), s = below(n + 1); memmove(w + s + k, w + s, n - s); memcpy(w + s, q, k); n += k; }
	if (n && below(6) == 0) w[below(n)] = 1 + below(255);
	if (n && below(12) == 0) w[below(n)] = "\xa0\x80\xff\x7f\x0b\x1f\xdf\xe0"[below(8)];        /* a space above ASCII, the ends of the classes */
same:
	w[n] = 0;
	if (nsaid < 8 && n < 100) strcpy(said[nsaid++], w);
	size_t more = writable ? below(3) * 32 : 0;
	u8 *p = take(n + 1 + more, 1, -1);
	memcpy(p, w, n + 1);
	*cap = n + 1 + more;
	return p;
}

static void fill(int ty, u8 *p, int depth, int zero);
static u64 pointer(int ty, int depth, int hint, i64 a, size_t *cap);
static u64 callback(int fty) { return cbs[fty] < 0 ? 0 : STUB0 + 16 * (cbs[fty] + below(2)); }

/* a list of blank nodes, each inside a page of zeros, so its container reads as zeros */
static void list(u8 *head, int depth)
{
	u8 *h = head, *prev = h;
	for (int n = depth > 1 ? (below(4) ? 0 : 1 + below(2)) : below(3) ? 0 : 1 + below(9); n && nO < 1500; n--) {
		u8 *x = take(4096, 8, -1) + 2048;
		if (below(2)) for (int k = 1 + below(8); k; k--) {      /* what holds the node, in half of them: some numbers and addresses near it, so that what is read of it tells */
			i64 at = 8 * ((i64)below(48) - 16); if (at == 0 || at == 8) continue;
			u64 v = below(4) && nO < 1500 ? (u64)take(2048, 8, -1) : number(8, 0); memcpy(x + at, &v, 8);
		}
		memcpy(prev, &x, 8); memcpy(x + 8, &prev, 8); prev = x;
	}
	memcpy(prev, &h, 8); memcpy(h + 8, &prev, 8);
}
static const struct { const char *f, *a; } fmts[] = { { "", "" }, { "plain", "" }, { "%d", "d" }, { "a%ub", "d" }, { "%lx:%s", "ls" }, { "%s", "s" }, { "%5d|%-8s|", "ds" }, { "%c%%\n", "c" } };
static int fmt;
static void words(u64 *w, int from)     /* the arguments of the drawn format */
{
	for (int i = 0; fmts[fmt].a[i]; i++) {
		size_t c; int k = fmts[fmt].a[i];
		w[from + i] = k == 's' ? (u64)string(0, &c) : k == 'c' ? 'a' + below(26) : k == 'd' ? (u32)number(4, 1) : number(8, 0);
	}
}
static int arm[2], arms;                /* which members the next unions take, as the tag drawn before them says */
/* the members of one structure or the arguments of one call: what is a length after what it measures */
static u64 object(int ty, int depth, int count);
static int most;
static void members(const struct mem *m, int n, u8 *base, int arg, int depth, int zero)
{
	size_t cap[n + 1]; u64 last = 0; int lt = -1, li = 0;
	memset(cap, 0, sizeof cap);
	for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
		int late = m[i].hint == HLEN || m[i].hint == HBITS;
		if (late != pass) continue;
		const struct ty *t = T + m[i].ty;
		u8 *p = base + (arg ? 0 : m[i].off);
		if (arg) p = base + m[i].off;
		u64 v = 0;
		switch (m[i].hint) {
		case HLEN: case HBITS: {
			size_t c = cap[m[i].a] / (m[i].b ? m[i].b : 1) * (m[i].hint == HBITS ? 8 : 1);
			if (arg && m[i].a >= 0 && m[i].a < n && T[m[m[i].a].ty].k == 'p' && T[T[m[m[i].a].ty].to].k == 's' && FN[curf].own >= 16 && below(4)) { put(p, t->size, FN[curf].k[below(FN[curf].own)]); continue; }      /* a number after a structure, and a switch in the function: no count but what to do */
			if (edging() && below(3) == 0) v = below(2) ? edge(t->size) : below(2) ? c + 1 + below(8) : 2 * c;
			else switch (below(12)) { case 0: v = 0; break; case 1: v = number(t->size, t->sgn); break; case 2: case 3: case 4: v = below(c + 1); break; case 5: v = c ? c - 1 : 0; break; default: v = c; }
			if (m[i].bits) goto bits;
			put(p, t->size, v); continue; }
		case HCONST: v = m[i].a; if (m[i].bits) goto bits; put(p, t->size, v); continue;
		case HRANGE: if (t->k == 'a' && T[t->to].k == 'i') { for (int k = 0; k < t->n; k++) put(p + (u64)k * T[t->to].size, T[t->to].size, m[i].a + below(m[i].b - m[i].a + 1)); continue; }
			v = m[i].a + below(m[i].b - m[i].a + 1); if (m[i].bits) goto bits; put(p, t->size, v); continue;
		case HTAG: { int k = below(m[i].a), b = m[i].b >> 8 * k & 0xff; put(p, t->size, k); arm[0] = b & 15; arm[1] = b >> 4; arms = 2; continue; }
		case HBYTES: { u8 *x = take(m[i].a, 1, -1); u64 w = 0; for (int k = 0; k < m[i].a; k++) { if (k % 8 == 0) w = rnd(); x[k] = w >> k % 8 * 8; } u64 q = (u64)x; put(p, 8, q); cap[i] = m[i].a; continue; }
		case HMASK: put(p, t->size, number(8, 0) & (u64)m[i].a); continue;
		case HUP: { struct obj *o = obj_of((u64)p); if (o && o->ty == m[i].b) { put(p, 8, (u64)o->p + (p - o->p) / T[o->ty].size * T[o->ty].size); cap[i] = T[o->ty].size; continue; }
			int x = 0; while (x < nX && !(X[x].ty == m[i].b && (u64)p - X[x].at < (u64)X[x].size)) x++;
			if (x < nX) { put(p, 8, X[x].at); cap[i] = X[x].size; continue; } break; }
		case HALONE: { u64 a = (u64)p; memcpy(p, &a, 8); memcpy(p + 8, &a, 8); continue; }
		case HCHAIN: {                          /* list nodes one after the other, the last's next null */
			u64 first = 0; u8 *prev = 0;
			for (int k = below(7); k > 0; k--) { u8 *x = take(2048, 8, -1); if (prev) memcpy(prev, &x, 8); else first = (u64)x; prev = x; }
			put(p, 8, first); continue; }
		case HKIDS: {                           /* a list of up to three of a structure, linked by a member, and their pointer back */
			u8 *prev = p; u64 h = (u64)p; int off = m[i].b & 0xffff, up = m[i].b >> 16 & 0xffff, mine = m[i].b >> 32;
			if (zero || depth > 1) { list(p, 9); continue; }
			for (int k = below(4); k && nO < most; k--) { u8 *x = (u8 *)object(m[i].a, depth + 1, 1); u64 b = h - mine, y = (u64)x + off; if (up != 0xffff) memcpy(x + up, &b, 8); memcpy(prev, &y, 8); memcpy((u8 *)y + 8, &prev, 8); prev = (u8 *)y; }
			memcpy(prev, &h, 8); memcpy(p + 8, &prev, 8); continue; }
		case HZERO: continue;
		case HREF: v = below(6) ? 1 + below(3) : 0; if (t->size <= 8 && !m[i].bits) { put(p, t->size, v); continue; } break;
		case HFMT: { fmt = below(sizeof fmts / sizeof *fmts); size_t l = strlen(fmts[fmt].f) + 1; u8 *q = take(l, 1, -1); memcpy(q, fmts[fmt].f, l); put(p, 8, (u64)q); continue; }
		case HARGS: {                           /* a va_list of the format's arguments, all on its overflow area */
			u64 *w = (u64 *)take(64, 8, -1), *va = (u64 *)take(24, 8, -2);
			words(w, 0); ((u32 *)va)[0] = 48; ((u32 *)va)[1] = 176; va[1] = (u64)w; va[2] = 0; put(p, 8, (u64)va); continue; }
		}
		if (m[i].bits) {
			v = zero ? 0 : number(t->size, 0);
bits:;			u64 w = 0; int by = (m[i].bitoff + m[i].bits + 7) / 8; memcpy(&w, p, by > 8 ? 8 : by);
			u64 k = (m[i].bits == 64 ? 0 : 1UL << m[i].bits) - 1;
			w = (w & ~(k << m[i].bitoff)) | (v & k) << m[i].bitoff; memcpy(p, &w, by > 8 ? 8 : by);
			continue;
		}
		if (t->k == 'p') { if (!zero || arg) {
			/* two addresses side by side of one scalar's kind: half the time into one buffer, its end the likeliest */
			if (lt == t->to && T[t->to].k == 'i' && last && cap[li] && below(2)) { v = last + (below(3) ? cap[li] - (T[lt].sem == 1) : below(cap[li] + 1)) / T[lt].size * T[lt].size; cap[i] = last + cap[li] - v; }
			else { v = pointer(m[i].ty, depth, m[i].hint, m[i].a, &cap[i]); last = v; lt = t->to; li = i; }
			memcpy(p, &v, 8); } }
		else { fill(m[i].ty, p, depth, zero); cap[i] = t->size; }
	}
}
static void fill(int ty, u8 *p, int depth, int zero)
{
	const struct ty *t = T + ty;
	switch (t->k) {
	case 'i': if (!zero) { if (t->n == 1) put(p, 1, below(2)); else { put(p, t->size, tested(t->size > 8 ? 8 : t->size, t->sgn, p)); if (t->size > 8) put(p + 8, 8, below(3) ? 0 : rnd()); } } break;
	case 'e': if (!zero) put(p, t->size, t->nmem ? (u64)M[t->mem + below(t->nmem)].a : number(t->size, 1)); break;
	case 'p': if (!zero) { size_t c; u64 v = pointer(ty, depth, 0, 0, &c); memcpy(p, &v, 8); } break;
	case 'a': if ((T[t->to].k == 'i' || T[t->to].k == 'e' || T[t->to].k == 'p') && zero) break;
		for (int i = 0, plain = T[t->to].k == 'i' || T[t->to].k == 'e'; i < t->n && (i < 64 || T[t->to].k != 'p') && (i < 512 || !plain); i++) fill(t->to, p + (u64)i * T[t->to].size, depth, zero || i >= 512); break;
	case 's':
		if (t->sem == SLIST) { list(p, depth); break; }
		if (t->sem == SHEAD) break;
		if (t->sem == SNODE) { if (!zero && below(4) == 0) { u8 *x = take(2048, 8, -1); u64 a = (u64)p; memcpy(p + 8, &x, 8); memcpy(x, &a, 8); } break; }     /* a node in a table's chain, the last one */
		if (t->sem == SCALM) { for (int i = 0; i < t->nmem; i++) if (!M[t->mem + i].bits) fill(M[t->mem + i].ty, p + M[t->mem + i].off, depth, 1); break; }
		if (t->sgn && t->nmem) {                /* a union: one of its members */
			int k = arms ? arm[--arms] : (int)below(t->nmem);
			const struct mem *m = M + t->mem + k % t->nmem; members(m, 1, p, 0, depth, zero); break;
		}
		members(M + t->mem, t->nmem, p, 0, depth, zero);
		if (t->sem == SQSTR && !zero && below(8)) { size_t c; u8 *s = string(0, &c); put(p + 8, 8, (u64)s); if (below(8)) put(p + 4, 4, strlen((char *)s)); }        /* a name and its length */
		break;
	}
}
#define OLD 0xb9                        /* what memory held before: in the padding of all that is drawn, and (KH_OLD) on the stack a call finds */
static int old;
static int soft, left;                  /* pads as a reader: the old bytes still there counted, and made zeros */
static int uncut;                       /* (after a call) an address of the image or of the stack that lies over padding stays whole: half of it would be compared as a number */
static int address_at(const u8 *q) { u64 v; memcpy(&v, (const void *)((u64)q & ~7UL), 8); return v - IMG0 < IMGN || v - STACK < STACKN; }
#define PAD(b) do { if (uncut && address_at(p + (b))) break; if (!soft) p[b] = OLD; else if (p[b] == OLD) { left++; p[b] = 0; } } while (0)
/* the bytes of a structure that no member has: each side's writes to them, or its leaving them, then show */
static void pads(int ty, u8 *p)
{
	const struct ty *t = T + ty;
	if (t->k == 'a') { if (T[t->to].k == 's' || T[t->to].k == 'a') for (int i = 0; i < t->n && i < 512; i++) pads(t->to, p + (u64)i * T[t->to].size); return; }
	if (t->k != 's' || t->sgn || !t->nmem || t->sem == SLIST) return;
	int end = 0;
	for (int i = 0; i < t->nmem; i++) {
		const struct mem *m = M + t->mem + i; int z = m->bits ? (m->bitoff + m->bits + 7) / 8 : T[m->ty].size;
		for (int b = end; b < m->off; b++) PAD(b);
		if (!m->bits) pads(m->ty, p + m->off);
		if (m->off + z > end) end = m->off + z;
	}
	for (int b = end; b < t->size; b++) PAD(b);
}
#define DEPTH 3
static int deep = DEPTH;
static int most = 400;                  /* objects a case may have before its pointers are null; large variables leave a call's arguments room of their own */
/* the second draw's memory of no type (what a function's every first draw ended on): large; of its words one in two is an address of it or of two more such pieces, so that a
 * way from address to address goes on, the others numbers or nothing */
static void blob(u8 *p, size_t n)
{
	u8 *b[3] = { p, take(512, 8, -1), take(512, 8, -1) }; size_t z[3] = { n, 512, 512 };
	int few = below(3) + 1;
	for (int k = 0; k < 3; k++) for (size_t i = 0; i + 8 <= z[k]; i += 8) {
		int w = below(8); u64 v = w < 2 ? 0 : w < 2 + 2 * few - (few == 3) ? (u64)b[below(3)] + (below(4) ? 0 : 8 * below(8)) : number(w & 1 ? 8 : 4, 0);
		memcpy(b[k] + i, &v, 8);
	}
}
static u64 object(int ty, int depth, int count)
{
	const struct ty *t = T + ty;
	int size = t->size, was = calm;
	if (t->k == 'x' || size == 0) { u64 p = (u64)take(64, 8, ty); return p; }
	u8 *p = t->sem == SPAGE && !lend ? take_page((size_t)size * count, ty) : take((size_t)size * count + (t->n < 0 ? deep > DEPTH ? 992 : 64 : 0), 8, ty);        /* a flexible array's room behind it */
	if (t->n < 0 && deep > DEPTH && t->sem != SPAGE) blob(p + (size_t)size * count, 992);
	calm = below(3) != 0; u8 *outer = held;
	for (int i = 0; i < count; i++) { held = p + (u64)i * size; fill(ty, held, depth, 0); pads(ty, p + (u64)i * size); }
	calm = was; held = outer;
	return (u64)p;
}
/* an object of a type already there, by itself or inside a larger one */
static u64 there(int to)
{
	const struct ty *t = T + to;
	for (int i = 0, k = below(nO + 1); i < nO; i++) {
		struct obj *o = O + (k + i) % nO;
		if (o->ty == to) return (u64)o->p;
		if (t->sem == SUP && t->cons && o->ty >= 0 && o->ty == M[t->to].ty) return (u64)o->p + M[t->to + below(t->cons)].off;
		for (int c = 0; c < t->cons; c++) if (o->ty >= 0 && o->ty == M[t->to + c].ty && (t->sem != SPAGE || T[o->ty].sem == SPAGE)) return (u64)o->p + M[t->to + c].off;       /* a copy of a page's structure is no page */
	}
	return 0;
}
/* a new one: inside one of the larger ones the unit's text names, since a function given the part may step out to the whole */
static u64 inside(int to, int depth)
{
	const struct ty *t = T + to;
	if (!t->cons) return object(to, depth, 1);
	const struct mem *c = M + t->to + below(t->cons);
	if (t->sem == SPAGE && T[c->ty].sem != SPAGE) return object(to, depth, 1);
	return object(c->ty, depth, 1) + c->off;
}
static int lending(void) { return cur->nov >> 19 & 1; }
/* how many bytes a place of a type has; nT: of no type */
static size_t lent_size(int ty)
{
	if (ty == nT) return 4 * PG;
	const struct ty *t = T + ty; size_t n = t->k == 's' ? t->size : t->size ? (512 + t->size - 1) / t->size * t->size : 0;
	return t->k == 's' && t->n < 0 ? n + 992 : n;
}
static u8 *lent_at(int ty, u64 slot) { size_t n = lent_size(ty), l = (n + PG - 1) & -PG; return (u8 *)slot + (1 << 16) + l - ((n + 7) & -8UL); }
static u64 lent(int to)
{
	if (T[to].k == 'v' && T[to].nmem && below(2)) to = M[T[to].mem + below(T[to].nmem)].ty;
	const struct ty *t = T + to; int ty = to, off = 0;
	if (t->k == 'f') return callback(to);
	if (t->k == 'v' || t->k == 'x' || t->size == 0) ty = nT, off = 2 * PG;           /* (its middle: who steps out of it to a larger one finds words there as well) */
	else if (t->k == 's' && t->cons) { const struct mem *c = M + t->to + below(t->cons); if (t->sem != SPAGE || T[c->ty].sem == SPAGE) ty = c->ty, off = c->off; }
	if (ty >= 1 << 13 || lent_size(ty) == 0 || lent_size(ty) > 128 * PG) return 0;
	return (u64)lent_at(ty, LENT + ((u64)ty << 32 | (rnd() >> 20 & 0xfff) << 20)) + off;
}
static void lent_words(u8 *p, size_t n)
{
	for (size_t i = 0; i + 8 <= n; i += 8) { int w = below(8); u64 v = w < 3 ? 0 : w < 5 ? (u64)lent_at(nT, LENT + ((u64)nT << 32 | (rnd() >> 20 & 0xfff) << 20)) + 2 * PG + 8 * below(16) : number(w & 1 ? 8 : 4, 0); memcpy(p + i, &v, 8); }
}
static void scrub_words(u64 *p, size_t n);
static int lent_there(u64 v)
{
	u64 slot = v & -(1UL << 20); int ty = (slot - LENT) >> 32, first = nL;
	if (v - LENT >= LENTN || lend || ty > nT || nT >= 1 << 13 || !lent_size(ty) || lent_size(ty) > 128 * PG) return 0;
	u8 *want = lent_at(ty, slot), *b = (u8 *)((u64)slot + (1 << 16));
	if ((u8 *)v < b || (u8 *)v >= b + ((lent_size(ty) + PG - 1) & -PG)) return 0;       /* outside of it, or in what its own strings and lists have: there already, or never */
	for (int i = 0; i < nL; i++) if (L[i].b == b) return 0;
	/* the draws' state is the place's own, and the case's comes back behind it */
	static struct { u64 stream, place, seen[16]; u32 nseen; int calm, nsaid, arms, arm[2], fmt, curf; u8 *held; char said[8][100]; } was;
	was.stream = stream; was.place = place; memcpy(was.seen, seen, sizeof seen); was.nseen = nseen; was.calm = calm; was.nsaid = nsaid; was.arms = arms; memcpy(was.arm, arm, sizeof arm);
	was.fmt = fmt; was.curf = curf; was.held = held; memcpy(was.said, said, sizeof said);
	stream = 1UL << 30 | (slot - LENT) >> 20; place = 0; nseen = 0; nsaid = 0; arms = 0; fmt = 0; curf = cur->f; lend0 = (u8 *)slot; lend = b;
	u8 *p = lend_take(lent_size(ty), 8, ty == nT ? -1 : ty);
	if (p != want) die("a lent place is not where its address says");
	calm = below(3) != 0;
	if (ty == nT) lent_words(p, lent_size(ty));
	else if (T[ty].k == 's') { held = p; fill(ty, p, 2, 0); pads(ty, p); if (T[ty].n < 0) lent_words(p + T[ty].size, 992); }
	else { held = 0; for (size_t i = 0; i + T[ty].size <= lent_size(ty); i += T[ty].size) fill(ty, p + i, 2, 0); }
	for (int i = first; i < nL; i++) { scrub_words((u64 *)L[i].b, L[i].l / 8); memcpy(L[i].b + LENTW, L[i].b, L[i].l); }
	lend = 0;
	stream = was.stream; place = was.place; memcpy(seen, was.seen, sizeof seen); nseen = was.nseen; calm = was.calm; nsaid = was.nsaid; arms = was.arms; memcpy(arm, was.arm, sizeof arm);
	fmt = was.fmt; curf = was.curf; held = was.held; memcpy(said, was.said, sizeof said);
	return 1;
}
static u64 canon(u64 v);
/* a copy of what an object holds now: an address of the image the unit stored there goes by its name's number, the same on both sides */
static void again(u8 *p, const u8 *q, size_t n)
{
	for (size_t i = 0; i < n; i++) {
		u64 at = (u64)(q + i), w = *(u64 *)(at & ~7UL);
		p[i] = w - IMG0 < IMGN ? canon(w) >> at % 8 * 8 : q[i];
	}
}
static u64 pointer(int ty, int depth, int hint, i64 a, size_t *cap)
{
	int to = T[ty].to, con = T[ty].cons;
	const struct ty *t = T + to;
	*cap = 0;
	if (t->k == 'f') return depth && below(12) == 0 ? 0 : callback(to);
	if (hint == HOWN) for (int i = 0; i < nZ; i++) if (Z[i].rw && Z[i].ty == to) { *cap = t->size; return Z[i].at; }
	if (hint == HOWN) for (int i = 0; i < nX; i++) if (X[i].ty == to) { *cap = t->size; return X[i].at; }          /* or for an imported variable */
	if (hint == HOWN && !lend) for (int i = 0; i < nX; i++) if (T[X[i].ty].k == 'p' && T[X[i].ty].to == to && X[i].size == 8) { u64 *x = (u64 *)X[i].at; if (room(*x) < (size_t)t->size) *x = pointer(ty, 0, HOBJ, 0, cap); *cap = t->size; return *x; }     /* or where one points: the first of a table */
	if (hint != HOBJ && below(depth ? 8 : 24) == 0) return 0;
	if (lend) { if (t->k == 'i' && t->sem == 1) return (u64)string(!con, cap); *cap = t->size > 0 ? t->size : 2 * PG; return lent(to); }
	if (depth > deep || (nO > most && hint != HOBJ) || (lending() && t->size > 60 * (int)PG)) { if (!lending()) return 0; *cap = t->size > 0 ? t->size : 2 * PG; return lent(to); }
	if (t->k == 'i' && t->sem == 1) return (u64)string(!con, cap);
	if (t->k == 's' && con && nZ) { int n = 0; for (int i = 0; i < nZ; i++) n += Z[i].ty == to && !Z[i].rw;
		if (n && below(3) == 0) { n = below(n); for (int i = 0; i < nZ; i++) if (Z[i].ty == to && !Z[i].rw && !n--) { *cap = t->size; return Z[i].at; } } }
	if (t->k == 's' && nO && below(3) != 0) { u64 p = there(to); if (p) { *cap = t->size; return p; } }
	if (t->k == 'v' && depth && t->nmem && below(2)) return inside(M[t->mem + below(t->nmem)].ty, depth + 1);      /* an untyped word: one of the unit's structures */
	if (t->k == 'v' || (t->k == 'i' && t->size == 1)) {
		if (deep > DEPTH && t->k == 'v' && below(3)) { size_t n = 8 * (64 + below(60)); u8 *p = take(n, 8, -1); blob(p, n); *cap = n; return (u64)p; }
		size_t n = below(3) ? below(33) : below(200);
		if (t->k == 'v' && n < 16) n += 16;
		int off = below(3) ? 0 : below(8), kind = below(5);
		u8 *p = take(n + off, t->k == 'v' && !off ? 8 : 1, -1);
		/* the case's last buffer again, one byte changed: a comparison's equal part */
		struct obj *l = nO > 1 ? O + nO - 2 : 0;
		if (kind == 0 && l && l->ty == -1 && l->n >= n) { again(p, l->p, n); if (n && below(2)) p[below(n)]++; }
		else if (kind == 1) memset(p, below(2) ? 0 : below(256), n);
		else { u64 w = 0; for (size_t i = 0; i < n; i++) { if (i % 8 == 0) w = kind == 2 ? rnd() & 0x0303030303030303UL : rnd(); p[i] = w >> i % 8 * 8; } }
		if (tpage >= 0 && t->k == 'v' && below(2)) fill(tpage, (u8 *)PAGEOF(p), deep + 1, 0);       /* a page somebody holds, not a free one */
		*cap = n; return (u64)p;
	}
	if (t->k == 'p' && depth) { size_t c; int n = 1 + below(below(2) ? 3 : 12); u8 *p = take(8 * n, 8, to); for (int i = 0; i < n; i++) { u64 v = pointer(to, depth + 1, 0, 0, &c); memcpy(p + 8 * i, &v, 8); } *cap = 8 * n; return (u64)p; }
	int few = t->k == 's' && depth == 0 && t->size <= 64 && below(2);       /* a small structure is often a table's row */
	int n = few ? 1 + below(6) : t->k == 's' ? (a && hint == HNONE ? 1 + below(3) : 1) : t->k == 'p' ? 1 + below(3) : below(3) ? 1 + below(6) : 1 + below(40);
	u64 p;
	if (t->cons) n = 1;                     /* a part of a larger structure: a function may step out to the whole, and beside an array's element stands another element */
	p = t->k == 's' && n == 1 ? inside(to, depth + 1) : object(to, depth + 1, n);
	if (few && n > 1 && below(2)) memset((u8 *)p + (u64)(n - 1) * t->size, 0, t->size);     /* and its last row an empty one */
	*cap = (size_t)n * (t->size ? t->size : 1);
	return p;
}

/* ------------------------------------------------------------- the log, in canonical words */
static char lg[1 << 16]; static size_t ln;
static int loud;
static void say(const char *f, ...)
{
	va_list a; va_start(a, f);
	if (ln < sizeof lg - 1) { int r = vsnprintf(lg + ln, sizeof lg - ln, f, a); ln += r > 0 ? r : 0; if (ln > sizeof lg - 1) ln = sizeof lg - 1; }
	va_end(a);
}
static struct sym *sym_of(u64 v)
{
	int a = 0, b = nY;
	while (a < b) { int m = (a + b) / 2; if (Y[m].at <= v) a = m + 1; else b = m; }
	return a && (v < Y[a - 1].at + Y[a - 1].size || (v == Y[a - 1].at)) ? Y + a - 1 : 0;
}
/* the address where a named variable of the unit's image begins */
static int starts(u64 v) { struct sym *s = v - IMG0 < IMGN && !(v >= text0 && v < text1) ? sym_of(v) : 0; return s && s->id && s->at == v; }
static u64 hstr(const char *s, size_t n) { u64 h = 0xcbf29ce484222325UL; while (n--) h = (h ^ (u8)*s++) * 0x100000001b3UL; return mix(h); }
extern u8 _end[], __executable_start[], etext[];
/* a warning's entry (a kernel with GENERIC_BUG and DEBUG_BUGVERBOSE): places relative to their own fields; what it says is its format, its file, its line and its flags */
struct bug { int at, format, file; unsigned short line, flags; };
extern struct bug __start___bug_table[] __attribute__((weak)), __stop___bug_table[] __attribute__((weak));
static const struct bug *bug_of(u64 v) { return v >= (u64)__start___bug_table && v < (u64)__stop___bug_table && (v - (u64)__start___bug_table) % sizeof(struct bug) == 0 ? (const struct bug *)v : 0; }
static const char *rel(const int *p) { return *p ? (const char *)p + *p : ""; }
/* a word as both sides see it: an address of the unit's image by its symbol, of a text without one by its text, the stack's as one */
static u64 canon(u64 v)
{
	if (v - IMG0 < (u64)_end - IMG0) {
		struct sym *s = sym_of(v);
		if (s && s->id && !(v != s->at && v >= text0 && v < text1)) return mix(s->id * 0x9e3779b97f4a7c15UL) + (v - s->at);
		if (v >= (u64)__executable_start && v < (u64)etext) return 0x7e7e7e7e;      /* a return address: which one, inlining says */
		const struct bug *b = bug_of(v);
		if (b) return hstr(rel(&b->format), strlen(rel(&b->format))) ^ hstr(rel(&b->file), strlen(rel(&b->file))) * 3 ^ (b->line * 65536UL + b->flags);
		if (v < text0 || v >= text1) { const char *p = (const char *)v; return hstr(p, strnlen(p, 128)); }
		return 0x7e7e7e7e;
	}
	if (v - STACK < STACKN) return 0x57ac57ac57acUL;
	return v;
}
static void say_word(u64 v)
{
	if (v - IMG0 < (u64)_end - IMG0) {
		struct sym *s = sym_of(v);
		if (s && s->id && !(v != s->at && v >= text0 && v < text1)) say("#%lx+%lx", s->id, v - s->at);
		else if (v >= (u64)__executable_start && v < (u64)etext) say("text?");
		else if (bug_of(v)) { const struct bug *b = bug_of(v); say("a warning{%s:%d %x \"%.60s\"}", rel(&b->file), b->line, b->flags, rel(&b->format)); }
		else if (v < text0 || v >= text1) say("\"%.60s\"", (const char *)v);
		else say("text?");
	} else if (v - STACK < STACKN) say("stack");
	else if (v >= STUB0 && v < STUB0 + 16UL * nS && v % 16 == 0) say("&%s", S[(v - STUB0) / 16].name);
	else say("%lx", v);
}
static int holes_old, holes_any;       /* structures on the stack given to an import: how many with a byte of padding that is an old one, and how many with one that isn't zero */
static void holes(int ty, const u8 *p, int *o, int *a)
{
	const struct ty *t = T + ty; int end = 0;
	if (t->k == 'a') { if (T[t->to].k == 's' || T[t->to].k == 'a') for (int i = 0; i < t->n && i < 512; i++) holes(t->to, p + (u64)i * T[t->to].size, o, a); return; }
	if (t->k != 's' || t->sgn || !t->nmem || t->sem == SLIST) return;
	for (int i = 0; i <= t->nmem; i++) {
		const struct mem *m = M + t->mem + i; int off = i == t->nmem ? t->size : m->off;
		for (int b = end; b < off; b++) *o |= p[b] == OLD, *a |= p[b] != 0;
		if (i == t->nmem) break;
		int z = m->bits ? (m->bitoff + m->bits + 7) / 8 : T[m->ty].size;
		if (!m->bits) holes(m->ty, p + m->off, o, a);
		if (m->off + z > end) end = m->off + z;
	}
}
static void say_val(int ty, const u8 *p, int deep)
{
	const struct ty *t = T + ty; u64 v = 0;
	switch (t->k) {
	case 'i': case 'e': memcpy(&v, p, t->size > 8 ? 8 : t->size);
		{ u64 w = v; if (t->size == 8 && (starts(w) || starts(w = v - 0x80000000UL))) { if (w != v) say("physical "); say_word(w); break; } }    /* a variable's address as a number, or its physical one */
		if (t->size == 8 && v >= IMG0 && v < (u64)_end && !(v >= data0 && v < data1)) say("code"); else say("%lx", v);         /* the caller's address, given as a number */
		break;
	case 'p': {
		const struct ty *o = T + t->to;
		memcpy(&v, p, 8);
		if (o->sem == SVALIST) { say("va"); break; }       /* the list or a copy of it: its place is each compiler's own */
		if (o->k == 's' && !o->size && v) { say("an empty one"); break; }  /* an object of no bytes has no place of its own */
		say_word(v);
		size_t r = room(v);
		if (deep && o->k == 'i' && o->sem == 1 && r) { size_t n = strnlen((char *)v, r > 200 ? 200 : r); if (n < r) say("\"%.*s\"", (int)n, (char *)v); }
		else if (deep && v - STACK < STACKN && o->k != 'f' && o->k != 'v' && o->size && o->size <= 256 && r >= (size_t)o->size) { say("->"); say_val(t->to, (u8 *)v, 0);
			int h = 0, a = 0; holes(t->to, (u8 *)v, &h, &a); holes_old += h; holes_any += a; }
		break; }
	case 'a': say("["); for (int i = 0; i < t->n && i < 32; i++) { say_val(t->to, p + (u64)i * T[t->to].size, 0); say(" "); } say("]"); break;
	case 's':
		if (t->sgn) {                           /* a union: which member is not known, but where each fills it the word is one */
			int full = t->size <= 8 && t->nmem;
			for (int i = 0; i < t->nmem; i++) { const struct mem *m = M + t->mem + i; if (m->bits || T[m->ty].size != t->size || T[m->ty].k == 's' || T[m->ty].k == 'a') full = 0; }
			say("U"); if (full) { memcpy(&v, p, t->size); say_word(v); }
			break;
		}
		say("{");
		for (int i = 0; i < t->nmem && i < 64; i++) {
			const struct mem *m = M + t->mem + i;
			if (m->bits) { int by = (m->bitoff + m->bits + 7) / 8; memcpy(&v, p + m->off, by > 8 ? 8 : by); say("%lx ", v >> m->bitoff & ((m->bits == 64 ? 0 : 1UL << m->bits) - 1)); v = 0; }
			else { say_val(m->ty, p + m->off, 0); say(" "); }
		}
		say("}"); break;
	default: say("?");
	}
}

/* ------------------------------------------------------------- a call into an import */
struct frame { u64 r[6], rax, r10, r11, idx, ret, st[]; };
static u32 calls_out;
/* the words of arguments by the psABI: each parameter's bytes in one place */
/* a structure's eightbytes that some member lies in, or -1 for one passed in memory: a member off its alignment (the psABI's class MEMORY) */
static int eights(int ty, int at)
{
	const struct ty *t = T + ty; int r = 0;
	if (t->k == 'a') { for (int i = 0; i < t->n; i++) { int e = eights(t->to, at + i * T[t->to].size); if (e < 0) return -1; r |= e; } return r; }
	if (t->k != 's') { if (!t->size) return 0; if (at % (t->size > 16 ? 16 : t->size)) return -1; return 1 << at / 8 | 1 << (at + t->size - 1) / 8; }
	for (int i = 0; i < t->nmem; i++) {
		const struct mem *m = M + t->mem + i; int e;
		if (m->bits) { int b = m->off * 8 + m->bitoff; e = 1 << (at * 8 + b) / 64 | 1 << (at * 8 + b + m->bits - 1) / 64; }
		else e = eights(m->ty, at + m->off);
		if (e < 0) return -1;
		r |= e;
	}
	return r;
}
static int classify(int fty, u64 *reg, u64 *st, u8 *vals, int in)
{
	const struct ty *f = T + fty; int r = 0, s = 0;
	if (f->to >= 0 && T[f->to].k == 's' && T[f->to].size > 16) r = 1;
	for (int i = 0; i < f->nmem; i++) {
		const struct mem *m = M + f->mem + i; int size = T[m->ty].size, w = (size + 7) / 8;
		if (T[m->ty].k == 'x' || w == 0) w = 1;
		u8 *v = vals + m->off;
		if (T[m->ty].k == 's' && w <= 2 && size) {
			int e = eights(m->ty, 0), n = (e & 1) + (e >> 1 & 1);
			if (e >= 0 && r + n <= 6) { for (int j = 0; j < w; j++) if (e >> j & 1) { if (in) memcpy(v + 8 * j, reg + r, 8); else memcpy(reg + r, v + 8 * j, 8); r++; } }
			else { if (in) memcpy(v, st + s, 8 * w); else memcpy(st + s, v, 8 * w); s += w; }
			continue;
		}
		if (!in && old && size <= 4 && (T[m->ty].k == 'i' || T[m->ty].k == 'e')) memset(v + 4, old, 4);        /* what the upper half of a register holds, nobody says */
		if (w <= 2 && r + w <= 6) { if (in) memcpy(v, reg + r, 8 * w); else memcpy(reg + r, v, 8 * w); r += w; }
		else { if (in) memcpy(v, st + s, 8 * w); else memcpy(st + s, v, 8 * w); s += w; }
	}
	return r | s << 8;
}
static u64 answer(int ty, u64 *hi, const char *who)
{
	const struct ty *t = T + ty; u64 v[2] = { 0, 0 };
	int was = calm; calm = 1;
	*hi = 0;
	if (t->k == 'p') {
		size_t c;
		switch (below(12)) { case 0: case 1: v[0] = 0; break; case 2: v[0] = -(u64)(1 + below(40)); if ((strstr(who, "alloc") || strstr(who, "_to_page")) && T[t->to].sem == SPAGE) v[0] = 0; break;     /* an allocator of pages says null */
			default: v[0] = pointer(ty, 1, 0, 0, &c); }
	} else if (t->k == 'i' && t->n != 1) {
		u64 k = below(12);
		v[0] = k < 5 ? 0 : k < 7 && t->sgn ? -(u64)(1 + below(40)) : number(t->size, t->sgn);
	} else if (t->size && t->size <= 16) { fill(ty, (u8 *)v, 1, 0); pads(ty, (u8 *)v); }
	calm = was;
	if (t->size < 8 && t->k == 'i') v[0] = t->sgn ? (u64)((i64)(v[0] << (64 - 8 * t->size)) >> (64 - 8 * t->size)) : v[0] << (64 - 8 * t->size) >> (64 - 8 * t->size);
	*hi = v[1];
	return v[0];
}
static void scrub(int from);
/* the arguments behind a format's: the format says how many there are and of what size; a word of no format is not looked at */
static void say_rest(const struct ty *t, const struct frame *f, const u8 *vals, int w)
{
	const char *q = 0; int r = w & 0xff, s = w >> 8;
	for (int i = 0; i < t->nmem; i++) {     /* the last text among the named ones that has a place */
		const struct ty *p = T + M[t->mem + i].ty; u64 v; memcpy(&v, vals + M[t->mem + i].off, 8);
		if (p->k == 'p' && T[p->to].k == 'i' && T[p->to].sem == 1 && (v - IMG0 < (u64)_end - IMG0 || room(v))) q = (const char *)v;
	}
	if (!q) return;
	say(" | ");
	for (int n = 0; *q && n < 40; q++) {
		if (*q != '%') continue;
		q++; int wide = 0, point = 0;
#define WORD (n++, r < 6 ? f->r[r++] : f->st[s++])
		for (; *q && strchr("-+ #0123456789.*hlLqjzt", *q); q++) { if (*q == '*') say("%x,", (u32)WORD); else if (*q == '.') point = 1; else if (strchr("lLqjzt", *q)) wide = 1; else if (*q == 'h') wide--; }
		if (!*q) break;
		if (*q == '%') continue;
		u64 v = WORD;
#undef WORD
		if (*q == 's' || *q == 'p') {
			size_t z = room(v); say_word(v);
			if (*q == 's' && !point && z) { size_t l = strnlen((char *)v, z > 200 ? 200 : z); if (l < z) say("\"%.*s\"", (int)l, (char *)v); }
			if (*q == 'p') while (q[1] && ((q[1] | 32) >= 'a' && (q[1] | 32) <= 'z')) q++;
		} else if (wide > 0 && v >= IMG0 && v < (u64)_end) say_word(v);
		else say("%lx", wide > 0 ? v : wide < -1 || *q == 'c' ? v & 0xff : wide < 0 ? v & 0xffff : v & 0xffffffff);
		say(",");
	}
}
void on_stub(struct frame *f, u64 *out)
{
	int had = nO;
	struct stub *s = S + f->idx;
	if ((int)f->idx >= nS) stop(UNKNOWN, "a stub of no import");
	if (s->ty < 0) stop(UNKNOWN, s->name);
	const struct ty *t = T + s->ty;
	u8 vals[1024]; memset(vals, 0, sizeof vals);
	if (t->size > 1000) stop(UNKNOWN, s->name);
	int words_ = classify(s->ty, f->r, f->st, vals, 1);
	u64 ws = stream, wp = place;
	if (s->flags & 2) {                     /* a function of its arguments alone: not a call out, its answer theirs */
		u64 h = f->idx; for (int i = 0; i < t->nmem; i++) { u64 v = 0; int z = T[M[t->mem + i].ty].size; memcpy(&v, vals + M[t->mem + i].off, z > 8 ? 8 : z); h = mix(h + canon(v)); }
		stream = 0x800000 | (h & 0xffff); place = 0;
		u64 sn[16]; u32 nn = nseen; memcpy(sn, seen, sizeof sn); nseen = 0;        /* the call may be made on one side and joined on the other: it leaves no trace in what is drawn next */
		out[0] = t->to < 0 ? 0 : answer(t->to, out + 1, s->name);
		memcpy(seen, sn, sizeof sn); nseen = nn; stream = ws; place = wp; return;
	}
	if (++calls_out > 2000) stop(ENDLESS, "too many calls out");
	stream = (stream & ~0xfffffUL) | (calls_out & 0xfffff); place = 0;
	/* a text written to a sequence file has three spellings, by what the compiler knows of it (seq_puts): one character, a counted text, a text to its end. All are said as the last */
	static char one[2]; const char *text = 0; int spelt = !strcmp(s->name, "seq_putc") ? 1 : !strcmp(s->name, "seq_write") ? 2 : !strcmp(s->name, "__seq_puts") ? 3 : 0;
	u64 at = f->r[1], left = at >= IMG0 && at < (u64)_end ? (u64)_end - at : room(at);
	if (spelt == 1 && (u8)at) one[0] = at, text = one;
	else if (spelt == 2 && f->r[2] - 1 < 4096 && left > f->r[2] && strnlen((char *)at, f->r[2] + 1) == f->r[2]) text = (char *)at;
	else if (spelt == 3 && left && strnlen((char *)at, left) < left && *(char *)at) text = (char *)at;
	if (text) { say("a text to "); say_val(M[t->mem].ty, vals + M[t->mem].off, 1); say(" \"%s\"", text); }
	else {
	say("%s(", s->name);
	for (int i = 0; i < t->nmem; i++) {
		u64 v = 0, n = 1; memcpy(&v, vals + M[t->mem + i].off, 8); if (i) say(",");
		if (i + 1 < t->nmem && T[M[t->mem + i].ty].k == 'p' && T[M[t->mem + i + 1].ty].k == 'i') { n = 0; memcpy(&n, vals + M[t->mem + i + 1].off, T[M[t->mem + i + 1].ty].size > 8 ? 8 : T[M[t->mem + i + 1].ty].size); }
		if (!n && v - IMG0 < (u64)_end - IMG0) say("nothing of the image");     /* the end of a string constant: what a side's image has behind it is no data */
		else say_val(M[t->mem + i].ty, vals + M[t->mem + i].off, 1);
	}
	if (t->n < 0) say_rest(t, f, vals, words_);
	say(")");
	}
	/* the bytes behind an address of no type that lies on the stack, where the number beside it says how many: an attribute, a message */
	for (int i = 0; i < t->nmem; i++) {
		const struct ty *p = T + M[t->mem + i].ty; u64 v; memcpy(&v, vals + M[t->mem + i].off, 8);
		if (p->k != 'p' || T[p->to].k != 'v' || v - STACK >= STACKN) continue;
		int back = 0;   /* beside a function's address it is what that function is given: a number there counts something else (the end of a range) */
		for (int j = i - 1; j <= i + 1; j += 2) if (j >= 0 && j < t->nmem && T[M[t->mem + j].ty].k == 'p' && T[T[M[t->mem + j].ty].to].k == 'f') back = 1;
		if (back) continue;
		u64 n = 0;      /* where a number stands on both sides, the smaller one: it is no more than the bytes that are there (an attribute's length before it, a filler's kind behind it) */
		for (int j = i + 1; j >= i - 1; j -= 2) {
			if (j < 0 || j >= t->nmem || T[M[t->mem + j].ty].k != 'i') continue;
			u64 m = 0; memcpy(&m, vals + M[t->mem + j].off, T[M[t->mem + j].ty].size > 8 ? 8 : T[M[t->mem + j].ty].size);
			if (m && m <= 256 && room(v) >= m && (!n || m < n)) n = m;
		}
		if (n) { say("["); for (u64 k = 0; k < n; k += 8) { u64 w = 0; memcpy(&w, (u8 *)v + k, n - k < 8 ? n - k : 8); say_word(w); say(" "); } say("]"); }
	}
	if (s->flags & 1) stop(NORETURN, s->name);
	for (int i = 0; i < t->nmem; i++) {     /* a word written where a scalar's address was given */
		const struct ty *p = T + M[t->mem + i].ty; u64 v; memcpy(&v, vals + M[t->mem + i].off, 8);
		if (p->k == 'p' && !p->cons && (T[p->to].k == 'i' || T[p->to].k == 'e') && T[p->to].sem != 1 && room(v) >= (v >= data0 && v < data1 ? (size_t)T[p->to].size : 8) && below(3)) fill(p->to, (u8 *)v, 1, 0);         /* the last variable of a side's data has no eight bytes behind it, on that side alone */
	}
	for (int i = 0; i < t->nmem; i++) {     /* a text's writer: some bytes more are in it */
		const struct ty *p = T + M[t->mem + i].ty; u64 v; memcpy(&v, vals + M[t->mem + i].off, 8);
		if (p->k == 'p' && !p->cons && T[p->to].sem == SSEQ && room(v) >= (size_t)T[p->to].size) { u64 *q = (u64 *)v; if (q[1] < 1UL << 30 && q[3] + 8 < q[1]) q[3] += below(8); }
	}
	if (s->flags & 4) for (int i = 0; i < t->nmem; i++) {
		const struct ty *p = T + M[t->mem + i].ty; u64 v; memcpy(&v, vals + M[t->mem + i].off, 8);
		if (p->k == 'p' && !p->cons && T[p->to].k == 's' && v - STACK < STACKN && room(v) >= (size_t)T[p->to].size) fill(p->to, (u8 *)v, 1, 0);
	}
	out[0] = out[1] = 0;
	if (t->to >= 0 && T[t->to].k == 's' && T[t->to].size > 16) { if (room(f->r[0]) >= (size_t)T[t->to].size) { memset((void *)f->r[0], 0, T[t->to].size); fill(t->to, (void *)f->r[0], 1, 0); } out[0] = f->r[0]; }
	else if (t->to >= 0) { out[0] = answer(t->to, out + 1, s->name); if (s->flags & 8 && !below(6)) out[0] = below(1 << 20) << 1 | 1; }
	scrub(had);
	if (t->to >= 0 && T[t->to].k == 's' && T[t->to].size > 16) say("=a structure;"); else if (out[0] - IMG0 < IMGN) { say("="); say_word(out[0]); say(";"); } else say("=%lx;", out[0]);      /* where the caller wants it: each compiler's own place on the stack */
	if (old && t->to >= 0 && T[t->to].size <= 4 && (T[t->to].k == 'i' || T[t->to].k == 'e')) memset((u8 *)out + 4, old, 4);
	stream = ws; place = wp;
}

/* gcc's own check of alignment (kh.py, misaligned): what it calls */
void u___ubsan_handle_type_mismatch_v1(void *data, void *p) { stop(UNKNOWN, "misaligned"); }

/* the imports with a meaning (the kernel's contracts, written here once for both sides) */
void *u_memcpy(void *d, const void *s, size_t n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *u_memset(void *d, int c, size_t n) { u8 *a = d; while (n--) *a++ = c; return d; }
void *u_memmove(void *d, const void *s, size_t n) { u8 *a = d; const u8 *b = s; if (a < b) while (n--) *a++ = *b++; else while (n--) a[n] = b[n]; return d; }
/* every byte is read, equal or not: C lets a compiler's own code do that, and Rust's does; weak: lib/string's own when it is the unit judged */
__attribute__((weak)) int u_memcmp(const void *a, const void *b, size_t n) { const volatile u8 *p = a, *q = b; int d = 0; while (n--) { int e = *p++, f = *q++; if (!d) d = e - f; } return d; }
extern typeof(u_memcpy) u___memcpy __attribute__((alias("u_memcpy")));
extern typeof(u_memset) u___memset __attribute__((alias("u_memset")));
extern typeof(u_memmove) u___memmove __attribute__((alias("u_memmove")));
static void *heap(const char *who, size_t n, u32 fl, int zero)
{
	u64 ws = stream, wp = place; void *p = 0;
	calls_out++; stream = (stream & ~0xfffffUL) | (calls_out & 0xfffff); place = 0;
	say("%s %zu %x;", who, n, fl);
	if (n <= 65 * PG && below(10)) { p = take(n ? n : 1, 8, -1); if (!zero && !(fl & 0x100)) memset(p, 0xa5, n); }
	stream = ws; place = wp;
	return p;
}
void *u___kmalloc_noprof(size_t n, u32 fl) { return heap("kmalloc", n, fl, 0); }
void *u___kmalloc_node_noprof(size_t n, u32 fl, int node) { return heap("kmalloc_node", n, fl, 0); }
void *u___kmalloc_node_track_caller_noprof(size_t n, u32 fl, int node, u64 caller) { return heap("kmalloc_node", n, fl, 0); }
size_t u_kmalloc_size_roundup(size_t n) { return (n + 7) & -8UL; }
void *u___kmalloc_large_noprof(size_t n, u32 fl) { return heap(n > 8192 ? "kmalloc" : "kmalloc_large", n, fl, 0); }      /* a size gcc knows goes there at once; the other way leads there too */
void *u___kmalloc_cache_noprof(void *c, u32 fl, size_t n) { return heap("kmalloc", n, fl, 0); }
void *u___kmalloc_cache_node_noprof(void *c, u32 fl, int node, size_t n) { return heap("kmalloc_node", n, fl, 0); }
/* one delay by its microseconds, its nanoseconds or its loops: which, a compiler's knowledge of a constant decides */
void u___const_udelay(u64 x) { say("delay %lx;", x); }
void u___udelay(u64 n) { say("delay %lx;", n * 0x10c7); }
void u___ndelay(u64 n) { say("delay %lx;", n * 5); }
void *u_vmalloc_noprof(size_t n) { return heap("vmalloc", n, 0, 0); }
void *u_vzalloc_noprof(size_t n) { return heap("vzalloc", n, 0, 1); }
static void freed(const char *who, const void *p) { say("%s ", who); say_word((u64)p); say(";"); }
void u_kfree(const void *p) { freed("kfree", p); }
void u_kvfree(const void *p) { freed("kvfree", p); }
void u_vfree(const void *p) { freed("vfree", p); }
void u_kfree_sensitive(const void *p) { freed("kfree_sensitive", p); }
extern int u_vsnprintf(char *, size_t, const char *, va_list) __attribute__((weak));
static void print(const char *who, const char *f, va_list a)
{
	static char b[2048]; b[0] = 0;
	/* a drawn text given as the format itself (panic(msg)): what its signs ask for nobody gave, so a side would print what its registers hold */
	if ((u64)f - IMG0 >= IMGN && strcmp(f, fmts[fmt].f)) snprintf(b, sizeof b, "%s", f);
	else if (u_vsnprintf) u_vsnprintf(b, sizeof b, f, a); else snprintf(b, sizeof b, "%.200s", f);
	/* an address of the image that was printed goes by its name */
	say("%s \"", who); char *at = b;
	for (char *p = b; *p; ) {              /* (and one in sixteen digits, as %px writes it) */
		size_t n = strspn(p, "0123456789abcdef"); if (n != 16) { p += n ? n : 1; continue; }
		u64 v = strtoull(p, 0, 16); if (v - IMG0 < IMGN) { say("%.*s", (int)(p - at), at); say_word(v); at = p + n; }
		p += n;
	}
	for (char *p; (p = strstr(at, "0x")); ) { char *e; u64 v = strtoull(p + 2, &e, 16); say("%.*s", (int)(p + 2 - at), at); if (e - p >= 10 && v - IMG0 < IMGN) { say_word(v); at = e; } else at = p + 2; }
	say("%s\";", at);
}
int u__printk(const char *f, ...) { va_list a; va_start(a, f); print("printk", f, a); va_end(a); return 0; }
int u_vprintk(const char *f, va_list a) { print("vprintk", f, a); return 0; }
int u__printk_deferred(const char *f, ...) { va_list a; va_start(a, f); print("printk_deferred", f, a); va_end(a); return 0; }
void u_panic(const char *f, ...)
{
	va_list a; static char at[200];
	va_start(a, f); print("panic", f, a); va_end(a);
	strcpy(at, "panic");
	if (!strncmp(f, "c2r:", 4)) {           /* rust/rt.rs's own: the line of the Rust that stopped */
		va_start(a, f); int n = va_arg(a, int); const char *p = va_arg(a, const char *); unsigned l = va_arg(a, unsigned); va_end(a);
		int k = n; while (k && p[k - 1] != '/') k--;
		snprintf(at, sizeof at, "panic at %.*s:%u", n - k, p + k, l);
	}
	stop(NORETURN, at);
}

/* ------------------------------------------------------------- the signals: blocks watched, faults mended as the kernel mends them */
static u8 *state, *orig;                /* a watched address of the text: 1 planted, 2 run since the function's first case; its byte */
static u8 *ever; static u64 textn;
static u8 *orig_p;
static volatile u64 fresh, ticks, tick_case, now_case;
static u64 limit = 2;                   /* ticks of 10 ms a case may take */
extern u8 kh_after[];
static const int gpr[16] = { REG_RAX, REG_RCX, REG_RDX, REG_RBX, REG_RSP, REG_RBP, REG_RSI, REG_RDI, REG_R8, REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15 };
static u64 tsc;                         /* the case's time stamp counter */
/* the address an instruction names in memory, from its ModRM byte on; END is set past the operand (no immediate follows in those asked for) */
static u64 operand(greg_t *g, u8 *q, int rex, u8 **end)
{
	int mod = *q >> 6, rm = *q & 7; u64 a = 0; i64 d = 0; int base = rm | (rex & 1) << 3, has = 1; q++;
	if (rm == 4) { int s = *q++, x = (s >> 3 & 7) | (rex & 2) << 2; if (x != 4) a = (u64)g[gpr[x]] << (s >> 6); base = (s & 7) | (rex & 1) << 3; if (!mod && (s & 7) == 5) has = 0, mod = 4; }
	else if (!mod && rm == 5) { int v; memcpy(&v, q, 4); *end = q + 4; return (u64)(q + 4) + (i64)v; }
	if (mod == 1) d = (signed char)*q++; else if (mod == 2 || mod == 4) { int v; memcpy(&v, q, 4); d = v; q += 4; }
	*end = q; return a + (has ? (u64)g[gpr[base]] : 0) + d;
}
/* what hardware answers: the case's own draw, by the number of the call out, the same on both sides */
static u64 hw_answer(void)
{
	calls_out++; u64 ws = stream, wp = place; stream = (stream & ~0xfffffUL) | (calls_out & 0xfffff); place = 0;
	u64 v = below(3) ? rnd() : below(2) ? 0 : -1UL; stream = ws; place = wp; return v;
}
/* the local APIC's registers lie at a fixed address no process can have: a load, a store or an exchange of 32 bits there is told, and answered as a port is;
   a store of 16 bits into the first page of memory (the word the firmware reads at a warm start) is told */
#define APIC 0xffffffffff7fd000UL
static int apic(greg_t *g, u8 *q, u64 at)
{
	int half = *q == 0x66 && *++q, rex = 0; if ((*q & 0xf0) == 0x40) rex = *q++;
	u8 op = *q++, m = *q++; int mod = m >> 6, rm = m & 7, sib = 0;
	if (rex & 8 || mod == 3 || (op != 0x89 && op != 0x8b && op != 0x87 && op != 0xc7)) return 0;
	int low = at - ARENA < PG; if (half != low || (low && op != 0x89 && op != 0xc7)) return 0;
	if (rm == 4) sib = *q++;
	q += mod == 1 ? 1 : mod == 2 || rm == 5 || (rm == 4 && (sib & 7) == 5) ? 4 : 0;
	greg_t *r = &g[gpr[(m >> 3 & 7) | (rex & 4) << 1]]; u32 v = (u32)*r;
	if (op == 0xc7) { memcpy(&v, q, half ? 2 : 4); q += half ? 2 : 4; }
	if (low) say("low %lx %x;", at - ARENA, v & 0xffff); else
	if (op != 0x8b) say("apic %lx %x;", at - APIC, v); else say("apic %lx?;", at - APIC);
	if (op == 0x8b || op == 0x87) *r = (u32)hw_answer();
	g[REG_RIP] = (greg_t)q; return 1;
}
static void leave(void);
static u64 bases[3];                    /* of fs, of gs, and the gs that swapgs brings */
static u64 drew;                       /* random numbers the processor gave in this case */
static int privileged(greg_t *g, u8 *q)
{
	u8 *s = q; int rex = 0, f3 = 0;
	if (*q == 0x66) q++;
	else if (*q == 0xf3 && (q[1] & 0xf8) == 0x48 && q[2] == 0x0f && q[3] == 0x06) f3 = 1, q++;
	if ((*q & 0xf0) == 0x40) rex = *q++;
	switch (*q) {
	case 0xfa: say("cli;"); iflag = 0; g[REG_RIP]++; return 1;
	case 0xfb: say("sti;"); iflag = 1; g[REG_RIP]++; return 1;
	case 0xf4: say("hlt;"); g[REG_RIP]++; return 1;
	case 0xff:                      /* a far jump through memory: out of the kernel, into real mode; nobody comes back */
		if ((q[1] >> 3 & 7) != 5 || q[1] >> 6 == 3 || (q[1] & 7) == 4) return 0;
		say("far jump "); say_word((u64)g[gpr[(q[1] & 7) | (rex & 1) << 3]] + (q[1] >> 6 == 1 ? (signed char)q[2] : 0)); say(", %x;", (u32)g[REG_RDI]);
		outcome = NORETURN; strcpy(why, "a far jump"); leave();
	case 0xec: case 0xed: case 0xe4: case 0xe5: { int w = *q & 1 ? (*s == 0x66 ? 2 : 4) : 1; u32 port = *q < 0xe8 ? q[1] : (u32)g[REG_RDX] & 0xffff;
		calls_out++; u64 ws = stream, wp = place; stream = (stream & ~0xfffffUL) | (calls_out & 0xfffff); place = 0; u64 v = below(3) ? rnd() : below(2) ? 0 : -1UL; stream = ws; place = wp;
		say("in%d %x;", w, port); u64 k = w == 4 ? 0xffffffff : w == 2 ? 0xffff : 0xff; g[REG_RAX] = w == 4 ? (v & k) : ((u64)g[REG_RAX] & ~k) | (v & k);
		g[REG_RIP] = (greg_t)(q + (*q < 0xe8 ? 2 : 1)); return 1; }
	case 0xee: case 0xef: case 0xe6: case 0xe7: { int w = *q & 1 ? (*s == 0x66 ? 2 : 4) : 1; u32 port = *q < 0xe8 ? q[1] : (u32)g[REG_RDX] & 0xffff;
		/* the delay's own write (port 80 or ed as the instruction's constant): its text names no operand, C leaves the byte open; that it is made, and where, is compared */
		if (*q == 0xe6 && (port == 0x80 || port == 0xed)) { say("out1 %x open;", port); g[REG_RIP] = (greg_t)(q + 2); return 1; }
		say("out%d %x %lx;", w, port, (u64)g[REG_RAX] & (w == 4 ? 0xffffffff : w == 2 ? 0xffff : 0xff)); g[REG_RIP] = (greg_t)(q + (*q < 0xe8 ? 2 : 1)); return 1; }
	case 0x0f:
		if (q[1] == 0x30) { say("wrmsr %lx %lx;", (u64)g[REG_RCX] & 0xffffffff, ((u64)g[REG_RAX] & 0xffffffff) | (u64)g[REG_RDX] << 32); g[REG_RIP] = (greg_t)(q + 2); return 1; }
		if (q[1] == 0x32) { say("rdmsr %lx;", (u64)g[REG_RCX] & 0xffffffff); u64 v = mix(cur->seed ^ g[REG_RCX]); g[REG_RAX] = v & 0xffffffff; g[REG_RDX] = v >> 32; g[REG_RIP] = (greg_t)(q + 2); return 1; }
		if (q[1] == 0x09) { say("wbinvd;"); g[REG_RIP] = (greg_t)(q + 2); return 1; }
		if (q[1] == 0x08 && rex & 8) {  /* rdrand, rdseed (asks): the case's own numbers; one time in eight there is none */
			u64 v = mix(cur->seed ^ 0x5eed0000 ^ ++drew), no = v % 8 == 0;
			g[gpr[(q[2] & 7) | (rex & 1) << 3]] = no ? 0 : mix(v); g[REG_EFL] = (g[REG_EFL] & ~0x8d5UL) | !no; g[REG_RIP] = (greg_t)(q + 3); return 1; }
		if (q[1] == 0x08) {             /* cpuid (kh.py's asks): one CPU a case, drawn; its highest leaves mostly high */
			u32 a = g[REG_RAX], c = g[REG_RCX], v[4], l = a & 0x3fffffff;
			if (!(a >> 30 ? l == 0x1d || l == 0x20 || l == 0x26 : l == 4 || l == 7 || l == 0xb || l >= 0xd)) c = 0;       /* a leaf without parts answers the same whatever ecx holds: C may leave it open there */
			u64 ws = stream, wp = place; int was = calm; calm = 1;
			stream = 0x900000 | (mix((u64)a << 32 | c) & 0xffff); place = 0; u64 sn[16]; u32 nn = nseen; memcpy(sn, seen, sizeof sn); nseen = 0;   /* asked twice on one side, once on the other */
			for (int i = 0; i < 4; i++) v[i] = below(3) ? number(4, 0) : rnd();
			if ((a & 0x3fffffff) == 0 && below(8)) v[0] = a + (below(4) ? 0x28 : below(9));
			memcpy(seen, sn, sizeof sn); nseen = nn; stream = ws; place = wp; calm = was;
			g[REG_RAX] = v[0]; g[REG_RBX] = v[1]; g[REG_RCX] = v[2]; g[REG_RDX] = v[3]; g[REG_RIP] = (greg_t)(q + 2); return 1; }
		if (f3) {                       /* rdfsbase, rdgsbase, wrfsbase, wrgsbase (asks): the case's own bases, never the host's */
			greg_t *r = &g[gpr[(q[2] & 7) | (rex & 1) << 3]]; int k = q[2] >> 3 & 7; if (q[2] >> 6 != 3 || k > 3) return 0;
			if (k < 2) *r = bases[k]; else { bases[k - 2] = *r; say(k == 2 ? "wrfsbase " : "wrgsbase "); say_word(*r); say(";"); }
			g[REG_RIP] = (greg_t)(q + 3); return 1; }
		if (q[1] == 0x01 && q[2] == 0xf8) { u64 b = bases[1]; bases[1] = bases[2]; bases[2] = b; say("swapgs;"); g[REG_RIP] = (greg_t)(q + 3); return 1; }
		if (q[1] == 0x06) {   /* rdtsc, rdtscp (asks): a counter that goes on */
			tsc += 1 + (mix(cur->seed + tsc) & 0xfff); g[REG_RAX] = tsc & 0xffffffff; g[REG_RDX] = tsc >> 32;
			if (rex & 8) g[REG_RCX] = mix(cur->seed) & 7;
			g[REG_RIP] = (greg_t)(q + 2); return 1; }
		if (q[1] == 0x01 && q[2] == 0xd1) { say("xsetbv %x %lx;", (u32)g[REG_RCX], ((u64)g[REG_RAX] & 0xffffffff) | (u64)g[REG_RDX] << 32); g[REG_RIP] = (greg_t)(q + 3); return 1; }
		if (q[1] == 0x01 && q[2] >> 6 != 3) {   /* lgdt, lidt: the table's limit and place; invlpg: the address */
			int k = q[2] >> 3 & 7; u8 *e; if (k != 2 && k != 3 && k != 7) return 0;
			u64 a = operand(g, q + 2, rex, &e);
			if (k == 7) { say("invlpg "); say_word(a); say(";"); }
			else { unsigned short n; u64 b; memcpy(&n, (void *)a, 2); memcpy(&b, (void *)(a + 2), 8); say(k == 2 ? "lgdt %x " : "lidt %x ", n); say_word(b); say(";"); }
			g[REG_RIP] = (greg_t)e; return 1; }
		if (q[1] == 0x00 && q[2] >> 6 == 3 && (q[2] >> 3 & 6) == 2) { say(q[2] >> 3 & 1 ? "ltr %lx;" : "lldt %lx;", (u64)g[gpr[(q[2] & 7) | (rex & 1) << 3]] & 0xffff); g[REG_RIP] = (greg_t)(q + 3); return 1; }
		if (q[1] == 0x21 || q[1] == 0x23) { int db = q[2] >> 3 & 7, r = gpr[(q[2] & 7) | (rex & 1) << 3];
			if (q[1] == 0x21) { /* not logged: the kernel's asm for it is not volatile, so their order is each compiler's */ g[r] = mix(cur->seed ^ 0xdb0 ^ db); } else { say("db%d=", db); say_word(g[r]); say(";"); }
			g[REG_RIP] = (greg_t)(q + 3); return 1; }
		if (q[1] == 0x20 || q[1] == 0x22) { int cr = (q[2] >> 3 & 7) | (rex & 4) << 1, r = gpr[(q[2] & 7) | (rex & 1) << 3];
			if (q[1] == 0x20) { say("cr%d;", cr); g[r] = mix(cur->seed ^ cr) & 0x7ffff000; } else { say("cr%d=", cr); say_word(g[r]); say(";"); }
			g[REG_RIP] = (greg_t)(q + 3); return 1; }
	}
	return 0;
}
/* what a register holds after a load into it that faulted: whatever it held, which each compiler chooses its own way (and some code stores it): zero, on both sides */
static void unloaded(greg_t *g, u8 *q)
{
	int half = *q == 0x66 && *++q, rex = 0; if ((*q & 0xf0) == 0x40) rex = *q++;
	int r = (q[1] >> 3 & 7) | (rex & 4) << 1; if (q[1] >> 6 == 3) return;
	if (*q == 0x8b) { if (half) g[gpr[r]] &= ~0xffffL; else g[gpr[r]] = 0; }
	else if (*q == 0x8a) { if (rex || r < 4) g[gpr[r]] &= ~0xffL; else g[gpr[r - 4]] &= ~0xff00L; }
}
/* the exception table's entry of an instruction, its handler's work done (arch/x86's kinds by number: what the harness knows) */
static int mended(greg_t *g, u64 pc)
{
	for (int i = 0; i < nE; i++) {
		u64 e = E[i]; int *x = (int *)e;
		if (e + x[0] != pc) continue;
		int kind = x[2] & 0xff, reg = x[2] >> 8 & 15, imm = x[2] >> 16;
		switch (kind) {
		case 1: case 2: case 3: case 6: break;           /* default, fault, user access, a fault's fault */
		case 17: g[gpr[reg]] = (i64)imm; break;          /* a register's value */
		case 20: { u64 at = pc; u8 *q = (u8 *)at; (void)q; return 0; }
		default: return 0;
		}
		unloaded(g, (u8 *)pc);
		if (x[2] >> 12 & 1) g[REG_RAX] = 0;
		if (x[2] >> 12 & 2) g[REG_RDX] = 0;
		say("fix;");
		g[REG_RIP] = e + 4 + x[1];
		return 1;
	}
	return 0;
}
/* A call with a wild index may write over the runner itself. What a case stands on is kept far from the image and compared after each
 * call: a runner written over says whose call it was and ends, and judges nothing more. */
#define KEEP ((struct keep *)0x7d000000000UL)
struct keep { struct class cl[3]; void *p[10]; u64 n[9], on_; struct cas *cur; const char *name; u64 at, f; int k, on; jmp_buf back; };
static void kept(struct keep *q)
{
	memset(q, 0, sizeof *q); memcpy(q->cl, cl, sizeof cl); for (int i = 0; i < 3; i++) q->cl[i].used = 0;
	void *p[10] = { T, M, S, X, F, Y, C, data_was, FN, N }; u64 n[9] = { nT, nM, nS, nX, nF, nY, data0, data1, nN };
	memcpy(q->p, p, sizeof p); memcpy(q->n, n, sizeof n);
	q->on_ = 1; for (int i = 0; i < non; i++) q->on_ = q->on_ * 31 + on[i]; for (int i = 0; i < nini; i++) q->on_ = q->on_ * 31 + ini[i];
}
static void wrecked(void) { char b[200]; int n = snprintf(b, sizeof b, "kh run: call %d, %s, wrote over the runner, case %lu; of function %lu\n", KEEP->k, KEEP->name, KEEP->at, KEEP->f); if (write(2, b, n)) {} _exit(4); }
static void whole(void)
{
	static struct keep q; kept(&q);
	if (memcmp(&q, KEEP, offsetof(struct keep, cur)) == 0 && cur == KEEP->cur && nO >= 0 && nO <= 2048 && ln < sizeof lg && cl[0].used <= cl[0].n && cl[1].used <= cl[1].n && cl[2].used <= cl[2].n &&
	    cl[0].used >= 0 && cl[1].used >= 0 && cl[2].used >= 0) return;
	wrecked();
}
/* back to the case's own place, if that still is what it was */
static void leave(void) { if (KEEP->on && memcmp(KEEP->back, back, sizeof back)) wrecked(); longjmp(back, 1); }
/* KH_STEP=Q (kh.py, unneeded): the object with every load kept, in the calls before Q, all of which gcc's own object ended: a load that faults there
   is one gcc leaves out, so nobody wants its value. It is made for one step from a page of zeros. */
static int upto = 1 << 30;              /* KH_LAST=Q (kh.py's proofs): the calls behind Q are not made */
static int step_to = -1, stepping; static u8 *step_page;       /* (page 0 is one like the others) */
/* a load from the kernel's half (a member before a null pointer), where no page of a process can be: its base register shows it a page of zeros for the one step */
static int step_reg = -1; static u64 step_was; static const u8 step_zeros[2 * PG] __attribute__((aligned(4096)));
static int aside(greg_t *g, u8 *q, u64 at)
{
	int rex = 0; while (*q == 0x66 || *q == 0xf2 || *q == 0xf3) q++;
	if ((*q & 0xf0) == 0x40) rex = *q++;
	int two = *q == 0x0f, op = two ? *++q : *q; u8 *m = ++q, *e; if (*m >> 6 == 3 || (*m >> 6 == 0 && (*m & 7) == 5) || (two && (op == 0x38 || op == 0x3a))) return 0;
	int sib = (*m & 7) == 4; if (sib && !(*m >> 6) && (m[1] & 7) == 5) return 0;
	int base = gpr[(sib ? m[1] & 7 : *m & 7) | (rex & 1) << 3], reg = gpr[(*m >> 3 & 7) | (rex & 4) << 1];
	if (operand(g, m, rex, &e) != at || base == REG_RSP || (sib && gpr[(m[1] >> 3 & 7) | (rex & 2) << 2] == base)) return 0;
	int loads = two ? (op & 0xf6) == 0xb6 : op == 0x8a || op == 0x8b || op == 0x63;
	if (reg == base && !loads) return 0;
	step_reg = reg == base ? -1 : base; step_was = g[base]; g[base] += (u64)step_zeros + (at & (PG - 1)) - at; return 1;
}
static void on_signal(int sig, siginfo_t *si, void *uc)
{
	greg_t *g = ((ucontext_t *)uc)->uc_mcontext.gregs; u64 pc = g[REG_RIP];
	if (sig == SIGSEGV && (u64)si->si_addr - LENT < LENTN && lent_there((u64)si->si_addr)) return;
	if (stepping && sig == SIGTRAP) { if (stepping == 2) mprotect(step_page, PG, PROT_NONE); else if (stepping == 1) munmap(step_page, 2 * PG); else if (step_reg >= 0) g[step_reg] = step_was; stepping = 0; g[REG_EFL] &= ~0x100L; return; }
	if (sig == SIGSEGV && !stepping && outcome != -1 && KEEP->k < step_to && pc >= text0 && pc < text1 && !(g[REG_ERR] & 2) && si->si_code == SEGV_ACCERR && (u64)si->si_addr - ARENA < STACK - ARENA) {        /* the arena's closed page behind an object */
		step_page = (u8 *)((u64)si->si_addr & -PG);
		if (!mprotect(step_page, PG, PROT_READ)) { stepping = 2; dprintf(2, "stepped %d address %lx\n", KEEP->k, (u64)si->si_addr); g[REG_EFL] |= 0x100; return; }
	}
	if (sig == SIGSEGV && !stepping && outcome != -1 && KEEP->k < step_to && pc >= text0 && pc < text1 && !(g[REG_ERR] & 2) && si->si_code == SEGV_MAPERR) {
		u8 *at = (u8 *)((u64)si->si_addr & ~(PG - 1));
		if (mmap(at, 2 * PG, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == (void *)at) { step_page = at; stepping = 1; dprintf(2, "stepped %d address %lx\n", KEEP->k, (u64)si->si_addr); g[REG_EFL] |= 0x100; return; }
	}
	if (sig == SIGSEGV && !stepping && outcome != -1 && KEEP->k < step_to && pc >= text0 && pc < text1 && !(g[REG_ERR] & 2) && (i64)si->si_addr < 0 && aside(g, (u8 *)pc, (u64)si->si_addr)) {
		stepping = 3; dprintf(2, "stepped %d address %lx\n", KEEP->k, (u64)si->si_addr); g[REG_EFL] |= 0x100; return;
	}
	if (sig == SIGTRAP && pc - 1 >= text0 && pc - 1 < text1 && state[pc - 1 - text0] == 1) {
		*(u8 *)(pc - 1) = orig[pc - 1 - text0]; state[pc - 1 - text0] = 2;
		if (!ever[pc - 1 - text0]) ever[pc - 1 - text0] = 1;
		fresh++; g[REG_RIP] = pc - 1; return;
	}
	if (sig == SIGTRAP) for (int i = 0; i < nP; i++) if (P[i] == pc - 1) {
		u64 *sp = (u64 *)g[REG_RSP]; int rex = 0; u8 *q = (u8 *)pc;
		if ((orig_p[i] & 0xf0) == 0x40) rex = orig_p[i], q++;
		if (rex || orig_p[i] == 0x8e) { say("%cs=%lx;", "ecsdfg??"[*q >> 3 & 7], (u64)g[gpr[(*q & 7) | (rex & 1) << 3]] & 0xffff); g[REG_RIP] = (greg_t)(q + 1); return; }
		if (orig_p[i] == 0x9c) { *--sp = 2 | iflag << 9; g[REG_RSP] = (greg_t)sp; }
		else { int was = iflag; iflag = *sp >> 9 & 1; if (was != iflag) say(iflag ? "irqs on;" : "irqs off;"); g[REG_EFL] = (g[REG_EFL] & ~0x8d5L) | (*sp & 0x8d5); g[REG_RSP] = (greg_t)(sp + 1); }
		return;         /* the program counter is past the one byte of either already */
	}
	if (sig == SIGPROF) {
		if (tick_case != now_case) { tick_case = now_case; ticks = 0; return; }
		if (++ticks < limit || outcome == -1) return;
		ticks = 0; outcome = ENDLESS; strcpy(why, "no end"); leave();
	}
	if (outcome == -1) { char b[240]; int n = snprintf(b, sizeof b, "kh run: signal %d in the runner itself at %lx, address %lx, case %lu; of function %lu; the last call was %d, %s%s\n", sig, pc, (u64)si->si_addr, KEEP->at, KEEP->f, KEEP->k, KEEP->name ? KEEP->name : "none", F != KEEP->p[4] ? ", the functions' table is lost" : ""); if (write(2, b, n)) {} _exit(3); }
	if (sig == SIGILL && __start___bug_table < __stop___bug_table && pc >= text0 && pc < text1 && *(unsigned short *)pc == 0x0b0f) {
		const struct bug *b = __start___bug_table; while (b < __stop___bug_table && (u64)rel(&b->at) != pc) b++;
		if (b == __stop___bug_table) { outcome = GCCS; strcpy(why, "a trap in no table"); leave(); }        /* gcc's own: C defines nothing here (1 / 0, a way nobody may go) */
		if (b->flags & 1 && ++calls_out <= 2000) {              /* a warning's: the kernel says it and goes on behind it; a BUG's ends the call */
			say("warns {%s:%d %x \"%.60s\"};", rel(&b->file), b->line, b->flags, rel(&b->format)); g[REG_RIP] = pc + 2; return;
		}
	}
	if (sig == SIGSEGV || sig == SIGBUS) {
		if (mended(g, pc)) return;
		if (pc >= text0 && pc < text1 && ((u64)si->si_addr - APIC < PG || (u64)si->si_addr - ARENA < PG) && apic(g, (u8 *)pc, (u64)si->si_addr)) return;
		if (pc >= text0 && pc < text1 && privileged(g, (u8 *)pc)) return;
	}
	outcome = sig; snprintf(why, sizeof why, "signal %d at +%lx, address %lx", sig, pc - text0, (u64)si->si_addr);
	leave();
}
static void plant(void)
{
	for (int i = 0; i < nB; i++) { u64 k = B[i] - text0; if (state[k] != 1) { state[k] = 1; *(u8 *)B[i] = 0xcc; } }
}

/* ------------------------------------------------------------- a case */
struct res { u32 out, f, nlog, left; u64 ret, log, mem, soft; };        /* soft: mem with the padding's old bytes as zeros; left: how many those are */
extern u64 kh_call(u64 fn, u64 *reg, u64 *st, int nst, u64 stack, u64 *hi);

static u64 hash_words(u64 h, const u64 *p, size_t n) { for (size_t i = 0; i < n; i++) h = (h ^ canon(p[i])) * 0x100000001b3UL + (h >> 47); return h; }
/* fewer bytes than eight are no address, whatever number they make: marked, so that canon and say_word leave them a number */
static u64 piece(u64 v, size_t n) { return n < 8 ? v | 1UL << 63 : v; }
/* a small variable whose size is no multiple of eight may be packed: an address in it may begin at any byte */
static int packed(int i) { return (C[i].size & 7) && C[i].size > 8 && C[i].size <= 64; }
static u64 part(int i, size_t *j)
{
	const u8 *p = (const u8 *)C[i].at + *j; u64 v;
	if (*j + 8 <= C[i].size) { memcpy(&v, p, 8); if (starts(v)) { *j += 8; return v; } }
	++*j; return piece(*p, 1);
}
/* a block whose size is no multiple of eight begins off a word: its words are counted from its beginning, where an address written to it lies */
static size_t phase(const struct obj *o) { return (u64)o->p & 7; }
static u64 hash_obj(const struct obj *o)
{
	size_t f = phase(o); const u8 *b = (const u8 *)o->b; if (!f) return hash_words(1, (const u64 *)b, o->l / 8);
	u64 v = 0, h; memcpy(&v, b, f); v = piece(v, f); h = hash_words(1, &v, 1);
	for (size_t j = f; j < o->l; j += 8) { v = 0; memcpy(&v, b + j, o->l - j < 8 ? o->l - j : 8); v = piece(v, o->l - j); h = hash_words(h, &v, 1); }
	return h;
}
static u64 hash_mem(struct res *r)
{
	u64 h = 1, h2 = 1; static u8 was[8 * PG];
	soft = 1; left = 0;
	for (int i = 0; i < nO; i++) if (O[i].ty != -2) {       /* (what a call leaves of a va_list, C does not say) */
		size_t z = O[i].ty > 0 ? T[O[i].ty].size : 0; u64 g = hash_obj(O + i), g2 = g;
		if (z && T[O[i].ty].k == 's' && O[i].n <= sizeof was) {
			int l = left; memcpy(was, O[i].p, O[i].n);
			for (size_t at = 0; at + z <= O[i].n; at += z) pads(O[i].ty, O[i].p + at);
			if (left != l) { g2 = hash_obj(O + i); memcpy(O[i].p, was, O[i].n); }
		}
		h = mix(h ^ g); h2 = mix(h2 ^ g2); }
	for (int i = 0; i < nO; i++) { size_t n; u64 *w = pages_of(O + i, &n); for (size_t j = 0; j < n; j++) if (w[j]) { u64 g = hash_words(1, w, n); h = mix(h ^ g); if ((u64)i + 1 == (u64)nO || (u64)O[i + 1].b != (u64)w) h2 = mix(h2 ^ g); break; } }
	/* the lent places that are no longer what they were, in no order; bytes of padding as above, but the old ones of these are not counted: which places a side has touched is its own */
	for (int i = 0; i < nL; i++) if (memcmp(L[i].b, L[i].b + LENTW, L[i].l)) {
		u64 k = mix((u64)L[i].b ^ 0x1e47), g = hash_words(k, (u64 *)L[i].b, L[i].l / 8); h += mix(g); int l = left; static u8 now[128 * PG + PG], then[128 * PG + PG];
		if (L[i].ty > 0 && T[L[i].ty].k == 's') {
			memcpy(now, L[i].b, L[i].l); memcpy(then, L[i].b + LENTW, L[i].l); pads(L[i].ty, L[i].p); pads(L[i].ty, L[i].p + LENTW);
			if (memcmp(L[i].b, L[i].b + LENTW, L[i].l)) h2 += mix(hash_words(k, (u64 *)L[i].b, L[i].l / 8));
			memcpy(L[i].b, now, L[i].l); memcpy(L[i].b + LENTW, then, L[i].l); left = l;
		} else h2 += mix(g);
	}
	u64 h0 = h; h = 1;
	for (int i = 0; i < nC; i++) if (packed(i)) for (size_t j = 0; j < C[i].size; ) { u64 v = part(i, &j); h = hash_words(h, &v, 1); }
	else for (size_t j = 0; j < C[i].size; j += 8) {        /* by its bytes: its place's alignment is each side's own */
		u64 v = 0; size_t n = C[i].size - j; memcpy(&v, (u8 *)C[i].at + j, n > 8 ? 8 : n); v = piece(v, n); h = hash_words(h, &v, 1); }
	for (int i = 0; i < nX; i++) h = hash_words(h, (u64 *)X[i].at, (X[i].size + 7) / 8);
	soft = 0; r->left = left; r->soft = mix(h2 ^ h);
	return mix(h0 ^ h);
}
/* small members side by side may make, by chance, a word that is an address of the image: not in what was drawn */
static int isown(u64 v) { for (int i = 0; i < nZ; i++) if (Z[i].at == v) return 1; return 0; }
static void scrub_words(u64 *p, size_t n) { for (size_t i = 0; i < n; i++) if (p[i] - IMG0 < IMGN && !isown(p[i])) p[i] ^= 0x80000000UL; }
static void scrub(int from) { for (int i = from; i < nO; i++) { size_t f = (u64)O[i].p & 7; scrub_words((u64 *)O[i].b, O[i].l / 8); if (f) scrub_words((u64 *)(O[i].b + f), (O[i].l - f) / 8); } }
/* what a call left of its own frame in the memory (a stub waits for nothing, so a queued thing on the stack stays in its list) was hashed as "stack";
   for the next call it is no data, each compiler lays its frame out its own way: null, on both sides. The stack named by world.tsv stays. */
static void unstack_words(u8 *p, size_t n) { for (size_t i = 0; i + 8 <= n; i += 8) { u64 v; memcpy(&v, p + i, 8); if (v - STACK < STACKN && v != STACK + STACKN / 2) memset(p + i, 0, 8); } }
static void unstack(void)
{
	for (int i = 0; i < nO; i++) { size_t n; u64 *w = pages_of(O + i, &n); unstack_words((u8 *)O[i].b, O[i].l); if (phase(O + i)) unstack_words((u8 *)O[i].b + phase(O + i), O[i].l - phase(O + i)); unstack_words((u8 *)w, n * 8); }
	for (int i = 0; i < nL; i++) unstack_words(L[i].b, L[i].l);
	for (int i = 0; i < nC; i++) unstack_words((u8 *)C[i].at, C[i].size);
	for (int i = 0; i < nX; i++) unstack_words((u8 *)X[i].at, X[i].size);
}
static void show_mem(void)
{
	for (int i = 0; i < nO; i++) if (O[i].ty != -2) {
		u8 *p = (u8 *)O[i].b; size_t f = phase(O + i), z;
		for (size_t j = 0; j < O[i].l; j += z) { u64 v = 0; z = j == 0 && f ? f : O[i].l - j < 8 ? O[i].l - j : 8; memcpy(&v, p + j, z); if (v) { ln = 0; if (z < 8) say("%lx", v); else say_word(v); lg[ln] = 0; printf("  m obj%d.t%d%+ld\t%s\n", i, O[i].ty, (long)(p + j - O[i].p), lg); } }
	}
	for (int i = 0; i < nO; i++) { size_t n; u64 *w = pages_of(O + i, &n); for (size_t j = 0; j < n; j++) if (w[j]) { ln = 0; say_word(w[j]); lg[ln] = 0; printf("  m pages-of-obj%d+%zu\t%s\n", i, j * 8, lg); } }
	for (int i = 0; i < nL; i++) for (size_t j = 0; j < L[i].l; j += 8) { u64 v = *(u64 *)(L[i].b + j); if (v != *(u64 *)(L[i].b + LENTW + j)) { ln = 0; say_word(v); lg[ln] = 0; printf("  m lent.t%d at %lx\t%s\n", L[i].ty, (u64)L[i].b + j, lg); } }
	for (int i = 0; i < nC; i++) if (packed(i)) for (size_t j = 0; j < C[i].size; ) { size_t was = j; u64 v = part(i, &j); if (v << 1) { ln = 0; if (j - was < 8) say("%lx", v & 0xff); else say_word(v); lg[ln] = 0; printf("  m #%lx+%zu\t%s\n", C[i].id, was, lg); } }
	else for (size_t j = 0; j + 8 <= C[i].size + 7; j += 8) { u64 v = 0; size_t n = C[i].size - j; memcpy(&v, (u8 *)C[i].at + j, n > 8 ? 8 : n); if (v) { ln = 0; if (n < 8) say("%lx", v); else say_word(v); lg[ln] = 0; printf("  m #%lx+%zu\t%s\n", C[i].id, j, lg); } }
	for (int i = 0; i < nX; i++) for (int j = 0; j < X[i].size; j += 8) { u64 v = *(u64 *)(X[i].at + j); if (v) { ln = 0; say_word(v); lg[ln] = 0; printf("  m var%d.t%d+%d\t%s\n", i, X[i].ty, j, lg); } }
}
static int nstk;
/* after each call the padding holds the pattern again on both sides, so a difference is the next call's own */
static int alone = -1;
/* an object with every load kept (kh.py, unneeded) has landing pads for its clean-ups: nothing unwinds here */
void u__Unwind_Resume(void) { abort(); }
static void repad(void)
{
	uncut = 1;
	for (int i = 0; i < nO; i++) if (O[i].ty > 0 && T[O[i].ty].k == 's' && T[O[i].ty].size) for (size_t at = 0; at + T[O[i].ty].size <= O[i].n; at += T[O[i].ty].size) pads(O[i].ty, O[i].p + at);
	for (int i = 0; i < nL; i++) if (L[i].ty > 0 && T[L[i].ty].k == 's') pads(L[i].ty, L[i].p);
	uncut = 0;
}
/* the unit's own tables of lists (world.tsv, table): one head, and up to three of the structure it holds, drawn, linked by the member */
static void tables(void)
{
	for (int i = 0; i < nW; i++) if (W[i].at && W[i].ty < 0) {             /* a device's registers, mapped or not */
		if (!below(4)) continue;
		u64 *x = (u64 *)take(W[i].off, 8, -1); for (int n = 0; n < W[i].off / 8; n++) x[n] = below(3) ? rnd() : below(16);
		put((u8 *)W[i].at, 8, (u64)x);
	} else if (W[i].at) {
		u8 *prev = W[i].here ? (u8 *)W[i].at : take(64, 8, -1); if (!W[i].here) put((u8 *)W[i].at, 8, (u64)prev);     /* here: the head itself */
		for (int n = below(4); n; n--) { u8 *x = (u8 *)object(W[i].ty, 1, 1) + W[i].off; u64 z = 0, b = (u64)prev; memcpy(prev, &x, 8); memcpy(x, &z, 8); memcpy(x + 8, &b, 8); prev = x; }
	}
}
/* a case of run-kh own starts with half of the unit's own integers at another value: a flag, a mask, a count; one byte is taken for a truth value */
static void integers(void)
{
	if (!(cur->nov >> 16 & 1)) return;
	for (int i = 0; i < nN; i++) if (below(2)) { u64 v = N[i].size == 1 ? below(2) : number(N[i].size, 0); memcpy((void *)N[i].at, &v, N[i].size); }
}
/* a case with lent memory: what the unit's start would have allocated and kept in its own variables. A pointer that is null there gets a place too, seven times in eight */
static void homes(int ty, u8 *p, int depth)
{
	const struct ty *t = T + ty; u64 v;
	if (t->k == 'p') { memcpy(&v, p, 8); if (!v && below(8)) { size_t cap; v = T[t->to].k == 'i' && T[t->to].sem == 1 ? (u64)string(1, &cap) : lent(t->to); memcpy(p, &v, 8); } return; }
	if (t->k == 'a') { char k = T[t->to].k; if (k == 'p' || k == 's' || k == 'a') for (int i = 0; i < t->n && i < 64; i++) homes(t->to, p + (u64)i * T[t->to].size, depth); return; }
	if (t->k == 's' && t->sgn && t->nmem && depth < 3) { const struct mem *m = M + t->mem + below(t->nmem); if (!m->bits) homes(m->ty, p + m->off, depth + 1); return; }       /* a union: one of its members */
	if (t->k != 's' || t->sgn || t->sem == SLIST || t->sem == SHEAD || t->sem == SNODE || t->sem == SCALM || depth > 2) return;
	for (int i = 0; i < t->nmem; i++) if (!M[t->mem + i].bits) homes(M[t->mem + i].ty, p + M[t->mem + i].off, depth + 1);
}
static volatile u64 *kept_at;           /* KH_AT: a file that says the case even when the runner is killed */
static int mine;                        /* KH_ME: the bit of a case that this side doesn't run, since it ruined the runner there */
static int listed(const char *o, u64 n) { while (o && *o) { char *e; if (strtoull(o, &e, 10) == n && e > o) return 1; o = *e ? e + 1 : e; } return 0; }
static int one(struct cas *c, struct res *r)
{
	if (mine && c->nov >> mine & 1) { r[0].f = c->f; r[0].out = FULL; r[0].ret = r[0].log = r[0].mem = 0; r[0].nlog = 0; return 1; }
	KEEP->at = now_case; KEEP->f = c->f; if (kept_at) kept_at[0] = now_case + 1, kept_at[1] = c->f;
	static int f, k, n; static u64 reg[6], st[64], hi, v; static u8 vals[1024];
	cur = c; outcome = -1; why[0] = 0; deep = c->nov >> 19 & 1 ? 1 : c->nov >> 8 & 255 ? (int)(c->nov >> 8 & 255) : DEPTH;
	arena_reset(); nsaid = 0; nseen = 0; curf = c->f; held = 0;
	tsc = mix(cur->seed ^ 0x7c) >> 8; drew = 0;
	for (int i = 0; i < 3; i++) bases[i] = mix(cur->seed ^ (0xba5e + i)) >> 17;
	memcpy((void *)data0, data_was, data1 - data0); memcpy((void *)sdata0, sdata_was, sdata1 - sdata0);
	stream = 1UL << 20; place = 0; calls_out = 0; calm = 1; iflag = 1; most = 400;
	ln = 0;
	if (setjmp(back)) { wild = 1; r[0].out = FULL; r[0].ret = r[0].log = r[0].mem = 0; r[0].nlog = 0; outcome = -1; return 1; }
	for (int i = 0; i < nX; i++) { memset((void *)X[i].at, 0, X[i].size); if (X[i].zero == 3) { int e = T[X[i].ty].to, z = T[e].size; for (int j = 0; j + z <= X[i].size; j += z) fill(e, (u8 *)X[i].at + j, 2, 0); } if (X[i].zero == 2) put((u8 *)X[i].at, X[i].size, X[i].val); if (X[i].zero == 5) put((u8 *)X[i].at, X[i].size, below(X[i].val)); if (X[i].zero == 4) put((u8 *)X[i].at, X[i].size, X[i].val | (below(6) ? 0 : below(2) ? 0x100 : 0x1000000));  if (!X[i].zero && X[i].ty >= 0) fill(X[i].ty, (u8 *)X[i].at, 2, 0); }
	tables(); integers();
	if (lending()) for (int i = 0; i < nH; i++) homes(H[i].ty, (u8 *)H[i].at, 0);
	for (int i = 0; i < nX; i++) scrub_words((u64 *)X[i].at, (X[i].size + 7) / 8);
	n = below(2) ? 1 : 1 + below(MAXCALLS);
	for (k = 0; k < n && k <= upto; k++) {
		stream = (u64)(k + 2) << 20; place = 0; calls_out = 0;
		f = k == n - 1 ? (int)c->f : k == 0 && nini && below(2) ? (int)ini[below(nini)] : (int)on[below(non)];
		r[k].f = curf = f;
		const struct ty *t = T + F[f].ty;
		if (setjmp(back)) { wild = 1; r[k].out = FULL; r[k].ret = r[k].log = r[k].mem = 0; r[k].nlog = 0; outcome = -1; return k + 1; }
		memset(vals, 0, sizeof vals); memset(st, 0, sizeof st); memset(reg, 0, sizeof reg);
		calm = below(3) != 0;
		static int had; had = nO; most = had + 150 > 400 ? had + 150 : 400;
		members(M + t->mem, t->nmem, vals, 1, 0, 0);
		for (int i = 0; i < t->nmem; i++) pads(M[t->mem + i].ty, vals + M[t->mem + i].off);
		int w = classify(F[f].ty, reg, st, vals, 0), nr = w & 0xff;
		if (T[t->to < 0 ? 0 : t->to].k == 's' && t->to >= 0 && T[t->to].size > 16) { reg[0] = (u64)take(T[t->to].size, 8, t->to); memset((void *)reg[0], OLD, T[t->to].size); }
		if (t->n < 0) { u64 a[8] = { 0 }; words(a, 0); int s = w >> 8; for (int i = 0; i < 8; i++) if (nr + i < 6) reg[nr + i] = a[i]; else st[s++] = a[i]; w = nr | s << 8; }
		nstk = w >> 8;
		scrub(k ? had : 0);
		if (loud) { ln = 0; for (int i = 0; i < t->nmem; i++) { if (i) say(", "); say_val(M[t->mem + i].ty, vals + M[t->mem + i].off, 1); } lg[ln] = 0; printf("call %d: %s(%s)\n", k, F[f].name, lg); }
		ln = 0; lg[0] = 0; holes_old = holes_any = 0;
		memset((void *)(STACK + PG), old, STACKN - PG);
		KEEP->cur = c; KEEP->k = k; KEEP->name = F[f].name;
		if (alone >= 0 && k != alone) { outcome = 0; v = hi = 0; }      /* KH_ALONE: every call drawn, this one made */
		else if (!setjmp(back)) { memcpy(KEEP->back, back, sizeof back); KEEP->on = 1; outcome = 0; v = kh_call(F[f].at, reg, st, nstk, STACK + STACKN - 256, &hi); }
		int o = outcome; outcome = -1; KEEP->on = 0; whole(); wild |= o != 0;
		const struct ty *q = t->to < 0 ? 0 : T + t->to;
		if (o || !q) v = 0; else if (q->k == 's') v = q->size <= 8 ? canon(q->size == 8 ? v : v & ((1UL << 8 * q->size) - 1)) : q->size <= 16 ? canon(v) + 3 * canon(hi) : 0;
		else if (q->k == 'p') { if (loud) { size_t s = ln; say_word(v); lg[ln] = 0; printf("  returns %s\n", lg + s); ln = s; lg[ln] = 0; } v = canon(v); }
		else { if (q->sem == SSIGN) v = (int)v < 0 ? ~0UL : (int)v > 0;       /* a comparison's answer: its sign alone is promised */
			v = q->size >= 8 ? v : v & ((1UL << 8 * q->size) - 1); if (loud) printf("  returns %lx%s\n", v, q->size >= 4 && starts(v) ? ", a variable's address" : ""); if (q->size >= 4 && starts(v)) v = canon(v); }
		r[k].out = o; r[k].ret = v; r[k].nlog = ln | (u32)(holes_old > 255 ? 255 : holes_old) << 16 | (u32)(holes_any > 255 ? 255 : holes_any) << 24; r[k].log = hstr(lg, ln);
		r[k].mem = o ? 0 : hash_mem(r + k);
		if (loud) { printf("  outcome %d%s%s\n", o, o == NORETURN || o == UNKNOWN ? " " : "", o == NORETURN || o == UNKNOWN ? why : ""); if (o) fprintf(stderr, "%s\n", why); for (char *p = lg; *p; ) { char *e = strchr(p, ';'); if (!e) e = p + strlen(p) - 1; printf("  c %.*s\n", (int)(e - p + 1), p); p = e + 1; } if (!o) show_mem(); }
		if (o) return k + 1;
		unstack(); repad();
	}
	return k;
}

static u64 gs;
static u64 G(u64 m) { gs = mix(gs + 0x9e3779b97f4a7c15UL); return gs % m; }
static void write_all(FILE *f, const void *p, size_t n) { if (fwrite(p, 1, n, f) != n) die("a write failed"); }
/* KH_ONLY: names of functions, with commas; none given: all */
static int only(const char *name)
{
	const char *o = getenv("KH_ONLY"); size_t n = strlen(name);
	if (!o) return 1;
	for (const char *p = o; (p = strstr(p, name)); p++) if ((p == o || p[-1] == ',') && (!p[n] || p[n] == ',')) return 1;
	return 0;
}
int main(int ac, char **av)
{
	if (getenv("KH_ALONE")) alone = atoi(getenv("KH_ALONE"));
	if (getenv("KH_LAST") && !strcmp(av[3], "show")) upto = atoi(getenv("KH_LAST"));
	if (getenv("KH_STEP")) step_to = atoi(getenv("KH_STEP"));
	if (ac < 6) die("usage: run SPEC SIDE gen|replay|show CASES ...");
	/* the heap and the libraries' places the same at every run, and out of the fixed regions */
	if (!(personality(0xffffffff) & ADDR_NO_RANDOMIZE)) { personality(ADDR_NO_RANDOMIZE); execv("/proc/self/exe", av); die("execv: %s", strerror(errno)); }
	setvbuf(stdout, 0, _IOFBF, 1 << 16);
	load(av[1], av[2]);
	for (int i = 0; i < nT; i++) if (T[i].k == 's' && T[i].sem == SPAGE && T[i].size == 64) tpage = i;
	u64 at = ARENA;
	for (int i = 0; i < 3; i++) { cl[i].at = at + PG; at += (cl[i].pages + 1) * PG * cl[i].n + PG; }
	if (at > PAGES) die("the arena is over its pages' structures");
	arena1 = (PAGEOF(at) + PG) & -PG;
	int fl = MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE;
	if (mmap((void *)ARENA, at - ARENA, PROT_NONE, fl, -1, 0) == MAP_FAILED || mmap((void *)DATA0, DATAN, PROT_READ | PROT_WRITE, fl | MAP_NORESERVE, -1, 0) == MAP_FAILED ||
	    mmap((void *)STACK, STACKN, PROT_READ | PROT_WRITE, fl, -1, 0) == MAP_FAILED || mmap((void *)PAGES, arena1 - PAGES, PROT_READ | PROT_WRITE, fl, -1, 0) == MAP_FAILED) die("mmap: %s", strerror(errno));
	mprotect((void *)STACK, PG, PROT_NONE);
	for (int c = 0; c < 3; c++) for (int i = 0; i < cl[c].open; i++) if (mprotect(slot_at(c, i), cl[c].pages * PG, PROT_READ | PROT_WRITE)) die("mprotect: %s", strerror(errno));
	static u8 alt[1 << 20];
	sigaltstack(&(stack_t){ .ss_sp = alt, .ss_size = sizeof alt }, 0);
	struct sigaction sa = { .sa_sigaction = on_signal, .sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER };
	for (const int *s = (const int[]){ SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP, SIGPROF, 0 }; *s; s++) sigaction(*s, &sa, 0);
	textn = text1 - text0; state = calloc(textn, 1); orig = malloc(textn); ever = calloc(textn, 1); memcpy(orig, (void *)text0, textn);
	u64 a = text0 & -PG, b = (text1 + PG - 1) & -PG;
	if (mprotect((void *)a, b - a, PROT_READ | PROT_WRITE | PROT_EXEC)) die("mprotect: %s", strerror(errno));
	orig_p = malloc(nP + 1);
	for (int i = 0; i < nP; i++) {
		u64 q = P[i] & -PG;
		if (mprotect((void *)q, PG, PROT_READ | PROT_WRITE | PROT_EXEC)) die("mprotect: %s", strerror(errno));
		orig_p[i] = *(u8 *)P[i];
		if (orig_p[i] != 0x9c && orig_p[i] != 0x9d && orig_p[i] != 0x8e && !((orig_p[i] & 0xf0) == 0x40 && ((u8 *)P[i])[1] == 0x8e)) die("no flags' instruction at %lx", P[i]);
		*(u8 *)P[i] = 0xcc;
		if (P[i] >= text0 && P[i] < text1) orig[P[i] - text0] = 0xcc;   /* a block that begins with one: its watch gone, this one stays */
	}
	data_was = malloc(data1 - data0 + 1); memcpy(data_was, (void *)data0, data1 - data0);
	sdata_was = malloc(sdata1 - sdata0 + 1); memcpy(sdata_was, (void *)sdata0, sdata1 - sdata0);
	for (int i = 0; i < nF; i++) if (F[i].on & 2 && non < 4096) { on[non++] = i; if (F[i].on & 4) ini[nini++] = i; }
	if (!non) die("no function to call");
	if (mmap(KEEP, PG, PROT_READ | PROT_WRITE, fl, -1, 0) == MAP_FAILED) die("mmap: %s", strerror(errno));
	kept(KEEP);
	setitimer(ITIMER_PROF, &(struct itimerval){ { 0, 10000 }, { 0, 10000 } }, 0);
	if (getenv("KH_AT")) {
		int fd = open(getenv("KH_AT"), O_RDWR | O_CREAT | O_TRUNC, 0644); void *p = fd < 0 || ftruncate(fd, 16) ? MAP_FAILED : mmap(0, 16, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
		if (p != MAP_FAILED) kept_at = p;
		if (fd >= 0) close(fd);
	}
	const char *mode = av[3]; if (getenv("KH_ME")) mine = atoi(getenv("KH_ME"));
	old = getenv("KH_OLD") ? OLD : 0;
	if (getenv("KH_TABLES")) for (int i = 0; i < nZ; i++) {         /* each of the unit's own tables again, before a page that nobody has: who reads past its end faults there */
		size_t z = T[Z[i].ty].size; u8 *at = (u8 *)TABLES + (u64)i * 16 * PG;
		if (!z || z > 15 * PG || Z[i].rw) continue;
		if (mmap(at, 15 * PG, PROT_READ | PROT_WRITE, fl, -1, 0) == MAP_FAILED) die("mmap: %s", strerror(errno));
		memcpy(at + 15 * PG - z, (void *)Z[i].at, z); mprotect(at, 15 * PG, PROT_READ); Z[i].at = (u64)at + 15 * PG - z;
	}
	if (!strcmp(mode, "show")) {
		loud = 1; limit = 400;
		FILE *f = fopen(av[4], "rb"); struct cas c; struct res r[MAXCALLS];
		if (!f || fseek(f, atol(av[5]) * sizeof c, SEEK_SET) || fread(&c, sizeof c, 1, f) != 1) die("no case %s", av[5]);
		one(&c, r); return 0;
	}
	if (ac < 7) die("usage");
	static struct res r[MAXCALLS]; static struct cas c, keep[4096]; static u64 id, last = -1UL;
	if (getenv("KH_LIMIT")) limit = atoi(getenv("KH_LIMIT"));
	if (!strcmp(mode, "check")) {
		static u32 F0, pass; static u64 k, from, n; static FILE *cf, *wf; static struct { int m; struct res r[MAXCALLS]; } __attribute__((packed)) w;
		F0 = atoi(av[6]); from = strtoull(av[7], 0, 0);
		if (!(cf = fopen(av[4], "rb")) || !(wf = fopen(av[5], "rb"))) die("no cases, or no record of them");
		for (pass = 0; pass < 2; pass++) {
			rewind(cf); rewind(wf);
			for (k = 0; fread(&c, sizeof c, 1, cf) == 1; k++) {
				if (fread(&w, sizeof w, 1, wf) != 1) die("the record is short");
				if ((c.f == F0) == pass || n++ < from) continue;
				now_case = id++; memset(r, 0, sizeof r);
				int m = one(&c, r);
				for (int q = 0; q < w.m; q++) {
					int o = w.r[q].out;
					if (o && o != SIGILL && o != NORETURN) break;
					if (q >= m || o != (int)r[q].out || w.r[q].log != r[q].log || w.r[q].ret != r[q].ret || w.r[q].soft != r[q].soft || r[q].left > w.r[q].left) { printf("%lu %lu %d\n", k, n, q); return 1; }
				}
			}
		}
		if (!id) die("no case");
		printf("%lu cases\n", id); return 0;
	}
	FILE *out = fopen(av[5], "wb"); if (!out) die("%s: %s", av[5], strerror(errno));
	int gen = !strcmp(mode, "gen"); FILE *cf = fopen(av[4], gen ? "wb" : "rb"); if (!cf) die("%s: %s", av[4], strerror(errno));
	setvbuf(out, 0, _IOFBF, 1 << 20); setvbuf(cf, 0, _IOFBF, 1 << 20);
	u64 N = gen ? strtoull(av[7], 0, 0) : 0, seed = gen ? strtoull(av[8], 0, 0) : 0;
	int part = 0, nparts = 0; if (getenv("KH_PART") && sscanf(getenv("KH_PART"), "%d/%d", &part, &nparts) != 2) die("KH_PART: K/N");
	if (gen) for (int q = 0; q < nF; q++) {
		if (nparts && q % nparts != part - 1) continue;      /* (a large unit is judged in parts, a run each) */
		if (!(F[q].on & 1) || !only(F[q].name)) continue;       /* (each function's cases are its own seed's) */
		static int nkeep, idle; static u64 n;
		nkeep = idle = 0; plant();
		gs = mix(seed * 1000003 + q);
		for (n = 0; n < N && idle < 40; n++) {      /* a function that mostly has no end is not drawn on */
			memset(&c, 0, sizeof c); c.f = q; if (getenv("KH_DEPTH")) c.nov = atoi(getenv("KH_DEPTH")) << 8;
			if (getenv("KH_OWN")) c.nov |= 1 << 16;
			if (nkeep && G(2)) {            /* one that reached something, a few of its draws drawn again */
				c = keep[G(3) ? nkeep - 1 - G(nkeep > 8 ? 8 : nkeep) : G(nkeep)];
				int k = 1 + G(3);
				while (k--) { u32 s = (c.nov & 255) < 8 ? c.nov++ & 255 : (u32)G(8); u64 st = G(4) ? 2 : G(2) ? 1 : 2 + G(MAXCALLS); c.ov[s].key = (st << 20 | (G(4) ? 0 : 1 + G(6))) << 24 | G(G(2) ? 12 : 120); c.ov[s].val = mix(gs ^ s); }
			} else { if (!nkeep && n) G(1); c.seed = mix(gs ^ 0x5bd1e995); }       /* (before one is kept nothing else moves the seed on: every case was the first again) */
			now_case = id++; u64 was = fresh;
			c.nov &= 0x19ffff; if (getenv("KH_LENT")) c.nov |= 1 << 19; if (getenv("KH_EDGE")) c.nov |= 1 << 20; if (listed(getenv("KH_SKIPC"), now_case) || listed(getenv("KH_NOTC"), q)) c.nov |= 1 << 17; if (listed(getenv("KH_SKIPR"), now_case) || listed(getenv("KH_NOTR"), q)) c.nov |= 1 << 18;
			memset(r, 0, sizeof r);
			int m = one(&c, r);
			idle += r[m - 1].out == ENDLESS;
			if (fresh != was && nkeep < 4096) keep[nkeep++] = c;
			write_all(cf, &c, sizeof c); write_all(out, &m, 4); write_all(out, r, sizeof r);
		}
	} else while (fread(&c, sizeof c, 1, cf) == 1) {
		if (c.f != last) plant(), last = c.f;
		now_case = id++; memset(r, 0, sizeof r);
		int m = one(&c, r);
		write_all(out, &m, 4); write_all(out, r, sizeof r);
	}
	if (fclose(out) || fclose(cf)) die("a write failed");
	FILE *h = fopen(av[6], "w"); if (!h) die("%s: %s", av[6], strerror(errno));
	for (int i = 0; i < nB; i++) if (ever[B[i] - text0]) fprintf(h, "%lx\n", B[i]);
	fclose(h);
	printf("%lu cases\n", id);
	return 0;
}
