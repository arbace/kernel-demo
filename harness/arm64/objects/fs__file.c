/* bare. Our own writing: the numbers of open files, against a plain table of them: asked, given, moved, closed, marked for the next program, copied to another process and shared with a
 * second; the table grows as the numbers do. A number is the lowest free one, a file is held as often as it has numbers, and nothing is left when the tables go. */
#include "bare.h"
struct file { u32 lock, mode; void *op; u8 more[152]; long ref; }; _Static_assert(sizeof(struct file) == 176, ""); struct fd { ul word; }; struct range { unsigned from, to; }; extern u8 init_files[];
void *dup_fd(void *, struct range *); void put_files_struct(void *), put_unused_fd(unsigned), fd_install(unsigned, struct file *), do_close_on_exec(void *), set_close_on_exec(unsigned, int); int get_unused_fd_flags(unsigned), close_fd(unsigned), replace_fd(unsigned, struct file *, unsigned), f_dupfd(unsigned, struct file *, unsigned), iterate_fd(void *, unsigned, int (*)(const void *, struct file *, unsigned), const void *), receive_fd(struct file *, int *, unsigned); bool get_close_on_exec(unsigned);
struct file *fget(unsigned), *fget_raw(unsigned), *file_close_fd(unsigned), *fget_task(void *, unsigned); struct fd fdget(unsigned), fdget_pos(unsigned); void __f_unlock_pos(struct file *);
/* memory in steps of two, a freed piece given again */
static _Alignas(4096) u8 room[1 << 24]; static ul used; static void *spare[30]; static long live;
static void *get(ul n) { int k = 5; while ((1ul << k) < n + 16) k++; ul *p = spare[k]; if (p) spare[k] = *(void **)(p + 2); else { p = (ul *)(room + used); used += 1ul << k; if (used > sizeof room) { printf("no room\n"); used = 0; } } p[0] = k; for (ul i = 16; i < 1ul << k; i++) ((u8 *)p)[i] = 0xa5; live++; return p + 2; }
void kfree(const void *q) { if (!q) return; ul *p = (ul *)q - 2; int k = p[0]; for (ul i = 16; i < 1ul << k; i++) ((u8 *)p)[i] = 0xdb; *(void **)(p + 2) = spare[k]; spare[k] = p; live--; } void kvfree(const void *p) { kfree(p); }
void *__kvmalloc_node_noprof(ul n, ul al, unsigned g, int node) { u8 *p = get(n); if (g & 0x100) for (ul i = 0; i < n; i++) p[i] = 0; return p; } void *__kmalloc_cache_noprof(void *c, unsigned g, ul n) { return get(n); } void *__kmalloc_noprof(ul n, unsigned g) { return get(n); } void *files_cachep, *kmalloc_caches[4][16]; void *kmem_cache_alloc_noprof(void *c, unsigned g) { return get(704); } void kmem_cache_free(void *c, void *p) { kfree(p); }
void __bitmap_set(ul *m, unsigned s, int n) { for (; n--; s++) m[s / 64] |= 1ul << s % 64; } ul _find_next_bit(const ul *a, ul n, ul i) { for (; i < n; i++) if (a[i / 64] >> i % 64 & 1) return i; return n; } ul _find_next_zero_bit(const ul *a, ul n, ul i) { for (; i < n; i++) if (!(a[i / 64] >> i % 64 & 1)) return i; return n; } ul _find_last_bit(const ul *a, ul n) { for (ul i = n; i--;) if (a[i / 64] >> i % 64 & 1) return i; return n; }
int security_file_receive(void *f) { return 0; } void __receive_sock(void *f) {} void synchronize_rcu(void) { settle(); } int dynamic_cond_resched(void) { return 0; } void __init_waitqueue_head(void *q, const char *n, void *k) {} void __wake_up(void *q, unsigned m, int n, void *k) {} void __warn_printk(const char *f, ...) { printf("warned: %s", f); }
void fput(struct file *f) { if (f->ref-- < 0) printf("a file let go twice\n"); } int filp_close(struct file *f, void *id) { add((ul)id != 0); fput(f); return 0; }
#define SIGNAL 2752 /* (the places of the text's own structures) */
#define RLIM 704
static void *ops[64];
#define F 40
#define M 700
static struct file files[F]; static long held[F]; static struct { short f[M]; bool cl[M]; void *t; } p[3]; static ul limits[64]; static int at;
static void turn(int k) { at = k; be(k); } static int low(int from) { for (int i = from; i < M; i++) if (p[at].f[i] < 0) return i; return M; }
static int seen(const void *x, struct file *f, unsigned n) { add(n); add(f - files); (*(int *)x)++; return n == 555; }
static void check(int k) { for (int i = 0; i < F; i++) { long n = 0; for (int j = 0; j < 3; j++) if (p[j].t) for (int m = 0; m < M; m++) n += p[j].f[m] == i; if (files[i].ref != n + held[i]) printf("file %d is held %ld times, not %ld, after %d\n", i, files[i].ref, n + held[i], k); } }
int main(void)
{
	limits[7 * 2] = M - 20; limits[7 * 2 + 1] = M; u8 *sig = get(4096); for (int i = 0; i < 4096; i++) sig[i] = 0; for (int i = 0; i < 32; i++) *(ul *)(sig + RLIM + i * 8) = limits[i];
	for (int i = 0; i < F; i++) files[i].ref = 0, files[i].op = ops, files[i].mode = i % 7 ? 3 | (i & 1) << 15 : 1 << 14; long first = live; for (int j = 0; j < 3; j++) for (int m = 0; m < M; m++) p[j].f[m] = -1;
	for (int k = 0; k < 3; k++) *(void **)((u8 *)task(k) + 2720) = 0, *(void **)((u8 *)task(k) + SIGNAL) = sig;
	turn(0); p[0].t = dup_fd(init_files, 0); *(void **)((u8 *)task(0) + 2720) = p[0].t;
	for (int k = 0; k < 40000; k++) {
		int f = rnd() % F, n = rnd() % 3 ? rnd() % 90 : rnd() % (M - 25), cl = rnd() & 1; typeof(&p[0]) t = &p[at];
		switch (rnd() % 14) {
		case 0: case 1: case 2: { int got = get_unused_fd_flags(cl ? 0x80000 : 0), w = low(0); if (w >= M - 20 ? got != -24 : got != w) printf("%d given for %d\n", got, w); if (got >= 0) { if (rnd() % 8) { files[f].ref++; fd_install(got, &files[f]); t->f[got] = f; t->cl[got] = cl; } else put_unused_fd(got); } break; }
		case 3: case 4: case 5: { int r = close_fd(n); if (r != (t->f[n] < 0 ? -9 : 0)) printf("closed: %d\n", r); t->f[n] = -1; t->cl[n] = 0; break; }
		case 6: { int r = replace_fd(n, &files[f], cl ? 0x80000 : 0); if (r) printf("replaced: %d for %d\n", r, n); t->f[n] = f; t->cl[n] = cl; break; }
		case 7: { int w = low(n), r = f_dupfd(n, &files[f], cl ? 0x80000 : 0); if (w >= M - 20 ? r != -24 : r != w) printf("from %d: %d for %d\n", n, r, w); if (r >= 0) { t->f[r] = f; t->cl[r] = cl; } break; }
		case 8: { bool raw = rnd() & 1; struct file *x = raw ? fget_raw(n) : fget(n); int w = t->f[n]; if (w >= 0 && !raw && files[w].mode & 1 << 14) w = -1; if (x != (w < 0 ? 0 : &files[w])) printf("another file at %d\n", n); if (x) fput(x); break; }
		case 9: { struct fd d = rnd() & 1 ? fdget(n) : fdget_pos(n); struct file *x = (void *)(d.word & ~7ul); int w = t->f[n]; if (w >= 0 && files[w].mode & 1 << 14) w = -1; if (x != (w < 0 ? 0 : &files[w])) printf("another file by %d\n", n); add(d.word & 7); if (d.word & 2) __f_unlock_pos(x); if (d.word & 1) fput(x); break; }
		case 10: if (t->f[n] >= 0) { set_close_on_exec(n, cl); t->cl[n] = cl; } if (t->f[n] >= 0 && get_close_on_exec(n) != t->cl[n]) printf("the mark of %d\n", n); break;
		case 11: { int c = 0, w = 0, r = iterate_fd(t->t, n, seen, &c); for (int i = n; i < M; i++) if (t->f[i] >= 0) { w++; if (i == 555) break; } if (c != w) printf("%d seen of %d\n", c, w); add(r); break; }
		case 12: if (rnd() % 30 == 0) { do_close_on_exec(t->t); for (int i = 0; i < M; i++) if (t->f[i] >= 0 && t->cl[i]) t->f[i] = -1, t->cl[i] = 0; } else { struct file *x = file_close_fd(n); if (x != (t->f[n] < 0 ? 0 : &files[t->f[n]])) printf("another file closed\n"); if (x) fput(x); t->f[n] = -1; t->cl[n] = 0; } break;
		default: if (rnd() % 40) { turn(rnd() % 3); if (!p[at].t) turn(0); break; }
			{ int o = 1 + rnd() % 2; if (p[o].t) { if (o == at) turn(0); put_files_struct(p[o].t); *(void **)((u8 *)task(o) + 2720) = 0; p[o].t = 0; for (int i = 0; i < M; i++) p[o].f[i] = -1, p[o].cl[i] = 0; }
			  else { struct range h = { rnd() % 100, 100 + rnd() % 700 }; bool hole = rnd() & 1; void *d = dup_fd(p[at].t, hole ? &h : 0); if ((ul)d > -4096ul) { printf("no copy\n"); break; } p[o] = p[at]; p[o].t = d; if (hole) for (int i = h.from; i < M && i <= h.to; i++) p[o].f[i] = -1, p[o].cl[i] = 0; *(void **)((u8 *)task(o) + 2720) = d; if (hole) { int was = at; turn(o); for (unsigned i = h.from; i < M && i <= h.to; i++) close_fd(i); turn(was); } } } /* (the hole may be copied: who asked closes it) */
		}
		if (k % 64 == 0) { settle(); check(k); }
	}
	turn(0); long sum = 0; for (int j = 0; j < 3; j++) if (p[j].t) { for (int m = 0; m < M; m++) sum += p[j].f[m] >= 0; put_files_struct(p[j].t); p[j].t = 0; } settle(); check(-1);
	printf("%ld open at the end, %ld pieces left\n", sum, live - first); said("files"); return 0;
}
