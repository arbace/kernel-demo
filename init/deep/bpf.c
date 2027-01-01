/* The loader: ELF, relocations, functions one by one put behind a program, BTF as the kernel wants it, kfuncs and attach points looked up in the running kernel's own BTF. Ours. */
#include "bpf.h"
#include <linux/elf.h>
#include <linux/perf_event.h>
int bo_loud, bo_cgroup = -1;
long bcmd(int cmd, union bpf_attr *a) { return sys(bpf, cmd, a, sizeof *a); }
static char *kb; static u32 *kat, kn; static const char *kstr;
static u32 tsize(const struct btf_type *t) {
  u32 v = BTF_INFO_VLEN(t->info), k = BTF_INFO_KIND(t->info), n = 12;
  switch (k) { case BTF_KIND_INT: case BTF_KIND_VAR: case BTF_KIND_DECL_TAG: n += 4; break; case BTF_KIND_ARRAY: n += 12; break; case BTF_KIND_STRUCT: case BTF_KIND_UNION: case BTF_KIND_DATASEC: case BTF_KIND_ENUM64: n += 12 * v; break; case BTF_KIND_ENUM: case BTF_KIND_FUNC_PROTO: n += 8 * v; }
  return n;
}
static void kload(void) {
  if (kb) return; long f = sys(openat, AT, "/sys/kernel/btf/vmlinux", 0, 0); struct { u64 x[18]; } st; memset(&st, 0, sizeof st); sys(fstat, f, &st); u64 n = st.x[6];
  kb = (char *)sys(mmap, 0, (n + 4095) & ~4095ul, 1, 2, f, 0); if (L(kb) < 0) { long at_ = 0, k; kb = map(n + 4096); while ((k = sys(read, f, kb + at_, n - at_)) > 0) at_ += k; } sys(close, f);
  struct btf_header *h = (void *)kb; kstr = kb + h->hdr_len + h->str_off; char *p = kb + h->hdr_len + h->type_off, *e = p + h->type_len; kat = map(4 * 400000); kn = 1; while (p < e) { kat[kn++] = p - kb; p += tsize((void *)p); }
}
u32 kbtf(const char *name, int kind) { kload(); for (u32 i = 1; i < kn; i++) { struct btf_type *t = (void *)(kb + kat[i]); if (BTF_INFO_KIND(t->info) == kind && t->name_off && kstr[t->name_off] == *name && eq(kstr + t->name_off, name)) return i; } return 0; }

/* as init/deep/bpf/deep.h writes a map */
struct mapdef { u32 type, key, value, max, flags; char inner[20], ktype[24], vtype[24]; u64 extra; };
enum { M = 40, F = 200, S = 80 };
struct bobj {
  char *e; Elf64_Shdr *sh; const char *shs; int nsh, symn; Elf64_Sym *sym; const char *str; int btf; char *b; u32 *bat, bn; const char *bstr; char *ext;
  struct { const char *name; int fd; char *mem; u32 size; int sec; } m[M]; int mn;
  struct { const char *name, *sec; int fd, link, type; } p[F]; int pn;
};
static struct btf_type *bt(struct bobj *o, u32 i) { return (void *)(o->b + o->bat[i]); }
static u32 bfind(struct bobj *o, const char *name) { if (*name) for (u32 i = 1; i < o->bn; i++) { struct btf_type *t = bt(o, i); int k = BTF_INFO_KIND(t->info); if ((k == BTF_KIND_STRUCT || k == BTF_KIND_INT || k == BTF_KIND_DATASEC || k == BTF_KIND_TYPEDEF || k == BTF_KIND_UNION || k == BTF_KIND_ENUM) && eq(o->bstr + t->name_off, name)) return i; } return 0; }
static const char *secname(struct bobj *o, int i) { return o->shs + o->sh[i].sh_name; }
static int secnum(struct bobj *o, const char *n) { for (int i = 1; i < o->nsh; i++) if (eq(secname(o, i), n)) return i; return 0; }
int bo_map(struct bobj *o, const char *n) { for (int i = 0; i < o->mn; i++) if (eq(o->m[i].name, n)) return o->m[i].fd; return -1; }
int bo_prog(struct bobj *o, const char *n) { for (int i = 0; i < o->pn; i++) if (eq(o->p[i].name, n)) return o->p[i].fd; return -1; }
int bo_link(struct bobj *o, const char *n) { for (int i = 0; i < o->pn; i++) if (eq(o->p[i].name, n)) return o->p[i].link; return -1; }
void *bo_var(struct bobj *o, const char *n) { for (int i = 0; i < o->symn; i++) if (eq(o->str + o->sym[i].st_name, n)) for (int j = 0; j < o->mn; j++) if (o->m[j].sec == o->sym[i].st_shndx && o->m[j].mem) return o->m[j].mem + o->sym[i].st_value; return 0; }

