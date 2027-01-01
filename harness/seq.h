/* The sequences: calls on state each side keeps (included by harness.c). A case resets the state, then draws a run of calls; the results,
   the calls out and the state after every call go to the log, and the two sides' logs must be equal. Layouts are those the interfaces
   fix (printk_ringbuffer.h, moduleparam.h, asm/e820/types.h, the boot protocol's zero page), restated here by their fields. */
#define P(T, n) ((T)(side ? (void *)r_##n : (void *)c_##n))
#define V(n) (side ? &r_##n : &c_##n)             /* a variable of the side's */
#define E(n) extern void c_##n(void), r_##n(void);
static int side;
static u64 fnv(const void *p, size_t n) { const u8 *b = p; u64 h = 0xcbf29ce484222325UL; while (n--) h = (h ^ *b++) * 0x100000001b3UL; return h; }
static u8 pool[1 << 20];
static size_t pooln;
static void *take(size_t n)
{
	n = (n + 63) & -64UL;
	if (pooln + n > sizeof pool) { fprintf(stderr, "harness: the pool is spent\n"); exit(2); }
	return pool + (pooln += n) - n;
}

/* ---------------------------------------------------------------- kernel/printk/printk_ringbuffer.c */
E(prb_init) E(prb_reserve) E(prb_reserve_in_last) E(prb_commit) E(prb_final_commit) E(prb_record_text_space) E(prb_read_valid) E(prb_read_valid_info)
E(prb_first_seq) E(prb_first_valid_seq) E(prb_next_seq) E(prb_next_reserve_seq)
struct info { u64 seq, ts; unsigned short len; u8 facility, flags; u32 caller; char dev[64]; };
struct rec { struct info *info; char *text; u32 size; };
struct ent { void *rb; u64 irq, id; u32 space; };
static int h_other_panic;      /* the panicking CPU's state, as the ring buffer asks it */
int h_debug_non_panic_cpus, h_legacy_allow_panic_sync;
/* a walk that does not end (the C has them, in a ring no kernel makes) is a trap on both sides: this many questions in a case */
static int asked;
u8 h_panic_on_this_cpu(void) { if (++asked > 100000) h_panic(0); return h_other_panic; }
static void prb_seq(void)
{
	static struct { u64 rb[11]; u64 desc[32][3]; struct info infos[32]; char text[512] __attribute__((aligned(8))); } m;
	int bits = 3 + below(3), tbits = 5 + below(4), open = 0;   /* at least 8 records, 3 open at most: the last finalized one is never reused */
	struct { struct ent e; struct rec r; } o[3];
	struct info in;
	char got[96];
	u64 top = 0;
	memset(&m, 0x5a, sizeof m);
	h_other_panic = asked = 0;
	h_debug_non_panic_cpus = h_legacy_allow_panic_sync = 0;
	P(void (*)(void *, char *, u32, void *, u32, void *), prb_init)(m.rb, m.text, tbits, m.desc, bits, m.infos);
	for (int step = 10 + below(50); step; step--) {
		say("\n%d ", (int)fnv(&m, sizeof m));
		if (below(60) == 0) h_other_panic = 1;          /* from here on */
		int k = below(13);
		if (k < 6) {
			if (open == 3) k = 6;
			else {
				struct ent *e = &o[open].e;
				struct rec *r = &o[open].r;
				memset(e, 0, sizeof *e);
				*r = (struct rec){ 0, 0, below(12) ? below(1 + (1 << (tbits - 2 + below(3)))) : 0 };
				int last = k > 3;
				u32 room = below(40);
				int ok = last ? P(u8 (*)(void *, void *, void *, u32, u32), prb_reserve_in_last)(e, m.rb, r, below(2), below(4) ? 64 : below(64))
					      : P(u8 (*)(void *, void *, void *), prb_reserve)(e, m.rb, r);
				say("%s %d;", last ? "in_last" : "reserve", ok);
				if (!ok) { say("%p %p %u;", r->info, r->text, r->size); continue; }
				say("i%ld t%ld n%u id%lx s%u;", (long)(r->info - m.infos), r->text ? (long)(r->text - m.text) : -1L, r->size, e->id, e->space);
				u32 at = last ? r->info->len : 0;
				if (!last) r->info->ts = rnd(), r->info->facility = below(256), r->info->flags = below(256), r->info->caller = below(2);
				for (; r->text && at < r->size && (last || at < room); at++) r->text[at] = below(6) ? 'a' + below(26) : '\n';
				if (at > r->info->len || !last) r->info->len = at;
				say("space %u;", P(u32 (*)(void *), prb_record_text_space)(e));
				top = r->info->seq;
				open++;
				continue;
			}
		}
		if (k < 9) {
			if (!open) continue;
			int i = below(open), fin = below(2);
			if (fin) P(void (*)(void *), prb_final_commit)(&o[i].e); else P(void (*)(void *), prb_commit)(&o[i].e);
			say("%s %d;", fin ? "final" : "commit", i);
			o[i] = o[--open];
		} else if (k < 11) {
			struct rec r = { &in, got, below(8) ? below(96) : 0 };
			u64 q = below(6) ? below(top + 3) : 0;
			memset(&in, 0, sizeof in), memset(got, 0, sizeof got);
			if (!below(8)) r.info = 0;
			if (!below(8)) r.text = 0;
			int ok = P(u8 (*)(void *, u64, void *), prb_read_valid)(m.rb, q, &r);
			say("read %lu %d %lx %lx;", q, ok, fnv(&in, sizeof in), fnv(got, sizeof got));
		} else if (k == 11) {
			u32 lines = 77;
			u64 q = below(top + 3);
			memset(&in, 0, sizeof in);
			int ok = P(u8 (*)(void *, u64, void *, void *), prb_read_valid_info)(m.rb, q, &in, below(2) ? &lines : 0);
			say("info %lu %d %u %lx;", q, ok, lines, fnv(&in, sizeof in));
		} else
			say("seqs %lu %lu %lu %lu;", P(u64 (*)(void *), prb_first_seq)(m.rb), P(u64 (*)(void *), prb_first_valid_seq)(m.rb),
			    P(u64 (*)(void *), prb_next_seq)(m.rb), P(u64 (*)(void *), prb_next_reserve_seq)(m.rb));
	}
	if (below(8) == 0) {            /* the next record's descriptor spoiled, as a writer's stray store would: the reservation refuses it */
		struct ent e = { 0 };
		struct rec r = { 0, 0, 8 };
		m.desc[(m.rb[3] + 1) & ((1 << bits) - 1)][0] = rnd();
		say("spoiled %d;", P(u8 (*)(void *, void *, void *), prb_reserve)(&e, m.rb, &r));
	}
	say("\n%lx", fnv(&m, sizeof m));
}

