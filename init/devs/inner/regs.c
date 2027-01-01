/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
/* Registers behind a map: formats, caches, ranges, fields, tables. The device is an array. Ours. */
#include "inner.h"
#include <linux/regmap.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include "internal.h"
static u32 cell[1024]; static int reads, writes;
static int rd(void *c, unsigned int r, unsigned int *v) { if (r >= 1024) return -EIO; reads++; *v = cell[r]; return 0; }
static int wr(void *c, unsigned int r, unsigned int v) { if (r >= 1024) return -EIO; writes++; cell[r] = v; return 0; }
static bool vol(struct device *d, unsigned int r) { return r == 5 || r == 60; }
static bool prec(struct device *d, unsigned int r) { return r == 60; }
static bool wri(struct device *d, unsigned int r) { return r != 7; }
static bool rea(struct device *d, unsigned int r) { return r != 9; }
static const struct reg_default defs[] = { { 8, 0x80 }, { 0, 0x11 }, { 1, 0x22 }, { 2, 0x33 }, { 3, 0x44 }, { 20, 0x20 }, { 21, 0x21 } };
static void begin_(void) { for (int i = 0; i < 1024; i++) cell[i] = i * 3 & 0xff; for (int i = 0; i < ARRAY_SIZE(defs); i++) cell[defs[i].reg] = defs[i].def; reads = writes = 0; }
static void counts(const char *w) { o("%s: reads %d, writes %d\n", w, reads, writes); reads = writes = 0; }
static void work(struct regmap *m, int cached) {
  unsigned int v = 0; u8 b[64]; u16 h[8]; SAY(regmap_get_val_bytes(m)); SAY(regmap_get_max_register(m)); SAY(regmap_get_reg_stride(m)); SAY(regmap_might_sleep(m)); SAY(regmap_get_raw_read_max(m)); SAY(regmap_get_raw_write_max(m)); SAY(regmap_can_raw_write(m));
  for (int i = 0; i < 11; i++) { int r = regmap_read(m, i, &v); o("%d/%x ", r, v); } o("\n"); counts("read");
  SAY(regmap_write(m, 1, 0x5a)); SAY(regmap_write(m, 7, 1)); SAY(regmap_write(m, 4000, 1)); SAY(regmap_update_bits(m, 2, 0xf0, 0xa0)); SAY(regmap_update_bits(m, 2, 0xf0, 0xa0)); { bool c = 0; int r = regmap_update_bits_check(m, 3, 0xf, 3, &c); o("checked %d %d\n", r, c); } SAY(regmap_write_bits(m, 2, 0xf0, 0xa0)); SAY(regmap_set_bits(m, 3, 0x80)); SAY(regmap_clear_bits(m, 3, 0x1)); SAY(regmap_test_bits(m, 3, 0x80)); SAY(regmap_assign_bits(m, 3, 4, true)); SAY(regmap_update_bits_async(m, 3, 1, 1)); SAY(regmap_async_complete(m)); counts("bits");
  memset(b, 0, sizeof b); SAY(regmap_bulk_read(m, 10, b, 8)); hx("  bulk", b, 8 * regmap_get_val_bytes(m)); for (int i = 0; i < 64; i++) b[i] = i + 0x40; SAY(regmap_bulk_write(m, 20, b, 8)); if (regmap_can_raw_write(m)) SAY(regmap_raw_read(m, 20, b, 8 * regmap_get_val_bytes(m))); hx("  raw", b, 8 * regmap_get_val_bytes(m)); SAY(regmap_raw_write(m, 30, b, 4 * regmap_get_val_bytes(m))); if (regmap_can_raw_write(m)) SAY(regmap_raw_write_async(m, 34, b, 4 * regmap_get_val_bytes(m))); SAY(regmap_async_complete(m)); SAY(regmap_raw_write(m, 30, b, 3)); counts("bulk");
  { unsigned int rs[4] = { 1, 5, 20, 33 }; u32 vs[4] = { 0 }; SAY(regmap_multi_reg_read(m, rs, vs, 4)); o("  %x %x %x %x\n", vs[0], vs[1], vs[2], vs[3]); }
  { struct reg_sequence q[4] = { { 40, 1, 0 }, { 41, 2, 10 }, { 42, 3, 0 }, { 50, 4, 0 } }; SAY(regmap_multi_reg_write(m, q, 4)); SAY(regmap_multi_reg_write_bypassed(m, q, 4)); SAY(regmap_register_patch(m, q, 2)); SAY(regmap_read_bypassed(m, 41, &v)); o("  %x\n", v); } counts("sequences");
  SAY(regmap_noinc_read(m, 60, b, 4 * regmap_get_val_bytes(m))); SAY(regmap_noinc_write(m, 61, b, 4 * regmap_get_val_bytes(m))); SAY(regmap_read_poll_timeout(m, 5, v, v == 15, 10, 1000)); SAY(regmap_read_poll_timeout(m, 5, v, v == 16, 10, 50));
  { struct reg_field f = REG_FIELD(2, 4, 6), many = REG_FIELD_ID(20, 0, 3, 4, 1); struct regmap_field *x = regmap_field_alloc(m, f), *y = devm_regmap_field_alloc(here, m, many), *z[2]; struct reg_field two[2] = { REG_FIELD(3, 0, 1), REG_FIELD(3, 2, 7) };
    reads = writes = 0; /* the polls before took as many as the time allowed */ SAY(regmap_field_read(x, &v)); o("  %x\n", v); SAY(regmap_field_write(x, 5)); SAY(regmap_field_force_write(x, 5)); SAY(regmap_field_test_bits(x, 4)); SAY(regmap_field_set_bits(x, 2)); SAY(regmap_field_clear_bits(x, 1)); SAY(regmap_fields_read(y, 2, &v)); o("  %x\n", v); SAY(regmap_fields_write(y, 2, 9)); SAY(regmap_fields_force_write(y, 9, 9)); SAY(regmap_fields_read(y, 9, &v)); SAY(regmap_field_bulk_alloc(m, z, two, 2)); regmap_field_read(z[1], &v); o("  %x\n", v); regmap_field_bulk_free(z[0]); SAY(devm_regmap_field_bulk_alloc(here, m, z, two, 2)); devm_regmap_field_bulk_free(here, z[0]); devm_regmap_field_free(here, y); regmap_field_free(x); } counts("fields");
  if (cached) { SAY(regcache_reg_cached(m, 1)); regcache_cache_only(m, true); SAY(regmap_write(m, 1, 0x77)); SAY(regmap_write(m, 22, 0x78)); SAY(regmap_read(m, 5, &v)); SAY(regmap_read(m, 1, &v)); regcache_cache_only(m, false); counts("cache only"); regcache_mark_dirty(m); SAY(regcache_sync(m)); counts("in step"); SAY(regcache_drop_region(m, 20, 24)); SAY(regmap_read(m, 21, &v)); regcache_mark_dirty(m); SAY(regcache_sync_region(m, 0, 8)); regcache_cache_bypass(m, true); regmap_write(m, 1, 0x12); regcache_cache_bypass(m, false); regmap_read(m, 1, &v); o("  behind the cache's back: %x\n", v); counts("the rest"); }
  hx("cells", cell, 256);
}
static struct regmap_config conf(enum regcache_type t) { return (struct regmap_config){ .name = "cells", .reg_bits = 32, .val_bits = 32, .reg_read = rd, .reg_write = wr, .max_register = 255, .volatile_reg = vol, .precious_reg = prec, .writeable_reg = wri, .readable_reg = rea, .reg_defaults = defs, .num_reg_defaults = t == REGCACHE_NONE ? 0 : ARRAY_SIZE(defs), .cache_type = t }; }
static struct regmap *kept[3];
T(regs) {
  static const enum regcache_type k[] = { REGCACHE_NONE, REGCACHE_FLAT, REGCACHE_FLAT_S, REGCACHE_RBTREE, REGCACHE_MAPLE };
  for (int i = 0; i < 5; i++) { o("-- cache %d\n", i); begin_(); struct regmap_config c = conf(k[i]); struct regmap *m = regmap_init(here, NULL, NULL, &c); if (IS_ERR(m)) { o("refused %ld\n", PTR_ERR(m)); continue; } work(m, i); if (i == 4) { c.cache_type = REGCACHE_RBTREE; SAY(regmap_reinit_cache(m, &c)); unsigned int v; SAY(regmap_read(m, 1, &v)); } regmap_exit(m); }
  static const struct regmap_range yes[] = { regmap_reg_range(0, 15), regmap_reg_range(32, 47) }, no[] = { regmap_reg_range(3, 4) }; static const struct regmap_access_table tab = { .yes_ranges = yes, .n_yes_ranges = 2, .no_ranges = no, .n_no_ranges = 1 };
  begin_(); struct regmap_config c = conf(REGCACHE_NONE); c.wr_table = c.rd_table = &tab; c.writeable_reg = c.readable_reg = NULL; c.fast_io = true; struct regmap *m = regmap_init(here, NULL, NULL, &c); unsigned int v; for (int i = 0; i < 50; i += 3) o("%d ", regmap_read(m, i, &v)); o("\n"); SAY(regmap_check_range_table(m, 33, &tab)); regmap_exit(m);
  c = conf(REGCACHE_NONE); c.fast_io = c.use_raw_spinlock = true; m = regmap_init(here, NULL, NULL, &c); SAY(ERR(m)); if (!IS_ERR(m)) { SAY(regmap_write(m, 3, 3)); regmap_exit(m); }
  /* a window: 64 registers seen through 16 */
  static const struct regmap_range_cfg win = { .name = "window", .range_min = 256, .range_max = 319, .selector_reg = 1, .selector_mask = 0x3, .selector_shift = 0, .window_start = 16, .window_len = 16 }; c = conf(REGCACHE_NONE); c.ranges = &win; c.num_ranges = 1; c.max_register = 319; begin_(); m = regmap_init(here, NULL, NULL, &c); SAY(ERR(m)); if (!IS_ERR(m)) { for (int i = 256; i < 320; i += 21) { SAY(regmap_write(m, i, i)); SAY(regmap_read(m, i, &v)); o("  %x page %x\n", v, cell[1]); } u32 b[24]; SAY(regmap_bulk_read(m, 264, b, 24)); hx("over pages", b, 96); regmap_exit(m); }
  /* three stay for debugfs */
  for (int i = 0; i < 3; i++) { c = conf(i ? i == 1 ? REGCACHE_RBTREE : REGCACHE_MAPLE : REGCACHE_NONE); c.name = i ? i == 1 ? "tree" : "maple" : "plain"; c.max_register = 63; kept[i] = regmap_init(here, NULL, NULL, &c); SAY(ERR(kept[i])); regmap_write(kept[i], 40, 0x99); }
  SAY(dev_get_regmap(here, "tree") == kept[1]); SAY(dev_get_regmap(here, "none") == NULL); SAY(regmap_get_device(kept[1]) == here);
}
T(regs_gone) { for (int i = 0; i < 3; i++) regmap_exit(kept[i]); o("gone\n"); }
/* a wire: a register's number and its value as bytes, in every format */
static u8 last[80]; static size_t lastn; static u8 mem[4096];
static int bw(void *c, const void *d, size_t n) { lastn = min(n, sizeof last); memcpy(last, d, lastn); return 0; }
static int bg(void *c, const void *r, size_t rn, const void *v, size_t vn) { lastn = min(rn + vn, sizeof last); memcpy(last, r, rn); memcpy(last + rn, v, min(vn, sizeof last - rn)); return 0; }
static int br(void *c, const void *r, size_t rn, void *v, size_t vn) { u32 h = sum(r, rn); for (size_t i = 0; i < vn; i++) ((u8 *)v)[i] = h + i * 5; return 0; }
struct ours { struct regmap_async a; }; static struct regmap_async *aa(void) { struct ours *x = kzalloc(sizeof *x, GFP_KERNEL); return x ? &x->a : NULL; }
static int aw(void *c, const void *r, size_t rn, const void *v, size_t vn, struct regmap_async *a) { lastn = rn; memcpy(last, r, min(rn, sizeof last)); regmap_async_complete_cb(a, 0); return 0; }
T(rawregs) {
  static const u8 f[][3] = { { 2, 6, 0 }, { 4, 12, 0 }, { 7, 9, 0 }, { 7, 17, 0 }, { 10, 14, 0 }, { 12, 20, 0 }, { 8, 8, 0 }, { 8, 16, 1 }, { 8, 16, 2 }, { 8, 16, 3 }, { 16, 8, 1 }, { 16, 16, 2 }, { 16, 32, 3 }, { 24, 24, 1 }, { 32, 32, 1 }, { 32, 32, 2 }, { 32, 32, 3 }, { 5, 5, 0 }, { 8, 24, 2 } };
  static const enum regmap_endian e[] = { REGMAP_ENDIAN_DEFAULT, REGMAP_ENDIAN_BIG, REGMAP_ENDIAN_LITTLE, REGMAP_ENDIAN_NATIVE };
  for (int i = 0; i < ARRAY_SIZE(f); i++) for (int how = 0; how < 2; how++) { struct regmap_bus b = { .write = bw, .gather_write = how ? bg : NULL, .read = br, .async_write = how ? aw : NULL, .async_alloc = how ? aa : NULL, .read_flag_mask = 0x80, .max_raw_read = 64, .max_raw_write = how ? 16 : 64 }; static struct regmap_bus keep; keep = b; struct regmap_config c = { .name = "wire", .reg_bits = f[i][0], .val_bits = f[i][1], .pad_bits = 0, .max_register = 31, .reg_format_endian = f[i][0] > 8 ? e[f[i][2]] : 0, .val_format_endian = e[f[i][2]], .can_multi_write = true, .cache_type = how ? REGCACHE_MAPLE : REGCACHE_NONE };
    struct regmap *m = regmap_init(here, &keep, mem, &c); o("%d bits, %d bits, order %d, way %d: %ld\n", f[i][0], f[i][1], f[i][2], how, ERR(m)); if (IS_ERR(m)) continue; unsigned int v = 0; int r; lastn = 0; r = regmap_write(m, 3, 0x35); o("  write %d", r); hx("", last, lastn); r = regmap_read(m, 4, &v); o("  read %d %x\n", r, v); u8 d[64]; for (int k = 0; k < 64; k++) d[k] = k; r = regmap_bulk_write(m, 8, d, 6); o("  bulk %d", r); hx("", last, lastn); r = regmap_bulk_read(m, 8, d, 6); hx("  back", d, 24); lastn = 0; r = regmap_raw_write(m, 16, d, 4 * regmap_get_val_bytes(m)); o("  raw %d", r); hx("", last, lastn); if (how && !(f[i][0] & 7)) { r = regmap_raw_write_async(m, 16, d, 2 * regmap_get_val_bytes(m)); int z = regmap_async_complete(m); o("  later %d %d\n", r, z); } struct reg_sequence q[] = { { 1, 1 }, { 5, 2 }, { 9, 3 } }; r = regmap_multi_reg_write(m, q, 3); o("  three %d", r); hx("", last, lastn); if (!(f[i][0] & 7)) { r = regmap_raw_read(m, 20, d, 2 * regmap_get_val_bytes(m)); hx("  raw back", d, 8); r = regmap_noinc_write(m, 9, d, 4 * regmap_get_val_bytes(m)); o("  one place %d\n", r); } SAY(regmap_get_val_endian(here, &keep, &c)); if (how) { regcache_mark_dirty(m); SAY(regcache_sync(m)); } regmap_exit(m); }
}
