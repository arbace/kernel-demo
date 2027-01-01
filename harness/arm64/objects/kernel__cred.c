/* bare. Our own writing: who a task is: its credentials prepared, changed, committed or given up, copied to a new task or shared with it, held by another and let go. What they name
 * (users, their counts, namespaces, groups, keys) is held as often as there are credentials that name it, and nothing of them is left when the tasks have gone. */
#include "bare.h"
struct cred { long usage; u32 uid, gid, suid, sgid, euid, egid, fsuid, fsgid, bits, pad; ul inh, permitted, effective, bset, ambient; u8 jit; u8 *key[4]; void *security; struct user { int n; } *user; u8 *ns; u8 *uc; struct groups { int n, len; u32 gid[8]; } *groups; struct head rcu; };
_Static_assert(sizeof(struct cred) == 184 && __builtin_offsetof(struct cred, user) == 136 && __builtin_offsetof(struct cred, rcu) == 168, "");
struct cred *prepare_creds(void), *prepare_exec_creds(void), *prepare_kernel_cred(void *), *cred_alloc_blank(void); const struct cred *get_task_cred(void *); int copy_creds(void *, ul), commit_creds(struct cred *), cred_fscmp(const struct cred *, const struct cred *),
	set_cred_ucounts(struct cred *), set_create_files_as(struct cred *, void *), set_security_override(struct cred *, u32); void abort_creds(struct cred *), exit_creds(void *), __put_cred(struct cred *), cred_init(void);