/* ---------------------------------------------------------------- kernel/params.c */
struct kp { const char *name; void *mod; const struct ops *ops; unsigned short perm; signed char level; u8 flags; void *arg; };
struct ops { u32 flags; int (*set)(const char *, const struct kp *); int (*get)(char *, const struct kp *); void (*free)(void *); };
struct kstring { u32 max; char *s; };
struct karray { u32 max, size; u32 *num; const struct ops *ops; void *elem; };
#define OPS(X) X(param_ops_byte, 1) X(param_ops_short, 2) X(param_ops_ushort, 2) X(param_ops_int, 4) X(param_ops_uint, 4) X(param_ops_long, 8) X(param_ops_ulong, 8) \
	X(param_ops_ullong, 8) X(param_ops_hexint, 4) X(param_ops_charp, 8) X(param_ops_bool, 1) X(param_ops_bool_enable_only, 1) X(param_ops_invbool, 1) X(param_ops_bint, 4) \
	X(param_ops_string, 0) X(param_array_ops, 0)
#define X(n, s) extern const struct ops c_##n, r_##n;
OPS(X)
#undef X
static const struct { const struct ops *of[2]; int size; const char *name; } ops[] = {
#define X(n, s) { { &c_##n, &r_##n }, s, #n },
	OPS(X)
#undef X
};
E(parse_args) E(param_free_charp) E(parameq) E(parameqn) E(param_set_uint_minmax)
u32 h___preempt_count[16];
u64 h_native_save_fl(void) { return 0x202; }     /* the C's pushf reads the same: interrupts on */
void h_preempt_schedule_thunk(void) { say("resched;"); }
void h_add_taint(u32 f, int ok) { say("taint %u %d;", f, ok); }
static int slab;
u8 h_slab_is_available(void) { return slab; }
int h_sprintf(char *b, const char *f, ...) { va_list ap; va_start(ap, f); int r = print(b, 1 << 20, f, ap); va_end(ap); return r; }
int h_scnprintf(char *b, size_t n, const char *f, ...) { va_list ap; va_start(ap, f); int r = print(b, n, f, ap); va_end(ap); return !n ? 0 : r >= (int)n ? (int)n - 1 : r; }
static int unknown(char *p, char *v, const char *doing, void *arg) { say("unknown %s %s %s %d;", p, v ? v : "-", doing, arg == pool); return below(3) ? 0 : below(2) ? -2 : -22; }
static const char *value(void)
{
	switch (below(7)) {
	case 0: return (const char *[]){ "y", "N", "1", "0", "on", "off", "" }[below(7)];
	case 1: return options();
	case 2: return str();
	case 3: if (below(30) == 0) { static char l[1100]; memset(l, 'x', sizeof l - 1); return l; }  /* fall through */
	default: return number(0);
	}
}
static void params_seq(void)
{
	static const char *const names[] = { "a", "ab", "a-b", "a_b", "abc", "m.a", "m.a-b", "ab-_", "b", "x", "\xe9-a", "\xe9_a" };
	enum { N = 8 };
	/* the table ends at its page's end, and what stands before it is no parameter: a step past either is seen */
	struct kp *k = memset(page(0), 0xa5, PG);
	k = (struct kp *)(page(0) + PG) - N;
	struct kstring ks[N];
	struct karray ka[N];
	u32 num[N] = { 0 };
	int of[N];
	static char room[16384], args[4096], *get = room + 4096;
	u8 *store = take(N * 64);
	memset(store, 0, N * 64);
	slab = below(4) != 0;
	h___preempt_count[0] = 0x80000001;
	for (int i = 0; i < N; i++) {
		of[i] = below(6) ? below(16) : 15;
		k[i] = (struct kp){ names[below(12)], 0, ops[of[i]].of[side], 0644, (signed char)below(3) - 1, below(6) ? 0 : 1 + below(3), store + i * 64 };
		if (of[i] == 14) ks[i] = (struct kstring){ below(20), (char *)store + i * 64 }, k[i].arg = &ks[i];
		if (of[i] == 15) {
			int e = below(3) ? below(14) : 9;       /* strings often: their array frees */
			ka[i] = (struct karray){ 1 + below(6), ops[e].size, below(3) ? &num[i] : 0, ops[e].of[side], store + i * 64 };
			num[i] = 1 + below(ka[i].max);
			if (!ka[i].num) ka[i].max = 1 + below(3);
			k[i].arg = &ka[i];
		}
	}
	for (int step = 4 + below(12); step; step--) {
		int i = below(N), r;
		const char *v = 0;
		switch (below(6)) {
		case 0:
			say("eq %d %d;", P(u8 (*)(const char *, const char *), parameq)(names[i], names[below(12)]) & 1,
			    P(u8 (*)(const char *, const char *, u64), parameqn)(names[i], names[below(12)], below(5)) & 1);
			continue;
		case 1: {
			u32 to = 7;                     /* a place of its own: a string's would lose the string */
			struct kp q = { "minmax", 0, 0, 0, 0, 0, &to };
			u32 lo = below(100);
			v = number(0);
			u32 hi = lo + below(1000);
			char edge[16];
			if (below(2)) sprintf(edge, "%u", (below(2) ? lo : hi) + (int)below(3) - 1), v = edge;      /* at a bound, or beside it */
			r = P(int (*)(const char *, const struct kp *, u32, u32), param_set_uint_minmax)(below(20) ? v : 0, &q, lo, hi);
			say("minmax %s %d %u;", v, r, to);
			continue;
		}
		case 2: case 3: {
			char *w = args;
			for (int n = 1 + below(5); n; n--) {
				const char *q = below(5) ? "" : "\"";
				w += sprintf(w, "%s", below(12) ? names[below(12)] : "--");
				if (below(6)) w += sprintf(w, "=%s%s%s", q, value(), q);
				w += sprintf(w, "%s", (const char *[]){ " ", "  ", "\t", " \n" }[below(4)]);
			}
			char *t = take(strlen(args) + 1);
			strcpy(t, args);
			int lo = (int)below(3) - 1;
			char *e = P(char *(*)(const char *, char *, const void *, u32, short, short, void *, void *), parse_args)
				("doing", t, k, N, lo, lo + below(3), pool, below(4) ? unknown : 0);
			say("parse %ld;", !e || (u64)e >= -4095UL ? (long)e : e - t);
			break;
		}
		default: {
			v = value();
			char *t = take(strlen(v) + 1);
			strcpy(t, v);
			r = k[i].ops->set(t, &k[i]);
			say("set %s %d;", ops[of[i]].name, r);
			break;
		}
		}
		for (i = 0; i < N; i++) {
			memset(room, 0xa5, 4096 + 4096);
			r = k[i].ops->get(get, &k[i]);
			say("%d %d %lx %u;", i, r, fnv(room, 4096 + (r > 0 ? r : 0) + 64), of[i] == 15 && ka[i].num ? num[i] : 0);
		}
	}
	for (int i = 0; i < N; i++) if (k[i].ops->free) k[i].ops->free(k[i].arg);
	say("rest;");
	/* the unit lists its allocations beyond a case: each string's place freed, an array's past its count too */
	for (int i = 0; i < N; i++) for (int j = 0; j < 8; j++)
		if (of[i] == 9 || (of[i] == 15 && ka[i].ops == ops[9].of[side])) P(void (*)(void *), param_free_charp)(store + i * 64 + j * 8);
}

