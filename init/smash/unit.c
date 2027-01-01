/* unit.c: the functions bin/boot-smash looks at, by gcc or by c2r and rustc (our own writing): one that lets a neighbour write past an array of its frame, and three whose argument
 * registers all have something in them when they return. No header, so that both compilers get the same text. */
typedef unsigned long u64;

extern void smash_fill(unsigned char *p, u64 n);
extern u64 smash_next(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f);

u64 smash_it(u64 n);
u64 smash_it(u64 n)
{
	unsigned char a[16];
	smash_fill(a, n);
	return a[0] + 2 * a[15];
}

/* one ordinary return */
u64 smash_plain(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f);
u64 smash_plain(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) { return (a ^ b) + (c ^ d) * 3 + (e ^ f) * 5; }

/* an ordinary return, and a call in the last place that hands all six on: the caller here gives an even A, so the first is taken */
u64 smash_tail(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f);
u64 smash_tail(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)
{
	if (a & 1) return smash_next(b, c, d, e, f, a);
	return (a ^ b) + (c ^ d) * 3 + (e ^ f) * 5;
}

/* a register that an assembly statement alone names */
u64 smash_said(u64 a);
u64 smash_said(u64 a)
{
	u64 r;
	__asm__("leaq (%1,%1,2), %%r10\n\tmovq %%r10, %0" : "=r"(r) : "r"(a) : "r10");
	return r;
}
