/* bare. Our own writing: counters that are files, against a plain table of them: made, written, read whole or one at a time, waited for where a read finds nothing or a write no room,
 * asked what they are ready for, signalled from outside, and gone with their last holder. */
#include "bare.h"
struct counter { u32 ref, pad; struct queue { u32 lock, pad; struct link { struct link *next, *prev; } head; } q; ul n; u32 flags; int id; }; struct entry { u32 flags, pad; void *who, *f; struct link at; };
struct file { ul a; void **op, *b; struct counter *c; ul d; u32 flags, e; long ref; int number; }; struct call { struct file *f; ul pos, a, b; int flags; u8 more[60]; }; struct to { u8 a[24]; ul left; u8 *at; }; struct table { void (*f)(void *, void *, void *); u32 key; }; struct fd { ul word; };
_Static_assert(sizeof(struct counter) == 48 && sizeof(struct entry) == 40 && __builtin_offsetof(struct to, left) == 24, "");
void eventfd_signal_mask(struct counter *, u32), eventfd_ctx_put(struct counter *), eventfd_ctx_do_read(struct counter *, ul *); int eventfd_ctx_remove_wait_queue(struct counter *, struct entry *, ul *); struct file *eventfd_fget(int); struct counter *eventfd_ctx_fdget(int), *eventfd_ctx_fileget(struct file *);
long __arm64_sys_eventfd2(ul *), __arm64_sys_eventfd(ul *);
#define N 24
static struct file files[N]; static struct { bool open; ul n; u32 flags; int more; } p[N]; static bool used[N]; static _Alignas(64) u8 room[100 * 64]; static struct pieces jar = { room, 64, 100 }; static long woken, waited, broken; static int wants; static struct file other;
void *kmalloc_caches[8][20]; void *__kmalloc_cache_noprof(void *c, unsigned g, ul n) { if (rnd() % 20 == 0) return 0; if (n != 48) printf("%lu asked\n", n); return piece(&jar); } void *__kmalloc_noprof(ul n, unsigned g) { return __kmalloc_cache_noprof(0, g, n); } void kfree(const void *q) { if (q) unpiece(&jar, (void *)q); }
void __check_object_size(const void *q, ul n, bool to) {} bool validate_usercopy_range(ul a, ul b, bool c, void *d) { return 1; }
int get_unused_fd_flags(u32 f) { add(f); if (rnd() % 20 == 0) return -24; for (int i = 0; i < N; i++) if (!used[i]) { used[i] = 1; return i; } return -24; } void put_unused_fd(u32 k) { used[k] = 0; }
struct file *anon_inode_getfile_fmode(const char *name, void *op, void *own, int flags, u32 mode) { if (rnd() % 20 == 0) return (void *)-23l; add(mode); for (int i = 0; i < N; i++) if (!files[i].ref) { files[i] = (struct file) { .op = op, .c = own, .flags = flags, .ref = 1, .number = -1 }; return &files[i]; } printf("no file\n"); return (void *)-23l; }
void fput(struct file *f) { if (f == &other) return; if (--f->ref < 0) printf("a file let go twice\n"); if (!f->ref) ((int (*)(void *, void *))f->op[15])(0, f); }
void fd_install(u32 k, struct file *f) { if (!used[k] || k >= N) printf("no number\n"); f->number = k; } static struct file *at(int k) { if (k == 99) return &other; for (int i = 0; i < N; i++) if (files[i].ref && files[i].number == k) return &files[i]; return 0; }
struct file *fget(u32 k) { struct file *f = at(k); if (f && f != &other) f->ref++; return f; } struct fd fdget(u32 k) { bool own = rnd() & 1; return (struct fd) { at(k) ? (ul)(own ? fget(k) : at(k)) | own : 0 }; }
static bool ids[N * 2]; int ida_alloc_range(void *a, u32 from, u32 to, unsigned g) { for (int i = 0; i < N * 2; i++) if (!ids[i]) { ids[i] = 1; return i; } return -28; } void ida_free(void *a, u32 k) { if (!ids[k]) printf("an id twice\n"); ids[k] = 0; }
void __init_waitqueue_head(struct queue *q, const char *name, void *key) { q->lock = 0; q->head.next = q->head.prev = &q->head; } int __wake_up(void *q, u32 mode, int nr, void *key) { add((ul)key); add(mode); add(nr); return 0; }
void __wake_up_locked_key(struct queue *q, u32 mode, void *key) { int n = 0; for (struct link *l = q->head.next; l != &q->head; l = l->next) n++; if (!n || !locks) printf("nobody to wake\n"); woken++; add(n); add((ul)key); add(mode); }
int autoremove_wake_function(void *e, unsigned m, int s, void *k) { return 0; } long noop_llseek(void *f, long o, int w) { return 0; }
static void hang(struct queue *q, struct entry *e) { e->at.prev = q->head.prev; e->at.next = &q->head; q->head.prev->next = &e->at; q->head.prev = &e->at; } static void *here;
/* a wait: the lock let go, somebody else reads or writes, or a signal comes */
int do_wait_intr_irq(struct queue *q, struct entry *e) { struct counter *c = (void *)((u8 *)q - 8); if (locks != 1) printf("waits with %d locks\n", locks); waited++; if (e->f != autoremove_wake_function || e->who != here) printf("another waits\n"); if (e->at.next == &e->at) hang(q, e);
	if (rnd() % 5 == 0) { broken++; return -512; } if (rnd() % 3) c->n = wants; return 0; }