/* ---------------------------------------------------------------- arch/x86/kernel/e820.c */
struct table { u32 n; struct { u64 addr, size; u32 type; } __attribute__((packed)) e[131]; };
struct res { u64 start, end; const char *name; u64 flags, desc; void *parent, *sibling, *child; };
struct early { const char *name; int (*f)(char *); int early; };
extern struct table *c_e820_table, *r_e820_table, *c_e820_table_kexec, *r_e820_table_kexec, *c_e820_table_firmware, *r_e820_table_firmware;
extern u64 c_pci_mem_start, r_pci_mem_start;
extern struct early __start_c_setup[], __stop_c_setup[], __start_r_setup[], __stop_r_setup[];
E(e820__range_add) E(e820__range_update) E(e820__range_update_table) E(e820__range_remove) E(e820__update_table) E(e820__update_table_print) E(e820__mapped_any)
E(e820__mapped_raw_any) E(e820__mapped_all) E(e820__get_entry_type) E(e820__end_of_ram_pfn) E(e820__end_of_low_ram_pfn) E(e820__memblock_alloc_reserved)
E(e820__memblock_setup) E(e820__finish_early_params) E(e820__reserve_resources) E(e820__reserve_resources_late) E(e820__setup_pci_gap) E(e820__memory_setup)
E(e820__memory_setup_default) E(e820__memory_setup_extended) E(e820__reallocate_tables) E(e820__register_nosave_regions)
u64 h_max_pfn;
u8 h_boot_params[4096], h_boot_cpu_data[4096] __attribute__((aligned(64)));
void *h_x86_init[512];
struct res h_iomem_resource, h_soft_reserve_resource;
static const char *root(const void *r) { return r == &h_iomem_resource ? "iomem" : r == &h_soft_reserve_resource ? "soft" : "?"; }
static void inserted(const char *w, const void *r, struct res *n)
{
	say("%s %s %lx-%lx %s %lx %lx;", w, root(r), n->start, n->end, n->name, n->flags, n->desc);
	if (below(2)) n->parent = (void *)r;
}
int h_insert_resource(void *r, struct res *n) { inserted("insert", r, n); return 0; }
void h_insert_resource_expand_to_fit(void *r, struct res *n) { inserted("expand", r, n); }
void h_reserve_region_with_split(void *r, u64 a, u64 b, const char *n) { say("split %s %lx-%lx %s;", root(r), a, b, n); }
void *h___memblock_alloc_or_panic(u64 n, u64 al, const char *f) { say("alloc %lx %lx %s;", n, al, f); return memset(take(n + 1), 0, n); }
int h___memblock_reserve(u64 a, u64 n, int nid, u32 fl) { say("mreserve %lx %lx %d %x;", a, n, nid, fl); return 0; }
int h_memblock_add(u64 a, u64 n) { say("madd %lx %lx;", a, n); return 0; }
void h_memblock_allow_resize(void) { say("mresize;"); }
void h_memblock_dump_all(void) { say("mdump;"); }
int h_memblock_mark_kho_scratch(u64 a, u64 n) { say("mscratch %lx %lx;", a, n); return 0; }
u64 h_memblock_phys_alloc_range(u64 n, u64 al, u64 a, u64 b) { say("mphys %lx %lx %lx %lx;", n, al, a, b); return below(4) ? below(300) << 12 : 0; }
void h_memblock_set_current_limit(u64 a) { say("mlimit %lx;", a); }
void h_memblock_trim_memory(u64 a) { say("mtrim %lx;", a); }
void *h_kmemdup_noprof(const void *s, u64 n, u32 g) { say("dup %lx %x;", n, g); return below(40) ? h_memcpy(take(n), s, n) : 0; }
static u64 place(void) { return below(10) == 0 ? below(24) << 20 : below(12) ? (below(60) << 12) + (below(4) ? 0 : below(4096)) : below(2) ? 0xfff00000 + (below(4096) << 12) : -(below(1 << 20) << (below(2) * 12)); }
static u64 span(void) { return below(12) ? (below(20) << 12) + (below(4) ? 0 : below(4096)) : below(2) ? below(1UL << 40) : -below(1 << 20); }
static u32 type(void) { return below(3) ? 1 + below(3) : (u32[]){ 1, 4, 5, 7, 12, 0xefffffff, 0, 9 }[below(8)]; }
static int listed(u8 *p, int n) { for (int i = 0; i < n; i++, p += 20) { u64 a = place(), s = span(); u32 t = type(); memcpy(p, &a, 8), memcpy(p + 8, &s, 8), memcpy(p + 16, &t, 4); } return n; }
void *h_early_memremap(u64 a, u64 n)
{
	u8 *p = memset(take(4096), 0, 4096);
	say("map %lx %lx;", a, n);
	u32 len = 20 * listed(p + 16, below(12));
	memcpy(p + 12, &len, 4);
	return p;
}
void h_early_memunmap(void *p, u64 n) { say("unmap %lx;", n); }
static void e820_seq(void)
{
	static struct table *at0[2][3];
	struct table **now[3] = { V(e820_table), V(e820_table_kexec), V(e820_table_firmware) };
	for (int i = 0; i < 3; i++) {
		if (!at0[side][i]) at0[side][i] = *now[i];
		memset(*now[i] = at0[side][i], 0, sizeof(struct table));
	}
	h_max_pfn = below(1 << 20);
	*V(pci_mem_start) = 0;
	for (size_t i = 0; i < sizeof h_boot_cpu_data; i++) h_boot_cpu_data[i] = rnd() >> 24;
	for (int step = 3 + below(20); step; step--) {
		int k = below(26);
		say("\n%d ", k);
		switch (k) {
		case 0: case 1: case 2: case 3: case 4: case 5: {
			int n = below(40) ? 1 + below(4) : 130;
			while (n--) { u64 a = place(), s = span(); P(void (*)(u64, u64, u32), e820__range_add)(a, s, type()); }
			break;
		}
		case 6: case 7: case 8: case 9: {
			u64 a = place(), s = span();
			u32 o = type(), t = type();
			if (o == t && below(30)) t = o + 1;
			say("%lx;", k < 8 ? P(u64 (*)(u64, u64, u32, u32), e820__range_update)(a, s, o, t)
					  : P(u64 (*)(void *, u64, u64, u32, u32), e820__range_update_table)(*now[below(3)], a, s, o, t));
			break;
		}
		case 10: case 11: { u64 a = place(), s = span(); P(void (*)(u64, u64, u32), e820__range_remove)(a, s, below(4) ? type() : 0); break; }
		case 12: case 13: say("%d;", P(int (*)(void *), e820__update_table)(*now[below(6) ? 0 : 1])); break;
		case 14: P(fn, e820__update_table_print)(0, 0, 0, 0, 0, 0, 0, 0); break;
		case 15: case 16: {
			u64 a = place(), b = a + span();
			u32 t = below(5) ? type() : 0;
			say("%d %d %d %d;", P(u8 (*)(u64, u64, u32), e820__mapped_any)(a, b, t), P(u8 (*)(u64, u64, u32), e820__mapped_raw_any)(a, b, t),
			    P(u8 (*)(u64, u64, u32), e820__mapped_all)(a, b, t), P(int (*)(u64, u64), e820__get_entry_type)(a, b));
			break;
		}
		case 17: say("%lx %lx;", P(u64 (*)(void), e820__end_of_ram_pfn)(), P(u64 (*)(void), e820__end_of_low_ram_pfn)()); break;
		case 18: { u64 n = 1 + below(1 << 16); say("%lx;", P(u64 (*)(u64, u64), e820__memblock_alloc_reserved)(n, 4096)); break; }
		case 19: P(void (*)(void), e820__memblock_setup)(); break;
		case 20:                /* never of an empty table: the C reads its last entry through a pointer it has not set */
			if (!(*now[0])->n) continue;
			P(void (*)(void), e820__setup_pci_gap)(); say("%lx;", *V(pci_mem_start)); break;
		case 21:
			memset(h_boot_params, 0, sizeof h_boot_params);
			h_boot_params[0x1e8] = listed(h_boot_params + 0x2d0, below(3) ? below(20) : below(2));
			*(unsigned short *)(h_boot_params + 2) = below(65536);
			*(u32 *)(h_boot_params + 0x1e0) = below(1 << 17);
			h_x86_init[2] = P(void *, e820__memory_setup_default);
			if (below(3)) P(void (*)(void), e820__memory_setup)(); else say("%s;", P(char *(*)(void), e820__memory_setup_default)());
			break;
		case 22: { u64 a = below(1 << 30); P(void (*)(u64, u32), e820__memory_setup_extended)(a, 4096); break; }
		case 23: if (step > 2) continue; P(void (*)(void), e820__reallocate_tables)(); step = 1; break;   /* no room is left in them: the last step */
		case 24: { u64 a = below(1 << 20); P(void (*)(u64), e820__register_nosave_regions)(a); break; }
		default: {                              /* the early options, by their table's names */
			static const char *const mem[] = { "nopentium", "64K", "1M", "0", "", "x", "0x20000", "8K@4K" };
			static const char unit[] = "@#$!%&";
			struct early *p = side ? __start_r_setup : __start_c_setup, *e = side ? __stop_r_setup : __stop_c_setup;
			int map = below(4) != 0;
			char *t = take(256), *w = t;
			*w = 0;
			if (!map) strcpy(t, mem[below(8)]);
			else for (int n = 1 + below(3); n; n--) {
				if (below(8) == 0) w += sprintf(w, "%s", below(2) ? "exactmap" : "exact");
				else w += sprintf(w, "%luK%c0x%lx", below(64), unit[below(6)], below(60) << 12);
				if (below(4) == 0) w += sprintf(w, "-%lu+%lu", below(6), below(6));
				if (n > 1) *w++ = ',', *w = 0;
			}
			for (; p < e; p++) if (!strcmp(p->name, map ? "memmap" : "mem")) say("%s=%s", p->name, t), say(" %d %d;", p->f(below(20) ? t : 0), p->early);
			if (below(3) == 0) P(void (*)(void), e820__finish_early_params)();
			break;
		}
		}
		for (int i = 0; i < 3; i++) say("%u:%lx;", (*now[i])->n, fnv(*now[i], 4 + 20 * (*now[i])->n));
	}
	if (below(3) == 0) {
		P(void (*)(void), e820__reserve_resources)();
		P(void (*)(void), e820__reserve_resources_late)();
	}
}

