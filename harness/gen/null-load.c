/* What a load that gcc leaves out says (bin/run-kh; plan/KHARNESS.md, "A load gcc leaves out"). Of our own writing.
 * early: C's text loads before it asks, gcc after; rustc as the text: a bad address is outside C, and no difference.
 * late: C's text loads only where the answer needs it. The control moves the load of its Rust up: that is a fault, and must be told. */
extern int kh_weigh(int);
int kh_early(int n, int *p)
{
	int v = *p;
	if (n <= 0)
		return 0;
	for (; n; n >>= 1)
		if (kh_weigh(n) > v)
			return 1;
	return kh_weigh(v);
}
int kh_late(int *p, int c) { if (!c) return 0; return *p - c; }