ul __arch_copy_from_user(void *to, const void *from, ul n) { if (rnd() % 30 == 0) return n; for (ul i = 0; i < n; i++) ((u8 *)to)[i] = ((const u8 *)from)[i]; return 0; } ul _copy_to_iter(const void *a, ul n, struct to *t) { if (n > t->left || rnd() % 30 == 0) return 0; for (ul i = 0; i < n; i++) *t->at++ = ((const u8 *)a)[i]; t->left -= n; return n; }
void seq_printf(void *m, const char *f, ...) { __builtin_va_list a; __builtin_va_start(a, f); add(__builtin_va_arg(a, ul)); add(__builtin_va_arg(a, int)); add(__builtin_va_arg(a, int)); __builtin_va_end(a); adds(f, 60); }
static void asked(void *f, void *q, void *t) { add(((struct file *)f)->number); if (q != &((struct file *)f)->c->q) printf("another queue\n"); }
int main(void)
{
	static void *none[64]; other.op = none; other.ref = 1; here = task(0); int made = 0, reads = 0, writes = 0;
	for (int k = 0; k < 60000; k++) {
		int i = rnd() % N; struct file *f = p[i].open ? at(i) : 0; struct counter *c = f ? f->c : 0; if (p[i].open && !f) { printf("%d is gone\n", i); break; }
		struct entry w[2]; int n = c ? rnd() % 3 : 0; for (int j = 0; j < n; j++) w[j] = (struct entry) { .who = &w[j] }, hang(&c->q, &w[j]);
		switch (rnd() % 10) {
		case 0: case 1: { u32 fl = (rnd() & 1) | (rnd() & 1) << 11 | (rnd() & 1) << 19 | (rnd() % 30 == 0) << 5; ul r[42] = { [34] =  rnd() % 4 ? rnd() % 5 : (u32)rnd(), [1] = fl }; bool old = rnd() % 4 == 0; long g = old ? __arm64_sys_eventfd(r) : __arm64_sys_eventfd2(r); if (g < 0) { add(g); if (fl >> 5 & 1 && !old && g != -22) printf("taken\n"); break; }
			if (g >= N || p[g].open || !at(g)) { printf("%ld given\n", g); break; } p[g].open = 1; p[g].n = r[34]; p[g].flags = old ? 0 : fl; struct file *x = at(g); if ((x->flags & 1 << 11) != (p[g].flags & 1 << 11)) printf("its flags\n"); made++; break; }
		case 2: case 3: case 4: if (c) { ul v = 77, was = c->n; struct to t = { .left = rnd() % 30 ? 8 : 4, .at = (u8 *)&v }; struct call q = { f, .flags = rnd() % 5 ? 0 : 8 }; wants = 1 + rnd() % 5; ul before = t.left; long r = ((long (*)(void *, void *))f->op[5])(&q, &t); add(r); add(v); reads++;
			if (before == 4 ? r != -22 : was ? r != 8 && r != -14 : f->flags >> 11 & 1 || q.flags ? r != -11 : r != 8 && r != -14 && r != -512) printf("read: %ld of %lu\n", r, was); if (r == 8 && was && v != (p[i].flags & 1 ? 1 : was)) printf("%lu read of %lu\n", v, was);
			if (was && before == 8 && c->n != was - (p[i].flags & 1 ? 1 : was)) printf("%lu left of %lu\n", c->n, was); p[i].n = c->n; } break;
		case 5: case 6: if (c) { ul v = rnd() % 6 ? rnd() % 9 : -(rnd() % 5), was = c->n; wants = rnd() % 4; long r = ((long (*)(void *, void *, ul, void *))f->op[4])(f, &v, rnd() % 30 ? 8 : 4, 0); add(r); writes++; if (r == 8 && ~was > v && c->n != was + v) printf("%lu and %lu are %lu\n", was, v, c->n); if (r != 8 && r != -512 && c->n != was) printf("a lost write\n"); p[i].n = c->n; } break;
		case 7: if (c) { struct table t = { asked, 5 }; u32 r = ((u32 (*)(void *, void *))f->op[9])(f, rnd() % 5 ? &t : 0), e = (c->n > 0) | (c->n == -1ul) << 3 | (c->n < -2ul) << 2; if (r != e) printf("ready for %x, not %x\n", r, e); ((void (*)(void *, void *))f->op[27])(0, f); } break;
		case 8: { int o = rnd() % 9 ? i : 99; struct counter *x = rnd() & 1 ? eventfd_ctx_fdget(o) : at(o) ? eventfd_ctx_fileget(at(o)) : (void *)-9l; if (o == 99 ? x != (void *)-22l : !c ? x != (void *)-9l : x != c) { printf("another counter\n"); break; } struct file *y = eventfd_fget(o); if (o == 99 ? y != (void *)-22l : !c ? y != (void *)-9l : y != f) printf("another file\n");
			if (o == 99 || !c) break; fput(f); ul was = c->n, got = 0; eventfd_signal_mask(x, rnd() & 0x10); if (c->n != was + (was != -1ul)) printf("signalled: %lu, %lu\n", was, c->n); if (n) { int r = eventfd_ctx_remove_wait_queue(x, &w[--n], &got); add(r); add(got); if (r != (got ? 0 : -11)) printf("taken: %d\n", r); } p[i].n = c->n; eventfd_ctx_put(x); break; }
		default: if (c && rnd() & 1) { while (n) n--, c->q.head.next = c->q.head.prev = &c->q.head; p[i].open = 0; used[i] = 0; fput(f); c = 0; } break;
		}
		if (c) { int left = 0; for (struct link *l = c->q.head.next; l != &c->q.head; l = l->next) left++; if (left != n) printf("%d wait, not %d\n", left, n); c->q.head.next = c->q.head.prev = &c->q.head; if (c->ref != 1 || c->n != p[i].n) printf("%u holders, %lu in it\n", c->ref, c->n); }
		if (locks || readers) { printf("%d locks left\n", locks); break; }
	}
	for (int i = 0; i < N; i++) if (p[i].open) fput(at(i)); int left = 0; for (int i = 0; i < N * 2; i++) left += ids[i]; printf("%d made, %d reads, %d writes, %ld woken, %ld waited, %ld broken off; %ld pieces and %d ids left\n", made, reads, writes, woken, waited, broken, jar.live, left); said("counters"); return 0;
}