/* ---------------------------------------------------------------- arch/x86/boot/startup/gdt_idt.c: a handler's gate, which no boot here asks for */
E(startup_64_load_idt)
u8 h_gdt_page[4096] __attribute__((aligned(4096)));
static void idt_seq(void)
{
	for (int n = 1 + below(4); n; n--) { u64 h = below(4) ? rnd() >> (below(2) ? 0 : 33) : 0; P(void (*)(u64), startup_64_load_idt)(h); say(";"); }
}

/* ---------------------------------------------------------------- lib/vsprintf.c: what it calls of the units not here, then its formats */
E(hash_pointers_finalize) E(ptr_to_hashval) E(num_to_str) E(scnprintf) E(snprintf) E(sprintf) E(vscnprintf) E(vsprintf) E(sscanf) E(simple_strtoull) E(simple_strtoul)
E(simple_strtoll) E(simple_strtol)
extern int c_kptr_restrict, r_kptr_restrict, __start_c_initcall4[], __stop_c_initcall4[], __start_r_initcall4[], __stop_r_initcall4[];
const struct { u64 mask; const char *name; } h_pageflag_names[] = { { 1, "locked" }, { 4, "referenced" }, { 1 << 9, "a" }, { 0, 0 } },
	h_vmaflag_names[] = { { 1, "read" }, { 2, "write" }, { 0, 0 } }, h_gfpflag_names[] = { { 0xcc0, "GFP_KERNEL" }, { 0x40, "__GFP_IO" }, { 0x80, "__GFP_FS" }, { 0, 0 } };
