/* What a transcript of calls never shows, for the generated harness (printed by c2r and run as a unit is; plan/KHARNESS.md, "Old bytes"): old bytes in a structure's padding, a _Bool
   among an asm statement's numbers. Our own text; gcc's object is the reference. */
struct key { unsigned char kind; unsigned long id; unsigned short port; };
struct four { char a; int b; char c; long d; };

void key_either(struct key *p, int c, unsigned char k, unsigned long id)
{
	*p = c ? (struct key){ .kind = k, .id = id, .port = 7 } : (struct key){ .kind = 1, .id = id + 1, .port = k };
}
struct key key_given(unsigned char k, unsigned long id)
{
	return (struct key){ .kind = k, .id = id, .port = 9 };
}
void key_local(struct key *p, unsigned char k, unsigned long id)
{
	struct key l = { .kind = k, .id = id, .port = (unsigned short)(id >> 3) };
	*p = l;
}
void four_local(struct four *p, int n)
{
	struct four l = { .a = (char)n, .b = n * 3, .c = (char)(n >> 8), .d = n };
	if (n & 1)
		l.b++;
	*p = l;
}
/* nothing to find: gcc copies what was there */
void key_copied(struct key *p, const struct key *q) { *p = *q; }

static inline __attribute__((__always_inline__)) int numbered(const _Bool b, int v)
{
	int r = v;
	__asm__("addl %1, %0" : "+r"(r) : "i"((int)b * 2 + 1));
	return b ? r : -r;
}
int two_numbers(int v, unsigned long f) { return (f & 4) ? numbered(2, v) : numbered(0, v); }
int set_number(int v) { return numbered(16, v); }
/* the number is part of an address handed on: 6 is 1 as a _Bool */
static int row[8] = { 5, 11, 17, 23, 31, 41, 47, 59 };
static inline __attribute__((__always_inline__)) int at_place(int *k)
{
	int r;
	__asm__("movl %c1(%%rip), %0" : "=r"(r) : "i"(k), "m"(*k));
	return r;
}
static inline __attribute__((__always_inline__)) int placed(_Bool n) { return at_place(&row[n]); }
int six(int v) { return v ? placed(6) : placed(0); }
/* a structure that holds a union: bytes one member has and another does not are no padding */
struct depot { union { struct { unsigned int lane, stop; const char *label; } moving; struct { unsigned short shelf; unsigned long tag; } stored; } at; int count; };
void depot_either(struct depot *p, int c, const char *s, unsigned int v, unsigned long t)
{
	*p = c ? (struct depot){ .at.moving = { .lane = v, .stop = ~v, .label = s }, .count = c } : (struct depot){ .at.stored = { .shelf = (unsigned short)v, .tag = t }, .count = 2 };
}
void depot_local(struct depot *p, const char *s, unsigned int v)
{
	struct depot l = { .at.moving = { .lane = v, .stop = v ^ 0x55555555, .label = s }, .count = 3 };
	*p = l;
}
static __attribute__((__noinline__)) struct depot depot_made(const char *s, unsigned int v)
{
	return (struct depot){ .at.moving = { .lane = v + 1, .stop = v * 3 + 1, .label = s }, .count = 4 };
}
void depot_result(struct depot *p, const char *s, unsigned int v) { *p = depot_made(s, v); }
/* the first member's padding is the second's data, and the value comes from memory: nobody says which member it was made from */
struct parcel { short weight; union { struct { unsigned short shelf; unsigned long tag; } stored; struct { unsigned int lane, stop; const char *label; } moving; } at; };
void parcel_either(struct parcel *p, struct parcel *q, struct parcel *r, int c) { *p = c ? *q : *r; }
void parcel_local(struct parcel *p, struct parcel *q, short w) { struct parcel l = *q; l.weight = w; *p = l; }
static __attribute__((__noinline__)) struct parcel parcel_taken(struct parcel *q, struct parcel *r, int c) { return c ? *q : *r; }
void parcel_result(struct parcel *p, struct parcel *q, struct parcel *r, int c) { *p = parcel_taken(q, r, c); }