static void btf_ready(struct bobj *o) {
  int i = secnum(o, ".BTF"); o->btf = -1; if (!i) return; struct btf_header *h = (void *)(o->e + o->sh[i].sh_offset); u32 n = o->sh[i].sh_size; o->b = map(n + 4096); memcpy(o->b, h, n); h = (void *)o->b; o->bstr = o->b + h->hdr_len + h->str_off;
  char *p = o->b + h->hdr_len + h->type_off, *e = p + h->type_len; o->bat = map(4 * 20000); o->bn = 1; while (p < e) { o->bat[o->bn++] = p - o->b; p += tsize((void *)p); }
  u32 in = 0; for (u32 k = 1; k < o->bn; k++) if (BTF_INFO_KIND(bt(o, k)->info) == BTF_KIND_INT && bt(o, k)->size == 4) { in = k; break; }
  for (u32 k = 1; k < o->bn; k++) {
    struct btf_type *t = bt(o, k); int kind = BTF_INFO_KIND(t->info), v = BTF_INFO_VLEN(t->info);
    if (kind == BTF_KIND_DATASEC) {
      const char *sn_ = o->bstr + t->name_off; struct btf_var_secinfo *x = (void *)(t + 1); int s_ = secnum(o, sn_);
      if (eq(sn_, ".ksyms") || !s_) { t->info = BTF_KIND_STRUCT << 24 | v; t->name_off = 0; t->size = 4 * v; for (int j = 0; j < v; j++) { struct btf_member *b = (void *)&x[j]; b->name_off = 0; b->type = in; b->offset = 32 * j; } continue; }
      t->size = o->sh[s_].sh_size;
      for (int j = 0; j < v; j++) { const char *vn = o->bstr + bt(o, x[j].type)->name_off; for (int q = 0; q < o->symn; q++) if (o->sym[q].st_shndx == s_ && eq(o->str + o->sym[q].st_name, vn)) x[j].offset = o->sym[q].st_value; }
      for (int j = 1; j < v; j++) for (int q = j; q && x[q].offset < x[q - 1].offset; q--) { struct btf_var_secinfo w = x[q]; x[q] = x[q - 1]; x[q - 1] = w; }
    } else if (kind == BTF_KIND_FUNC && v == 2) {
      t->info = BTF_KIND_FUNC << 24 | 1; struct btf_type *pr = bt(o, t->type); struct btf_param *a = (void *)(pr + 1); for (int j = 0; j < BTF_INFO_VLEN(pr->info); j++) if (!a[j].name_off && a[j].type) a[j].name_off = bt(o, in)->name_off;
    } else if (kind == BTF_KIND_VAR && ((struct btf_var *)(t + 1))->linkage == 2) ((struct btf_var *)(t + 1))->linkage = 1;
  }
  ATTR(a); static char log[1 << 16]; a.btf = L(o->b); a.btf_size = n; a.btf_log_buf = L(log); a.btf_log_size = sizeof log; a.btf_log_level = 1; o->btf = bcmd(BPF_BTF_LOAD, &a); if (o->btf < 0) { s("bpf: BTF refused: "); num(o->btf); put(' '); long l = len(log); s(log + (l > 700 ? l - 700 : 0)); end(); }
}
static int newmap(struct bobj *o, const char *name, u32 type, u32 key, u32 value, u32 max, u32 flags, int inner, u32 kt, u32 vt, u64 extra) {
  ATTR(a); a.map_type = type; a.key_size = key; a.value_size = value; a.max_entries = max; a.map_flags = flags; if (inner >= 0) a.inner_map_fd = inner; a.map_extra = extra; for (int i = 0; i < 15 && name[i]; i++) a.map_name[i] = (name[i] >= '0' && name[i] <= '9') || (name[i] >= 'a' && name[i] <= 'z') || name[i] == '_' ? name[i] : '_';
  if (o->btf >= 0 && (kt || vt)) { a.btf_fd = o->btf; a.btf_key_type_id = kt; a.btf_value_type_id = vt; }
  if (type == BPF_MAP_TYPE_STRUCT_OPS) { a.btf_vmlinux_value_type_id = vt; a.btf_value_type_id = 0; a.btf_key_type_id = 0; a.btf_fd = o->btf; }
  long f = bcmd(BPF_MAP_CREATE, &a); if (f < 0) { s("bpf: map "); s(name); s(": "); num(f); end(); } return f;
}
static void maps_ready(struct bobj *o) {
  int ms = secnum(o, "maps");
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < o->symn && ms; i++) {
    Elf64_Sym *y = &o->sym[i]; if (y->st_shndx != ms || (y->st_info & 15) != 1) continue; struct mapdef *d = (void *)(o->e + o->sh[ms].sh_offset + y->st_value); if (!!d->inner[0] != pass) continue;
    u32 so = d->type == BPF_MAP_TYPE_STRUCT_OPS; o->m[o->mn].name = o->str + y->st_name; o->m[o->mn].sec = -1; o->m[o->mn].size = d->value;
    int f = newmap(o, o->str + y->st_name, d->type, d->key, d->value, d->max, d->flags, d->inner[0] ? bo_map(o, d->inner) : -1, bfind(o, d->ktype), so ? kbtf(d->vtype, BTF_KIND_STRUCT) : bfind(o, d->vtype), d->extra);
    if (d->type == BPF_MAP_TYPE_ARENA && f >= 0) { char *q = (char *)sys(mmap, 0x100000000000, (u64)d->max << 12, 3, 0x11, f, 0); if (L(q) < 0) tell("bpf: arena not mapped", L(q)); }
    o->m[o->mn++].fd = f;
  }
  for (int i = 1; i < o->nsh; i++) {
    const char *n = secname(o, i); int ro = begins(n, ".rodata"); if (!(begins(n, ".data") || begins(n, ".bss") || ro) || !o->sh[i].sh_size) continue; u32 z = o->sh[i].sh_size;
    int f = newmap(o, n + 1, BPF_MAP_TYPE_ARRAY, 4, z, 1, BPF_F_MMAPABLE | (ro ? BPF_F_RDONLY_PROG : 0), -1, 0, ro && z ? 0 : bfind(o, n), 0); if (f < 0) f = newmap(o, n + 1, BPF_MAP_TYPE_ARRAY, 4, z, 1, BPF_F_MMAPABLE | (ro ? BPF_F_RDONLY_PROG : 0), -1, 0, 0, 0);
    char *q = (char *)sys(mmap, 0, (z + 4095) & ~4095u, 3, 1, f, 0); if (L(q) < 0) { tell("bpf: globals not mapped", L(q)); q = 0; } if (o->sh[i].sh_type != 8) { static u32 zero; ATTR(a); a.map_fd = f; a.key = L(&zero); a.value = L(o->e + o->sh[i].sh_offset); bcmd(BPF_MAP_UPDATE_ELEM, &a); }
    if (ro) { ATTR(a); a.map_fd = f; bcmd(BPF_MAP_FREEZE, &a); if (q) sys(munmap, q, (z + 4095) & ~4095u), q = 0; }
    o->m[o->mn].name = n; o->m[o->mn].fd = f; o->m[o->mn].mem = q; o->m[o->mn].size = z; o->m[o->mn++].sec = i;
  }
}