#define AT(p, o, t) (*(t *)((u8 *)(p) + (o))) /* (the places of the text's own structures) */
#define CRED(k) AT(task(k), 2624, struct cred *)
#define REAL(k) AT(task(k), 2616, struct cred *)
#define NS 4
#define IDS 6
_Alignas(64) u8 init_user_ns[960]; static _Alignas(64) u8 more_ns[NS - 1][960], uc[NS][IDS][192], keys[8][224]; static u8 *ns(int i) { return i ? more_ns[i - 1] : init_user_ns; }
static struct user users[IDS]; static struct groups groups[4]; static long tasks_of[NS][IDS], prepared, given, dumped, told; int suid_dumpable = 2;
#define NS_REF(i) AT(ns(i), 256, int)
#define UC_REF(i, j) AT(uc[i][j], 48, int)
#define UC_NS(p) AT(p, 16, u8 *)
#define UC_ID(p) AT(p, 24, u32)
static _Alignas(64) u8 room[600 * 192]; static struct pieces jar = { room, 192, 600 };
void *__kmem_cache_create_args(const char *n, unsigned size, void *a, unsigned f) { add(size); add(f); return &jar; }
void *kmem_cache_alloc_noprof(void *c, unsigned g) { if (rnd() % 60 == 0) return 0; u8 *p = piece(c); if (p && g & 0x100) for (int i = 0; i < 192; i++) p[i] = 0; return p; } void kmem_cache_free(void *c, void *p) { unpiece(c, p); }
static int fails(void) { return rnd() % 25 ? 0 : -12; }
int security_prepare_creds(struct cred *n, const struct cred *o, unsigned g) { prepared++; if (n->security) printf("another's label\n"); if (fails()) return -12; n->security = &prepared; return 0; } int security_cred_alloc_blank(struct cred *n, unsigned g) { return fails(); }
void security_cred_free(struct cred *c) { given++; c->security = 0; } int security_kernel_act_as(struct cred *c, u32 id) { return id % 3 ? 0 : -1; } int security_kernel_create_files_as(struct cred *c, void *i) { return (int)c->fsuid; }
void key_put(u8 *k) { if (k && --AT(k, 0, int) < 1000) printf("a key let go twice\n"); } void free_uid(struct user *u) { if (u && --u->n < 1000) printf("a user let go twice\n"); } void put_ucounts(u8 *u) { if (u && --AT(u, 48, int) < 1000) printf("a count let go twice\n"); }
bool rcuref_get_slowpath(void *r) { printf("the slow way\n"); return 0; } void groups_free(struct groups *g) { printf("groups let go twice\n"); } void __put_user_ns(void *n) { printf("a namespace let go twice\n"); } void panic(const char *f, ...) { printf("panic: %s\n", f); }
static int id_of(u8 *u) { return UC_ID(u); } static int ns_of(u8 *n) { for (int i = 0; i < NS; i++) if (n == ns(i)) return i; printf("no namespace\n"); return 0; }
long inc_rlimit_ucounts(u8 *u, int t, long v) { add(t); return tasks_of[ns_of(UC_NS(u))][id_of(u)] += v; } bool dec_rlimit_ucounts(u8 *u, int t, long v) { return (tasks_of[ns_of(UC_NS(u))][id_of(u)] -= v) == 0; }
u8 *alloc_ucounts(u8 *n, u32 uid) { if (fails()) return 0; int i = ns_of(n); UC_REF(i, uid)++; return uc[i][uid]; }
int create_user_ns(struct cred *c) { if (fails()) return -28; int i = rnd() % NS; NS_REF(i)++; int o = ns_of(c->ns); if (o) NS_REF(o)--; else NS_REF(0)--; c->ns = ns(i); return 0; }
int install_thread_keyring_to_cred(struct cred *c) { int k = rnd() % 8; AT(keys[k], 0, int)++; c->key[2] = keys[k]; return 0; }
void get_cred_namespaces(void *t) { add(1); } void switch_cred_namespaces(const struct cred *o, const struct cred *n) { add(ns_of(o->ns) * 8 + ns_of(n->ns)); } void key_fsuid_changed(struct cred *c) { add(c->fsuid); } void key_fsgid_changed(struct cred *c) { add(c->fsgid); }
void task_exec_state_set_dumpable(int v) { dumped++; add(v); } void proc_id_connector(void *t, int which) { told++; add(which); }
static void put(const struct cred *c) { if (!--((struct cred *)c)->usage) __put_cred((struct cred *)c); }
static void look(const struct cred *c) { add(c->uid); add(c->gid); add(c->suid); add(c->sgid); add(c->euid); add(c->egid); add(c->fsuid); add(c->fsgid); add(c->permitted); add(c->jit); for (int i = 0; i < 4; i++) add(c->key[i] ? (c->key[i] - keys[0]) / 224 : 99); add(ns_of(c->ns)); add(id_of(c->uc)); }
/* every hold there should be, from the credentials the tasks have */
static void check(int k)
{
	long u[IDS] = { 0 }, g[4] = { 0 }, key[8] = { 0 }, n[NS] = { 0 }, c[NS][IDS] = { { 0 } }, all = 0;
	for (int i = 0; i < 8; i++) if (CRED(i)) { long same = 0; int first = 1; for (int j = 0; j < 8; j++) if (CRED(j) == CRED(i)) { same += 2; if (j < i) first = 0; }
		struct cred *x = CRED(i); if (REAL(i) != x || x->usage != same) printf("turn %d: %ld holds of task %d's, not %ld\n", k, x->usage, i, same); if (!first) continue;
		all++; u[x->user - users]++; g[x->groups - groups]++; n[ns_of(x->ns)]++; c[ns_of(UC_NS(x->uc))][id_of(x->uc)]++; for (int j = 0; j < 4; j++) if (x->key[j]) key[(x->key[j] - keys[0]) / 224]++; }
	for (int i = 0; i < IDS; i++) if (users[i].n != 1000 + u[i]) printf("turn %d: user %d: %d, not %ld\n", k, i, users[i].n, 1000 + u[i]);
	for (int i = 0; i < 4; i++) if (groups[i].n != 1000 + g[i]) printf("turn %d: groups %d: %d, not %ld\n", k, i, groups[i].n, 1000 + g[i]);
	for (int i = 0; i < 8; i++) if (AT(keys[i], 0, int) != 1000 + key[i]) printf("turn %d: key %d: %d, not %ld\n", k, i, AT(keys[i], 0, int), 1000 + key[i]);
	for (int i = 1; i < NS; i++) if (NS_REF(i) != 1000 + n[i]) printf("turn %d: namespace %d: %d, not %ld\n", k, i, NS_REF(i), 1000 + n[i]);
	for (int i = 0; i < NS; i++) for (int j = 0; j < IDS; j++) if (UC_REF(i, j) != 1000 + c[i][j]) printf("turn %d: count %d %d: %d, not %ld\n", k, i, j, UC_REF(i, j), 1000 + c[i][j]);
	if (jar.live != all) printf("turn %d: %ld live, not %ld\n", k, jar.live, all);
}
static void change(struct cred *n)
{
	u32 *ids = &n->uid; for (int i = rnd() % 5; i--;) ids[rnd() % 8] = rnd() % IDS; if (rnd() & 1) n->permitted = rnd() & rnd(); n->effective &= n->permitted;
	if (rnd() % 3 == 0) { int g = rnd() % 4; groups[g].n++; n->groups->n--; n->groups = &groups[g]; }
	if (n->uid != (u32)(n->user - users)) { users[n->uid].n++; free_uid(n->user); n->user = &users[n->uid]; }
	for (int i = 0; i < 4; i++) if (rnd() % 4 == 0) { key_put(n->key[i]); int k = rnd() % 9; n->key[i] = k < 8 ? keys[k] : 0; if (k < 8) AT(keys[k], 0, int)++; }
}
int main(void)
{
	AT(init_user_ns, 256 + 96, ul) = 1; for (int i = 0; i < NS; i++) { NS_REF(i) = 1000; if (i) { AT(ns(i), 192, u8 *) = ns(i / 2); AT(ns(i), 204, u32) = i; AT(ns(i), 256 + 96, ul) = 1000 + i; } for (int j = 0; j < IDS; j++) { UC_REF(i, j) = 1000; UC_NS(uc[i][j]) = ns(i); UC_ID(uc[i][j]) = j; } }
	for (int i = 0; i < IDS; i++) users[i].n = 1000; for (int i = 0; i < 8; i++) AT(keys[i], 0, int) = 1000; for (int i = 0; i < 4; i++) { groups[i].n = 1000; groups[i].len = i > 2 ? 5 : i * 3; for (int j = 0; j < 8; j++) groups[i].gid[j] = j * 7 + i / 2; }
	for (int k = 0; k < 8; k++) { AT(task(k), 1976, ul) = k & 1; CRED(k) = REAL(k) = 0; }
	cred_init(); struct cred *a; do a = cred_alloc_blank(); while (!a); a->user = &users[0]; users[0].n++; a->ns = ns(0); a->uc = uc[0][0]; UC_REF(0, 0)++; a->groups = &groups[0]; groups[0].n++; a->permitted = -1; a->usage = 2; be(0); CRED(0) = REAL(0) = a; int commits = 0, copies = 0, shared = 0;
	for (int k = 0; k < 40000; k++) {
		int m = me(), o = rnd() % 8; struct cred *n;
		switch (rnd() % 12) {
		case 0: case 1: case 2: case 3: if (!(n = rnd() % 4 ? prepare_creds() : prepare_exec_creds())) break;
			if (n->usage != 1 || n->security != &prepared) printf("not prepared\n"); look(n); change(n); if (rnd() % 6 == 0) add(create_user_ns(n)); if (set_cred_ucounts(n) || rnd() % 5 == 0) { abort_creds(n); break; }
			AT(task(m), 2012, int) = 9; if (commit_creds(n) || CRED(m) != n || REAL(m) != n) printf("not committed\n"); add(AT(task(m), 2012, int)); commits++; break;
		case 4: case 5: { if (CRED(o)) break; CRED(o) = REAL(o) = CRED(m); ul f = (rnd() & 1) << 16 | (rnd() % 4 == 0) << 28; int r = copy_creds(task(o), f); add(r); if (r) { CRED(o) = REAL(o) = 0; break; } copies++; shared += CRED(o) == CRED(m); look(CRED(o)); break; }
		case 6: case 7: if (o != m && CRED(o)) { exit_creds(task(o)); if (CRED(o) || REAL(o)) printf("not gone\n"); } break;
		case 8: if (CRED(o)) { const struct cred *c = get_task_cred(task(o)); if (c != REAL(o)) printf("another's\n"); look(c); put(c); } break;
		case 9: if (CRED(o) && (n = prepare_kernel_cred(task(o)))) { look(n); if (n->key[0] || n->key[1] || n->key[2] || n->key[3]) printf("a key too many\n"); u32 inode[16] = { 0 }; inode[6] = rnd() % 5 - 1; inode[7] = rnd() % 5 - 1; add(set_create_files_as(n, inode)); add(set_security_override(n, rnd() % 9)); look(n); put(n); } break;
		case 10: if (CRED(o)) { int x = cred_fscmp(CRED(m), CRED(o)), y = cred_fscmp(CRED(o), CRED(m)); if (x != -y) printf("compared: %d and %d\n", x, y); add(x); } break;
		default: if (CRED(o)) be(o); else if ((n = cred_alloc_blank())) { n->ns = ns(0); abort_creds(n); } break;
		}
		if (k % 16 == 0) { settle(); check(k); }
	}
	for (int k = 0; k < 8; k++) if (CRED(k)) exit_creds(task(k)); settle(); check(-1);
	printf("%d committed, %d copied, %d of them shared, %ld prepared, %ld let go, %ld dumpable, %ld told\n", commits, copies, shared, prepared, given, dumped, told); said("credentials"); return 0;
}