void h_get_random_bytes(void *p, size_t n) { for (size_t i = 0; i < n; i++) ((u8 *)p)[i] = 7 * i + 3; }
struct notifier { int (*f)(struct notifier *, u64, void *); };
void h_execute_with_initialized_rng(struct notifier *n) { n->f(n, 0, 0); }
/* a firmware node: its depth, counted from the root's 0 */
static const u8 nodes[5];
static int depth(const void *n) { return (const u8 *)n - nodes; }
u32 h_fwnode_count_parents(const void *n) { return depth(n); }
void *h_fwnode_get_nth_parent(void *n, u32 d) { return (u8 *)n - d; }
const char *h_fwnode_get_name(const void *n) { return (const char *[]){ "", "soc", "bus@1", "uart", "x" }[depth(n)]; }
const char *h_fwnode_get_name_prefix(const void *n) { return depth(n) > 1 ? "/" : ""; }
/* structures whose layout is not restated: every word of a node is the next one's address, which reads as a name of four letters too */
#define NODES 0x42410000UL
static void *node(int i) { return (void *)(NODES + 0x4142 + 0x404 * i); }
u64 h_const_current_task;
static void nodes_made(void)
{
	static int made;
	if (made) return;
	made = 1;
	if (mmap((void *)NODES, 0x10000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { perror("mmap"); exit(2); }
	for (int i = 0; i < 6; i++) for (int j = 0; j < 128; j++) ((void **)node(i))[j] = node(i < 5 ? i + 1 : 5);
	h_const_current_task = (u64)node(5);
}
typedef int (*printer)(char *, size_t, const char *, ...);
struct vaf { const char *f; va_list *v; };
static int within(printer f, char *b, size_t n, const char *outer, const char *inner, ...)
{
	va_list ap;
	va_start(ap, inner);
	struct vaf v = { inner, &ap };
	int r = f(b, n, outer, &v, 5);
	va_end(ap);
	return r;
}
static int by_list(int which, char *b, size_t n, const char *f, ...)
{
	va_list ap;
	va_start(ap, f);
	int r = which ? P(int (*)(char *, size_t, const char *, va_list), vscnprintf)(b, n, f, ap) : P(int (*)(char *, const char *, va_list), vsprintf)(b, f, ap);
	va_end(ap);
	return r;
}
/* a pointer's format, by its letters, and what it is to point at */
static char *pointed(char *w, u64 *a, int *n)
{
	static const struct { const char *f; int kind; } t[] = {
		{ "p", 0 }, { "px", 0 }, { "pK", 0 }, { "pS", 0 }, { "ps", 0 }, { "pB", 0 }, { "pSR", 0 }, { "pBb", 0 }, { "pe", 0 }, { "pA", 0 }, { "pf", 0 }, { "pO", 0 }, { "pOF", 0 }, { "pOFn", 0 }, { "pC", 0 },
		{ "pCn", 0 }, { "pq", 0 }, { "ph", 1 }, { "phC", 1 }, { "phD", 1 }, { "phN", 1 }, { "phx", 1 }, { "pb", 2 }, { "pbl", 2 }, { "pM", 3 }, { "pMR", 3 }, { "pMF", 3 }, { "pm", 3 }, { "pmR", 3 },
		{ "pI4", 3 }, { "pI4h", 3 }, { "pI4l", 3 }, { "pI4n", 3 }, { "pI4b", 3 }, { "pi4", 3 }, { "pI6", 3 }, { "pi6", 3 }, { "pI6c", 4 }, { "pI6h", 3 }, { "pI5", 3 }, { "pi4l", 3 },
		{ "pIS", 5 }, { "pIS" "p", 5 }, { "pISc", 5 }, { "pIScp", 5 }, { "pIS" "pf", 5 }, { "pIS" "pfs", 5 }, { "pIScpfs", 5 }, { "pISh", 5 }, { "pIS" "pl", 5 }, { "pIS" "pn", 5 }, { "piS", 5 }, { "piSp", 5 }, { "pIS" "pb", 5 },
		{ "pE", 6 }, { "pEa", 6 }, { "pEc", 6 }, { "pEh", 6 }, { "pEn", 6 }, { "pEo", 6 }, { "pEp", 6 }, { "pEs", 6 }, { "pEhp", 6 }, { "pEsn", 6 }, { "pEz", 6 },
		{ "pUb", 3 }, { "pUB", 3 }, { "pUl", 3 }, { "pUL", 3 }, { "pU", 3 }, { "pUx", 3 }, { "pNF", 3 }, { "pNx", 3 }, { "p4cc", 7 }, { "p4cn", 7 }, { "p4ch", 7 }, { "p4cl", 7 }, { "p4cb", 7 }, { "p4c", 7 }, { "p4x", 7 },
		{ "p4chR", 7 }, { "pad", 3 }, { "pap", 3 }, { "pa", 3 }, { "pax", 3 }, { "ptR", 8 }, { "ptRd", 8 }, { "ptRt", 8 }, { "ptRr", 8 }, { "ptRdr", 8 }, { "ptRtr", 8 }, { "ptRs", 8 }, { "ptRrs", 8 }, { "ptx", 8 },
		{ "ptT", 9 }, { "ptTd", 9 }, { "ptTt", 9 }, { "ptTs", 9 }, { "ptS", 9 }, { "ptSd", 9 }, { "ptSp", 9 }, { "ptSs", 9 }, { "pGp", 10 }, { "pGv", 10 }, { "pGg", 10 }, { "pGx", 10 },
		{ "pfw", 11 }, { "pfwP", 11 }, { "pfwf", 11 }, { "pd", 12 }, { "pd2", 12 }, { "pd3", 12 }, { "pd4", 12 }, { "pD", 12 }, { "pD2", 12 }, { "pD4", 12 }, { "pr", 13 }, { "pR", 13 }, { "pr", 13 }, { "pR", 13 },
		{ "pra", 13 }, { "pus", 6 }, { "pks", 6 }, { "pu", 6 }, { "pk", 6 } };
	int i = below(sizeof t / sizeof *t), size = 128, stars = 0;
	u8 *p = buf(size);
	char *f = w;
	w = stpcpy(w, "%");
	if (below(5) == 0) w = stpcpy(w, below(2) ? "-" : below(2) ? "#" : "0");
	if (t[i].kind == 1 || t[i].kind == 2 || t[i].kind == 6 ? below(8) : below(8) == 0) *w++ = '*', a[(*n)++] = t[i].kind == 2 ? below(130) : below(12) ? below(70) : -(u64)below(9), stars = 1;
	else if (below(5) == 0) w += sprintf(w, "%lu", below(40));
	if (below(8) == 0) w += sprintf(w, ".%lu", below(12));
	/* a socket's address takes neither: its port's digits get them too, and the C then writes past its array */
	if (t[i].kind == 5) *n -= stars, w = stpcpy(f, "%");
	w = stpcpy(w, t[i].f);
	switch (t[i].kind) {
	case 0: p = below(3) ? p : (u8 *)(rnd() >> below(64)); if (!strcmp(t[i].f, "pe") && below(3)) p = (u8 *)-(1 + below(4096)); break;
	case 1: break;
	case 2: { u64 **q = (u64 **)buf(8); if (below(3) == 0) memset(p, below(2) ? 255 : 0, size); *q = (u64 *)p; p = (u8 *)q; break; }
	case 3: break;
	case 4: memset(p, 0, 16); for (int j = below(9); j; j--) p[below(16)] = rnd() >> 24; if (below(3) == 0) memset(p, 0, 10), memset(p + 10, 255, 2); if (below(4) == 0) p[9] = 0x5e, p[8] = 0, p[10] = 0xfe, p[11] = 0, p[8] = 2 * below(2); break;
	case 5: if (below(3) == 0) memset(p + 8, 0, 16), p[23] = below(3); *(unsigned short *)p = below(12) ? below(2) ? 2 : 10 : below(20); if (below(2)) memset(p + 4, 0, 4); if (below(3) == 0) memset(p + 24, 0, 4); break;
	case 6: { char *s = str(); if (below(2)) strcpy((char *)p, s); if (!stars) p[60] = 0; break; }
	case 7: for (int j = 0; j < 4; j++) if (below(4)) p[j] = " AbY2~\x7f\x1f"[below(8)]; if (below(3)) p[3] &= 0x7f; break;
	case 8: for (int j = 0; j < 9; j++) ((int *)p)[j] = below(6) ? (int)below(j == 5 ? 300 : 70) : (int)rnd(); break;
	case 9: ((u64 *)p)[0] = below(6) ? below(1UL << 34) : below(2) ? -below(1UL << 34) : rnd(); ((u64 *)p)[1] = below(1000000000); break;
	case 10: if (below(2)) ((u64 *)p)[0] &= 0xfff; break;
	case 11: p = (u8 *)nodes + below(5); break;
	case 12: p = node(below(6)); break;
	case 13: {
		static const u64 fl[] = { 0x100, 0x200, 0x300, 0x400, 0x800, 0x1000, 0, 0x2000, 0x1200 };
		u64 *q = (u64 *)p;
		q[0] = below(8) ? below(1 << 20) : 0, q[1] = below(5) ? q[0] + below(1 << 20) : q[0];
		q[2] = below(3) ? (u64)text("dev") : 0, q[3] = fl[below(9)] | (below(3) ? 0 : 0x20000000) | (below(3) ? 0 : 0x10000000) | (below(3) ? 0 : 0x100000) | (below(4) ? 0 : 0x2000) | (below(4) ? 0 : 0x80000000) | (below(3) ? 0 : below(256));
		break;
	}
	}
	if (below(16) == 0) p = (u8 *)(u64[]){ 0, 8, 4095, -12UL, -4095UL, -4096UL, -517UL }[below(7)];
	a[(*n)++] = (u64)p;
	return w;
}
static char *printed(char *w, u64 *a, int *n)
{
	*w++ = '%';
	for (int i = below(3); i; i--) *w++ = "-+ #0"[below(5)];
	if (below(12) == 0) *w++ = '*', a[(*n)++] = (int)below(60) - 20; else if (below(2)) w += sprintf(w, "%lu", below(30));
	if (below(3) == 0) { *w++ = '.'; if (below(6) == 0) *w++ = '*', a[(*n)++] = (int)below(40) - 5; else if (below(4)) w += sprintf(w, "%lu", below(30)); }
	int c = below(12);
	if (c < 7) w = stpcpy(w, (const char *[]){ "", "", "h", "hh", "l", "ll", "L", "z", "t" }[below(9)]);
	*w++ = "dixXoudcss%n"[c];
	if (c == 11 && below(3)) w[-1] = "yq!"[below(3)];
	if (c == 8 || c == 9) a[(*n)++] = below(12) ? (u64)text(str()) : (u64[]){ 0, 100, 4095, 4096 * 0, -14UL }[below(5)];
	else if (c != 10) a[(*n)++] = below(3) ? rnd() >> below(64) : below(2) ? -(rnd() >> below(64)) : below(2) ? 0 : 1UL << below(64);
	return w;
}
static void vsprintf_seq(void)
{
	char f[256], *w;
	u64 a[12];
	int n, r;
	nodes_made();
	h___preempt_count[0] = below(3) ? 0x80000000 : 0x80010000 >> 8 * below(2);
	*V(kptr_restrict) = below(4);
	struct early *e = side ? __start_r_setup : __start_c_setup, *end = side ? __stop_r_setup : __stop_c_setup;
	static const char *const early[] = { "hash_pointers", "no_hash_pointers", "debug_boot_weak_hash" }, *const mode[] = { "auto", "never", "always", "", "alwaysx" };
	for (int i = 0; i < 3; i++) for (struct early *p = e; p < end; p++) if (!strcmp(p->name, early[i]) && (i ? below(8) == 0 : 1)) say("early %d;", p->f(below(12) ? (char *)mode[below(5)] : 0));
	if (below(3)) P(void (*)(u8), hash_pointers_finalize)(below(2));
	/* the key of the pointers' hash, once and for all the cases after: the first cases print without one */
	int *call = side ? __start_r_initcall4 : __start_c_initcall4;
	if (below(40) == 0) say("initcall %d;", ((int (*)(void))((u8 *)call + *call))());
	for (int step = 1 + below(6); step; step--) {
		used = 0;
		n = 0;
		memset(a, 0, sizeof a);
		size_t size = below(3) ? 200 : below(12) ? below(60) : 0;
		char *b = (char *)buf(300);
		*(w = f) = 0;
		for (int i = 1 + below(3); i; i--) {
			if (below(3) == 0) w = stpcpy(w, (const char *[]){ "x", " a ", "%%", "\n", "id=" }[below(5)]);
			if (n > 5) break;
			w = below(2) ? pointed(w, a, &n) : printed(w, a, &n);
			if (below(2)) *w++ = " ,;"[below(3)];
		}
		if (below(20) == 0) *w++ = '%';
		*w = 0;
		w = text(f);
		if (below(60) == 0) size = 0x80000000UL + below(5);
		switch (below(8)) {
		case 0: r = P(printer, scnprintf)(b, size, w, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); break;
		case 1: r = by_list(1, b, size, w, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); break;
		case 2: r = within(P(printer, snprintf), b, size, below(2) ? "[%pV]%d" : "%6pV %x", w, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); break;
		case 3: if (strlen(w) < 12) { r = by_list(0, b, 0, w, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); break; }  /* fall through */
		default: r = P(printer, snprintf)(b, size, w, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); break;
		}
		say("%s %d %lx;", w, r, fnv(b, 300));
		switch (below(4)) {
		case 0: { char *q = 0, *s = text(number(0)); u32 base = (u32[]){ 0, 10, 16, 8, 2 }[below(5)]; u64 v = below(4);
			void *g[] = { P(void *, simple_strtoull), P(void *, simple_strtoul), P(void *, simple_strtoll), P(void *, simple_strtol) };
			v = ((u64 (*)(const char *, char **, u32))g[v])(s, below(4) ? &q : 0, base); say("strto %lx %ld;", v, q ? q - s : -1L); break; }
		case 1: r = P(int (*)(char *, int, u64, u32), num_to_str)(b, below(24), rnd() >> below(64), below(3) ? 0 : below(24)); say("num %d %lx;", r, fnv(b, 300)); break;
		case 2: { u64 h = 0; r = P(int (*)(const void *, u64 *), ptr_to_hashval)(b, &h); say("hash %d %lx;", r, h); break; }
		default: {                      /* sscanf: a format, and a text it may match */
			char in[1400], *q = in;
			u8 *to[6];
			w = f;
			for (int i = 0; i < 6; i++) memset(to[i] = take(64), 0x5a, 64);
			for (int i = 1 + below(5); i; i--) {
				int c = below(14), wide = below(3) == 0;
				if (below(6) == 0) *w++ = ' ';
				if (below(8) == 0) { int c = below(2) ? 0xa0 : 0xe9; *w++ = c; if (below(8)) *q++ = c; }       /* latin1's space, and a letter */
				if (below(6) == 0) { *w++ = ':'; if (below(8)) *q++ = ':'; }
				*w++ = '%';
				if (below(8) == 0) *w++ = '*';
				if (c < 2) {                            /* a width that ends inside a number's prefix, or just after */
					w += sprintf(w, "%lu%c", 1 + below(3), "ixX"[below(3)]), q = stpcpy(q, below(2) ? "0x1f " : "0X9 ");
					continue;
				}
				if (c == 10 && below(4) == 0) {         /* a conversion passed over up to latin1's space */
					w = stpcpy(w, "*d\xa0x%c"), q = stpcpy(q, below(2) ? "17 xb" : "17\xa0 xb");
					continue;
				}
				if (c == 9 && below(6) == 0) {          /* a width past a signed byte's */
					int n = 100 + below(60);
					w += sprintf(w, "%lu%s", 126 + below(100), (const char *[]){ "[abc]", "[^,:]", "c" }[below(3)]);
					memset(q, 'b', n), q += n;
					continue;
				}
				if (wide || c == 9) w += sprintf(w, "%lu", below(12) + (c == 9));
				if (c < 8) w = stpcpy(w, (const char *[]){ "", "", "h", "hh", "l", "ll", "L", "z" }[below(8)]);
				if (c == 9) w = stpcpy(w, (const char *[]){ "[abc]", "[^,:]", "[^]x]", "[]", "[a-c]", "[0123456789" }[below(6)]);
				else *w++ = "duixXodisScn%q"[c];
				if (below(4) == 0) *q++ = ' ';
				q = stpcpy(q, below(2) ? number(0) : below(2) ? (const char *[]){ "abc", "ab,c", "%", "cab x", "0x", "-0x1f", "" }[below(7)] : str());
				if (q > in + 300 || w > f + 200) break;
			}
			*w = *q = 0;
			w = text(f), q = text(in);
			r = P(printer, sscanf)(q, (size_t)w, (char *)to[0], to[1], to[2], to[3], to[4], to[5]);
			say("scan %s|%s %d %lx;", q, w, r, fnv(to[0], 6 * 64));
		}
		}
	}
	*V(kptr_restrict) = 0;
}

static const struct { const char *unit; void (*f)(void); } seqs[] = { { "vsprintf", vsprintf_seq }, { "gdt_idt", idt_seq }, { "printk_ringbuffer", prb_seq }, { "params", params_seq }, { "e820", e820_seq } };
/* the cases of every sequence; the number of sequences that differ */
static int sequences(u64 seed, u64 cases, const char *only)
{
	static char outc[sizeof out];
	int differ = 0;
	for (size_t i = 0; i < sizeof seqs / sizeof *seqs; i++) {
		u64 traps = 0, wrong = 0, endless = 0;
		if (only && strcmp(only, seqs[i].unit)) continue;
		for (u64 n = 0; n < cases; n++) {
			int t[2];
			for (side = 0; side < 2; side++) {
				rs = (seed * 0x9e3779b97f4a7c15UL + (i + 1001) * 0xbf58476d1ce4e5b9UL + n * 0x94d049bb133111ebUL) | 1;
				rnd(), rnd(), rnd();
				prev[0] = 0;
				outn = trapped = 0;
				out[0] = 0;
				pooln = 0;
				failing = below(10) == 0;
				bump = 1;
				alarm(1);                 /* a walk that does not end is an outcome too, both sides' or a difference */
				if (!sigsetjmp(back, 1)) seqs[i].f();
				alarm(0);
				bump = 0;
				t[side] = trapped;
				if (outn > sizeof out - 2048) { fprintf(stderr, "harness: the log is full\n"); exit(2); }
				if (!side) memcpy(outc, out, outn + 1);
			}
			traps += !!t[0];
			endless += t[0] == SIGALRM;
			if (!!t[0] == !!t[1] && (t[0] == SIGALRM) == (t[1] == SIGALRM) && !strcmp(outc, out)) continue;
			if (only && wrong) break;
			if (wrong++ < 2) {
				size_t j = 0;
				while (outc[j] && outc[j] == out[j]) j++;
				size_t b = j < 60 ? 0 : j - 60;
				printf("  %s: sequence %lu: traps %d %d, at %zu: C [%.90s] Rust [%.90s]\n", seqs[i].unit, n, t[0], t[1], j, outc + b, out + b);
			}
		}
		printf("sequence\t%s\t%lu cases\t%lu traps, %lu of them endless\t%s", seqs[i].unit, cases, traps, endless, wrong ? "DIFFERS" : "same");
		if (wrong) printf(" in %lu", wrong), differ++;
		printf("\n");
	}
	return differ;
}