static const struct { const char *sec; int type, attach; } kinds[] = {
  { "raw_tp/", BPF_PROG_TYPE_RAW_TRACEPOINT, 0 }, { "raw_tp.w/", BPF_PROG_TYPE_RAW_TRACEPOINT_WRITABLE, 0 }, { "tp_btf/", BPF_PROG_TYPE_TRACING, BPF_TRACE_RAW_TP }, { "fentry/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FENTRY }, { "fentry.s/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FENTRY }, { "fexit/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FEXIT }, { "fexit.s/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FEXIT }, { "fmod_ret/", BPF_PROG_TYPE_TRACING, BPF_MODIFY_RETURN }, { "fmod_ret.s/", BPF_PROG_TYPE_TRACING, BPF_MODIFY_RETURN }, { "fsession/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FSESSION },
  { "lsm/", BPF_PROG_TYPE_LSM, BPF_LSM_MAC }, { "lsm.s/", BPF_PROG_TYPE_LSM, BPF_LSM_MAC }, { "lsm_cgroup/", BPF_PROG_TYPE_LSM, BPF_LSM_CGROUP }, { "iter/", BPF_PROG_TYPE_TRACING, BPF_TRACE_ITER }, { "iter.s/", BPF_PROG_TYPE_TRACING, BPF_TRACE_ITER }, { "kprobe/", BPF_PROG_TYPE_KPROBE, 0 }, { "kretprobe/", BPF_PROG_TYPE_KPROBE, 0 }, { "uprobe.multi", BPF_PROG_TYPE_KPROBE, BPF_TRACE_UPROBE_MULTI }, { "uprobe.session", BPF_PROG_TYPE_KPROBE, BPF_TRACE_UPROBE_SESSION }, { "uprobe", BPF_PROG_TYPE_KPROBE, 0 }, { "tracepoint/", BPF_PROG_TYPE_TRACEPOINT, 0 }, { "perf_event", BPF_PROG_TYPE_PERF_EVENT, 0 },
  { "syscall", BPF_PROG_TYPE_SYSCALL, 0 }, { "xdp", BPF_PROG_TYPE_XDP, BPF_XDP }, { "tc", BPF_PROG_TYPE_SCHED_CLS, 0 }, { "socket", BPF_PROG_TYPE_SOCKET_FILTER, 0 }, { "cgroup/dev", BPF_PROG_TYPE_CGROUP_DEVICE, BPF_CGROUP_DEVICE }, { "cgroup/sysctl", BPF_PROG_TYPE_CGROUP_SYSCTL, BPF_CGROUP_SYSCTL }, { "cgroup/getsockopt", BPF_PROG_TYPE_CGROUP_SOCKOPT, BPF_CGROUP_GETSOCKOPT }, { "cgroup/setsockopt", BPF_PROG_TYPE_CGROUP_SOCKOPT, BPF_CGROUP_SETSOCKOPT }, { "cgroup/sock_create", BPF_PROG_TYPE_CGROUP_SOCK, BPF_CGROUP_INET_SOCK_CREATE }, { "cgroup/bind4", BPF_PROG_TYPE_CGROUP_SOCK_ADDR, BPF_CGROUP_INET4_BIND }, { "cgroup_skb/egress", BPF_PROG_TYPE_CGROUP_SKB, BPF_CGROUP_INET_EGRESS }, { "struct_ops", BPF_PROG_TYPE_STRUCT_OPS, 0 }, { "freplace/", BPF_PROG_TYPE_EXT, 0 }, { "pfentry/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FENTRY }, { "pfexit/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FEXIT }, { "pfexit.s/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FEXIT }, { "pfsession/", BPF_PROG_TYPE_TRACING, BPF_TRACE_FSESSION }, { 0 } };

static struct bpf_insn ins[20000]; static struct { u32 off, type; } fi[F]; static struct { u32 off, file, line, col; } li[8000]; static struct { u32 off, type, str, kind; } cr[2000]; static int in_, fin, lin, crn;
static struct { int sym, at; } put_[F]; static int putn; static char vlog[1 << 20];
/* the function's symbol that covers this place of this section */
static int func_at(struct bobj *o, int sec, u64 v) { for (int i = 0; i < o->symn; i++) if ((o->sym[i].st_info & 15) == 2 && o->sym[i].st_shndx == sec && o->sym[i].st_value == v) return i; return -1; }
static int placed(int y) { for (int i = 0; i < putn; i++) if (put_[i].sym == y) return i; put_[putn].sym = y; put_[putn].at = -1; return putn++; }
static void extra(struct bobj *o, int y, int at0) {
  int i = secnum(o, ".BTF.ext"); if (!i) return; char *b = o->e + o->sh[i].sh_offset; u32 *h = (void *)b; Elf64_Sym *f = &o->sym[y]; u32 hl = h[1];
  for (int kind = 0; kind < 3; kind++) {
    if (kind == 2 && hl < 32) break; u32 off = h[2 + 2 * kind], n = h[3 + 2 * kind]; if (!n) continue; char *p = b + hl + off, *e = p + n; u32 rec = *(u32 *)p; p += 4;
    while (p < e) { u32 sn_ = *(u32 *)p, c = *(u32 *)(p + 4); p += 8; int mine = eq(o->bstr + sn_, secname(o, f->st_shndx)); for (; c; c--, p += rec) { u32 *r = (void *)p; if (!mine || r[0] < f->st_value || r[0] >= f->st_value + f->st_size) continue; u32 at_ = at0 + (r[0] - f->st_value) / 8;
      if (kind == 0) fi[fin].off = at_, fi[fin++].type = r[1]; else if (kind == 1) li[lin].off = at_, li[lin].file = r[1], li[lin].line = r[2], li[lin++].col = r[3]; else cr[crn].off = at_ * 8, cr[crn].type = r[1], cr[crn].str = r[2], cr[crn++].kind = r[3]; } }
  }
}
static int build(struct bobj *o, int y) {
  in_ = fin = lin = crn = putn = 0; placed(y);
  for (int k = 0; k < putn; k++) {
    Elf64_Sym *f = &o->sym[put_[k].sym]; int n = f->st_size / 8, at0 = in_, sec = f->st_shndx; put_[k].at = at0; memcpy(ins + at0, o->e + o->sh[sec].sh_offset + f->st_value, f->st_size); in_ += n; extra(o, put_[k].sym, at0); static u8 done[20000]; memset(done, 0, n);
    for (int r = 1; r < o->nsh; r++) if (o->sh[r].sh_type == 9 && o->sh[r].sh_info == sec) {
      Elf64_Rel *q = (void *)(o->e + o->sh[r].sh_offset); for (u64 j = 0; j < o->sh[r].sh_size / 16; j++, q++) {
        if (q->r_offset < f->st_value || q->r_offset >= f->st_value + f->st_size) continue; int at_ = (q->r_offset - f->st_value) / 8, t = q->r_info & 0xffffffff; Elf64_Sym *g = &o->sym[q->r_info >> 32]; struct bpf_insn *x = &ins[at0 + at_]; const char *gn = o->str + g->st_name; done[at_] = 1;
        if (t == 10 && g->st_shndx) { int w = func_at(o, g->st_shndx, g->st_value + (x->imm + 1) * 8); if (w < 0) { s("bpf: no function called at "); num(at_); end(); return -1; } x->src_reg = 1; x->imm = 1000000 + placed(w); }
        else if (t == 10) { u32 id = kbtf(gn, BTF_KIND_FUNC); if (!id) { s("bpf: no kfunc "); s(gn); end(); return -1; } x->src_reg = 2; x->off = 0; x->imm = id; }
        else if (t == 1 && !g->st_shndx) { u32 id = kbtf(gn, BTF_KIND_VAR); if (!id) id = kbtf(gn, BTF_KIND_FUNC); x->src_reg = 3; x->imm = id; x[1].imm = 0; }
        else if (t == 1 && o->sh[g->st_shndx].sh_flags & 4) { int w = func_at(o, g->st_shndx, g->st_value + x->imm); x->src_reg = 4; x->imm = 2000000 + placed(w); x[1].imm = 0; }
        else if (t == 1) { int m = -1; for (int z = 0; z < o->mn; z++) if (o->m[z].sec == g->st_shndx || (o->m[z].sec < 0 && eq(o->m[z].name, gn))) m = z; if (m < 0) { s("bpf: no map "); s(gn); end(); return -1; } if (o->m[m].sec < 0) x->src_reg = 1; else { x->src_reg = 2; x[1].imm = g->st_value + x->imm; } x->imm = o->m[m].fd; }
      } }
    for (int j = 0; j < n; j++) if (!done[j] && ins[at0 + j].code == 0x85 && ins[at0 + j].src_reg == 1) { int w = func_at(o, sec, f->st_value + (j + 1 + ins[at0 + j].imm) * 8); if (w < 0) { s("bpf: no function near"); end(); return -1; } ins[at0 + j].imm = 1000000 + placed(w); }
  }
  for (int j = 0; j < in_; j++) { struct bpf_insn *x = &ins[j]; if (x->code == 0x85 && x->src_reg == 1) x->imm = put_[x->imm - 1000000].at - j - 1; else if (x->code == 0x18 && x->src_reg == 4) x->imm = put_[x->imm - 2000000].at - j - 1; }
  return 0;
}
static long perf(u32 type, u64 config, u64 c1, u64 c2) { struct perf_event_attr a; memset(&a, 0, sizeof a); a.size = sizeof a; a.type = type; a.config = config; a.config1 = c1; a.config2 = c2; a.sample_period = 1; a.wakeup_events = 1; return sys(perf_event_open, &a, -1, 0, -1, 8); }
static long joined(int fd, const char *sec, int type, int attach) {
  const char *w = sec; while (*w && *w != '/') w++; w += !!*w; char path[200]; long e;
  if (type == BPF_PROG_TYPE_EXT || begins(sec, "pf")) { ATTR(a); a.raw_tracepoint.prog_fd = fd; return bcmd(BPF_RAW_TRACEPOINT_OPEN, &a); }
  if (type == BPF_PROG_TYPE_RAW_TRACEPOINT || type == BPF_PROG_TYPE_RAW_TRACEPOINT_WRITABLE) { ATTR(a); a.raw_tracepoint.name = L(w); a.raw_tracepoint.prog_fd = fd; a.raw_tracepoint.cookie = 0x1234; return bcmd(BPF_RAW_TRACEPOINT_OPEN, &a); }
  if (begins(sec, "kprobe/") || begins(sec, "kretprobe/")) { rd("/sys/bus/event_source/devices/kprobe/type"); long t = 0; for (char *c = text; *c >= '0'; c++) t = t * 10 + *c - '0'; e = perf(t, sec[1] == 'r', L(w), 0); if (e < 0) return e; }
  else if (type == BPF_PROG_TYPE_TRACEPOINT) { cat3(path, "/sys/kernel/tracing/events/", w, "/id"); if (rd(path) < 0) return -2; long t = 0; for (char *c = text; *c >= '0'; c++) t = t * 10 + *c - '0'; e = perf(PERF_TYPE_TRACEPOINT, t, 0, 0); if (e < 0) return e; }
  else if (type == BPF_PROG_TYPE_PERF_EVENT) { struct perf_event_attr a; memset(&a, 0, sizeof a); a.size = sizeof a; a.type = PERF_TYPE_SOFTWARE; a.config = PERF_COUNT_SW_CPU_CLOCK; a.sample_period = 1000000; a.sample_type = PERF_SAMPLE_CALLCHAIN | PERF_SAMPLE_IP; e = sys(perf_event_open, &a, 0, -1, -1, 8); if (e < 0) return e; }
  else if (type == BPF_PROG_TYPE_TRACING || type == BPF_PROG_TYPE_LSM || (begins(sec, "cgroup"))) { ATTR(a); a.link_create.prog_fd = fd; a.link_create.attach_type = attach; if (begins(sec, "cgroup") || attach == BPF_LSM_CGROUP) a.link_create.target_fd = bo_cgroup; else if (attach != BPF_TRACE_ITER) a.link_create.tracing.cookie = 0x5678; return bcmd(BPF_LINK_CREATE, &a); }
  else return -1000;
  ATTR(a); a.link_create.prog_fd = fd; a.link_create.target_fd = e; a.link_create.attach_type = BPF_PERF_EVENT; a.link_create.perf_event.bpf_cookie = 0x9abc; long l = bcmd(BPF_LINK_CREATE, &a); sys(ioctl, e, PERF_EVENT_IOC_ENABLE, 0); return l;
}
/* the verifier's words: their sum without the addresses, or their end */
static void words(const char *n, long f, int bad) {
  u32 h = 2166136261u; long k = 0; char *vt = (char *)find(vlog, "verification time"); if (vt) *vt = 0;
  /* the sum leaves out what the image or the start decides: addresses, the kernel's own type numbers behind # and in [] */
  for (char *p = vlog, was = 0; *p; was = *p++) { if (begins(p, "0xffff")) { p += 6; while ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f')) p++; if (!*p) break; } else if (was == '#' || was == '[') { while (*p >= '0' && *p <= '9') p++; if (!*p) break; } h = (h ^ (u8)*p) * 16777619u; k++; } s("bpf: load "); s(n); s(": "); num(f < 0 ? f : 0); long l = len(vlog); s(", words "); num(k); put(' '); hex(h); put(' ');
  if (l && vlog[l - 1] == '\n') l--; if (bo_loud) { s(vlog); end(); return; } if (f < 0 || bad) { long c = 0, q = l; while (q > 0 && c < (bad ? 9 : 40)) if (vlog[--q] == '\n') c++; if (l - q > 2500) q = l - 2500; s(vlog + q); } else { long q = l; while (q > 0 && vlog[q - 1] != '\n') q--; s(vlog + q); } end();
}
struct bobj *bo_open(const char *name) {
  char path[128]; long f = sys(openat, AT, cat3(path, "/bpf/", name, ".o"), 0, 0), n = 0, k; if (f < 0) { tell("bpf: no object", f); return 0; }
  struct bobj *o = map(sizeof *o); o->e = map(2 << 20); while ((k = sys(read, f, o->e + n, (2 << 20) - n)) > 0) n += k; sys(close, f);
  Elf64_Ehdr *h = (void *)o->e; o->sh = (void *)(o->e + h->e_shoff); o->nsh = h->e_shnum; o->shs = o->e + o->sh[h->e_shstrndx].sh_offset;
  for (int i = 1; i < o->nsh; i++) if (o->sh[i].sh_type == 2) { o->sym = (void *)(o->e + o->sh[i].sh_offset); o->symn = o->sh[i].sh_size / 24; o->str = o->e + o->sh[o->sh[i].sh_link].sh_offset; }
  btf_ready(o); maps_ready(o);
  for (int i = 1; i < o->nsh; i++) {
    const char *sec = secname(o, i); if (!(o->sh[i].sh_flags & 4) || eq(sec, ".text")) continue; const char *z = sec + (*sec == '?'); int c = 0; while (kinds[c].sec && !begins(z, kinds[c].sec)) c++; if (!kinds[c].sec) { s("bpf: no such kind: "); s(sec); end(); continue; }
    for (int y = 0; y < o->symn; y++) {
      Elf64_Sym *g = &o->sym[y]; if ((g->st_info & 15) != 2 || g->st_shndx != i || !(g->st_info >> 4)) continue; const char *pn = o->str + g->st_name; int bad = begins(pn, "bad_"); if (build(o, y) < 0) continue;
      ATTR(a); a.prog_type = kinds[c].type; a.expected_attach_type = kinds[c].attach; a.insns = L(ins); a.insn_cnt = in_; a.license = L("GPL"); for (int q = 0; q < 15 && pn[q]; q++) a.prog_name[q] = pn[q]; a.log_buf = L(vlog); a.log_size = sizeof vlog; a.log_level = bad ? 1 : 2; vlog[0] = 0;
      if (o->btf >= 0) { a.prog_btf_fd = o->btf; a.func_info = L(fi); a.func_info_cnt = fin; a.func_info_rec_size = 8; a.line_info = L(li); a.line_info_cnt = lin; a.line_info_rec_size = 16; if (crn) { a.core_relos = L(cr); a.core_relo_cnt = crn; a.core_relo_rec_size = 16; } }
      const char *w = z; while (*w && *w != '/') w++; w += !!*w; char full[160]; if (find(z, ".s/") || eq(z, "syscall") || begins(z, "uprobe.s")) a.prog_flags |= BPF_F_SLEEPABLE;
      if (begins(z, "pf") || begins(z, "freplace")) { char of[64]; int q_ = 0; const char *u = w; while (*u && *u != ':') of[q_++] = *u++; of[q_] = 0; if (*u) w = u + 1; a.attach_prog_fd = bo_prog(o, of); for (u32 q = 1; q < o->bn; q++) if (BTF_INFO_KIND(bt(o, q)->info) == BTF_KIND_FUNC && eq(o->bstr + bt(o, q)->name_off, w)) a.attach_btf_id = q; }
      else if (kinds[c].type == BPF_PROG_TYPE_TRACING || kinds[c].type == BPF_PROG_TYPE_LSM) { int at_ = kinds[c].attach; u32 id = at_ == BPF_TRACE_RAW_TP ? kbtf(cat2(full, "btf_trace_", w), BTF_KIND_TYPEDEF) : kbtf(cat2(full, at_ == BPF_TRACE_ITER ? "bpf_iter_" : kinds[c].type == BPF_PROG_TYPE_LSM ? "bpf_lsm_" : "", w), BTF_KIND_FUNC); if (!id) { s("bpf: no place "); s(sec); end(); } a.attach_btf_id = id; }
      if (kinds[c].type == BPF_PROG_TYPE_STRUCT_OPS) { char st_[64]; int q = 0; const char *u = w; while (*u && *u != '/') st_[q++] = *u++; st_[q] = 0; u += !!*u; a.attach_btf_id = kbtf(st_, BTF_KIND_STRUCT); struct btf_type *t = (void *)(kb + kat[a.attach_btf_id]); struct btf_member *mb = (void *)(t + 1); for (int j = 0; j < BTF_INFO_VLEN(t->info); j++) if (eq(kstr + mb[j].name_off, u)) a.expected_attach_type = j; }
      long fd = bcmd(BPF_PROG_LOAD, &a); if (fd == -28) { vlog[0] = 0; a.log_level = 4; fd = bcmd(BPF_PROG_LOAD, &a); } words(pn, fd, bad); o->p[o->pn].name = pn; o->p[o->pn].sec = z; o->p[o->pn].type = kinds[c].type; o->p[o->pn].fd = fd; o->p[o->pn].link = -1;
      if (fd >= 0 && *sec != '?') { long l = joined(fd, z, kinds[c].type, kinds[c].attach); if (l != -1000) { if (l < 0) { s("bpf: join "); s(pn); s(": "); num(l); end(); } o->p[o->pn].link = l; } } o->pn++;
    }
  }
  return o;
}
void bo_run(struct bobj *o) {
  for (int i = 0; i < o->pn; i++) {
    if (o->p[i].fd < 0) continue; int t = o->p[i].type; const char *n = o->p[i].name;
    if (t == BPF_PROG_TYPE_SYSCALL) { static u64 ctx[8]; for (int j = 0; j < 8; j++) ctx[j] = j + 1; ATTR(a); a.test.prog_fd = o->p[i].fd; a.test.ctx_in = L(ctx); a.test.ctx_size_in = 64; long r = bcmd(BPF_PROG_TEST_RUN, &a); s("bpf: run "); s(n); s(": "); num(r); put(' '); num((int)a.test.retval); end(); }
    else if (t == BPF_PROG_TYPE_XDP || t == BPF_PROG_TYPE_SCHED_CLS || t == BPF_PROG_TYPE_SOCKET_FILTER) { static u8 in[128], out[512]; for (int j = 0; j < 128; j++) in[j] = j; in[12] = 8; in[13] = 0; ATTR(a); a.test.prog_fd = o->p[i].fd; a.test.data_in = L(in); a.test.data_size_in = 128; a.test.data_out = L(out); a.test.data_size_out = 512; a.test.repeat = 3; long r = bcmd(BPF_PROG_TEST_RUN, &a); s("bpf: run "); s(n); s(": "); num(r); put(' '); num((int)a.test.retval); put(' '); num(a.test.data_size_out); put(' '); if (!r) bytes(out, a.test.data_size_out > 160 ? 160 : a.test.data_size_out); end(); }
    else if (o->p[i].link >= 0 && begins(o->p[i].sec, "iter")) { ATTR(a); a.iter_create.link_fd = o->p[i].link; long f = bcmd(BPF_ITER_CREATE, &a); s("bpf: read "); s(n); s(": "); if (f < 0) num(f); else { long k, m = 0; while (m < 60000 && (k = sys(read, f, text + m, 4096)) > 0) m += k; text[m] = 0; sn(text, m > 1500 ? 1500 : m); sys(close, f); } end(); }
  }
}
void bo_tell(struct bobj *o) {
  for (int i = 0; i < o->symn; i++) for (int j = 0; j < o->mn; j++) {
    Elf64_Sym *y = &o->sym[i]; if (o->m[j].sec != y->st_shndx || !o->m[j].mem || (y->st_info & 15) != 1 || !(y->st_info >> 4)) continue; char *v = o->m[j].mem + y->st_value; s("bpf: "); s(o->str + y->st_name); s(" = ");
    if (y->st_size == 8) num(*(long *)v); else if (y->st_size == 4) num(*(int *)v); else if (begins(o->str + y->st_name, "w_")) for (u64 q = 0; q < y->st_size && v[q]; q++) put(v[q]); else for (u64 q = 0; q < y->st_size / 8 && q < 40; q++) { if (q) put(' '); num(((long *)v)[q]); } end();
  }
}
void bo_close(struct bobj *o) { for (int i = 0; i < o->pn; i++) { if (o->p[i].link >= 0) sys(close, o->p[i].link); if (o->p[i].fd >= 0) sys(close, o->p[i].fd); } for (int i = 0; i < o->mn; i++) if (o->m[i].fd >= 0) sys(close, o->m[i].fd); if (o->btf >= 0) sys(close, o->btf); for (int i = 0; i < o->mn; i++) if (o->m[i].mem) sys(munmap, o->m[i].mem, (o->m[i].size + 4095) & ~4095u); }
u32 kbtf_size(u32 id) { kload(); return ((struct btf_type *)(kb + kat[id]))->size; }
u32 kbtf_off(u32 id, const char *m) { kload(); struct btf_type *t = (void *)(kb + kat[id]); struct btf_member *b = (void *)(t + 1); for (int j = 0; j < BTF_INFO_VLEN(t->info); j++) if (eq(kstr + b[j].name_off, m)) return (BTF_INFO_KFLAG(t->info) ? BTF_MEMBER_BIT_OFFSET(b[j].offset) : b[j].offset) / 8; return 0; }
