/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
#include "inner.h"
#include <linux/string_helpers.h>
#include <linux/parser.h>
#include <linux/ucs2_string.h>
#include <linux/uuid.h>
#include <linux/base64.h>
#include <linux/oid_registry.h>
#include <linux/siphash.h>
#include <linux/xxhash.h>
#include <linux/crc32.h>
#include <linux/crc64.h>
#include <linux/int_log.h>
#include <linux/prandom.h>
#include <linux/win_minmax.h>
#include <linux/textsearch.h>
#include <linux/sort.h>
#include <linux/if_ether.h>
#include <linux/hex.h>
#include <linux/kstrtox.h>
T(text) {
  char b[80]; char *(*volatile cpy)(char *, const char *) = strcpy; char *(*volatile cat)(char *, const char *) = strcat; char *(*volatile ncat)(char *, const char *, size_t) = strncat; extern char *stpcpy(char *, const char *); char *(*volatile stp)(char *, const char *) = stpcpy; size_t (*volatile spn)(const char *, const char *) = strspn; int (*volatile bc)(const void *, const void *, size_t) = bcmp; void *(*volatile ms)(void *, int, size_t) = memscan;
  memset(b, 0, sizeof b); cpy(b, "one"); cat(b, " two"); ncat(b, " three four", 6); o("joined: %s %zd\n", b, stp(b + 20, "five") - b); o("spans: %zu %zu %zu\n", spn("aabbc", "ab"), spn("xyz", "ab"), spn("aaa", "a")); o("alike: %d %d %d\n", !!bc("abcd", "abcd", 4), !!bc("abcd", "abce", 4), !!bc("abcd", "abce", 3)); o("found: %zd %zd\n", (char *)ms(b, 't', 20) - b, (char *)ms(b, 'q', 20) - b);
  char **a = kasprintf_strarray(GFP_KERNEL, "line", 5); for (int i = 0; i < 5; i++) o("%s ", a[i]); o("\n"); kfree_strarray(a, 5); char **da = devm_kasprintf_strarray(here, "dev", 3); o("%s %s %d\n", da[0], da[2], PTR_ERR_OR_ZERO(da)); static const char *const q[] = { "plain", "with \"quotes\" and \n\t\x01\\", "", "\x7f\xff" }; for (int i = 0; i < 4; i++) { char *s = kstrdup_quotable(q[i], GFP_KERNEL); o("quoted: %s\n", s); kfree(s); } { char *s = kstrdup_quotable_cmdline(current, GFP_KERNEL); o("line of the process: %s\n", s); kfree(s); s = kstrdup_and_replace("a/b/c", '/', '!', GFP_KERNEL); o("%s\n", s); kfree(s); struct file *f = filp_open("/proc/version", O_RDONLY, 0); s = kstrdup_quotable_file(IS_ERR(f) ? NULL : f, GFP_KERNEL); o("file: %s\n", s); kfree(s); if (!IS_ERR(f)) fput(f); } static const char *const ia[] = { "1,2,3", "5-9", "7", "x", "", "-4,8,0x10" }; for (int i = 0; i < 6; i++) { int *v = NULL, r = parse_int_array(ia[i], strlen(ia[i]), &v); o("array %s: %d", ia[i], r); if (!r) for (int k = 0; k <= v[0] && k < 12; k++) o(" %d", v[k]); o("\n"); if (!r) kfree(v); }
  static const char *const id[] = { "0123456789", "12345678-1234-1234-1234-123456789abc", "12345678-1234-1234-1234-12345678zabc", "12345678x1234-1234-1234-123456789abc" }; for (int i = 0; i < 4; i++) { uuid_t u = {}; int v = uuid_is_valid(id[i]), r = uuid_parse(id[i], &u); o("id: %d %d %pUb\n", v, r, &u); } guid_t g; guid_gen(&g); unsigned char rg[16]; generate_random_guid(rg); o("a new one: %x %x %x\n", g.b[7] >> 4, g.b[8] >> 6, rg[7] >> 4);
  static const enum base64_variant bv[] = { BASE64_STD, BASE64_URLSAFE, BASE64_IMAP }; u8 raw[33], back[40]; char t[60]; fill(raw, 33, 5); for (int v = 0; v < 3; v++) for (int n = 0; n < 34; n += 7 - v) for (int p = 0; p < 2; p++) { int e = base64_encode(raw, n, t, p, bv[v]); t[e] = 0; int d = base64_decode(t, e, back, p, bv[v]); o("64: %d %d %s %d %d\n", v, n, t, d, d >= 0 && !memcmp(raw, back, n)); } o("64: bad: %d %d %d %d\n", base64_decode("ab*d", 4, back, 1, BASE64_STD), base64_decode("a", 1, back, 0, BASE64_STD), base64_decode("ab", 2, back, 1, BASE64_STD), base64_decode("ab==", 4, back, 1, BASE64_STD)); o("address: %d %d %d\n", mac_pton("01:23:45:67:89:ab", raw), raw[5], mac_pton("01:23:45:67:89", raw));
  static const u8 oid[] = { 6, 9, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 1, 1, 11 }, o2[] = { 0x55, 4, 0x83, 0x7f, 3 }, o3[] = { 0x55, 0x84 }; enum OID id_ = OID__NR; int r = parse_OID(oid, sizeof oid, &id_); o("oid: %d %d\n", r, id_ == OID_sha256WithRSAEncryption); r = parse_OID(oid, 5, &id_); o("oid: %d", r); r = sprint_oid(oid + 2, 9, t, 60); o(" %s %d", t, r); r = sprint_oid(o2, 5, t, 60); o(" %s %d", t, r); r = sprint_oid(o3, 2, t, 60); o(" %s %d %d\n", t, r, sprint_oid(oid + 2, 9, t, 5));
}
T(numbers) {
  static const char *const n[] = { "0", "127", "128", "-128", "-129", "255", "0x7f", "077", "32767", "32768", "65535", "65536", "-1", "9223372036854775807", "9223372036854775808", "18446744073709551616", "12 ", "12\n", "", "+5", "1.5", "-0.25", "3.", ".5", "1.23456789", "99999999999999999999" };
  for (int i = 0; i < ARRAY_SIZE(n); i++) { long l = 0; unsigned long u = 0; s16 a = 0; s8 b = 0; u16 c = 0; u8 d = 0; s64 x = 0; u64 y = 0; int r1 = _kstrtol(n[i], 0, &l), r2 = _kstrtoul(n[i], 0, &u), r3 = kstrtos16(n[i], 0, &a), r4 = kstrtos8(n[i], 0, &b), r5 = kstrtou16(n[i], 0, &c), r6 = kstrtou8(n[i], 0, &d), r7 = kstrtodec64(n[i], 3, &x), r8 = kstrtoudec64(n[i], 6, &y); o("%d: %d %ld %d %lu %d %d %d %d %d %d %d %d %d %lld %d %llu\n", i, r1, l, r2, u, r3, a, r4, b, r5, c, r6, d, r7, x, r8, y); o("  %lld %d\n", simple_strtoll(n[i], NULL, 0), kstrtodec64(n[i], 30, &x)); }
  static const char *const pt[] = { "12", "0x1f", "zz", "777", "99999999999", "" }; for (int i = 0; i < 6; i++) { substring_t s = { (char *)pt[i], (char *)pt[i] + strlen(pt[i]) }; int h = 0, k = 0; u64 q = 0; unsigned v = 0; int a = match_hex(&s, &h), b = match_octal(&s, &k), c = match_u64(&s, &q), d = match_uint(&s, &v); char *p = match_strdup(&s), t[4]; size_t z = match_strlcpy(t, &s, 4); o("match: %d %x %d %o %d %llu %d %u %s %zu %s\n", a, h, b, k, c, q, d, v, p, z, t); kfree(p); }
  static const u32 lv[] = { 1, 2, 3, 10, 100, 1000, 65535, 0xffffffff, 12345678 }; for (int i = 0; i < 9; i++) o("log: %u %u\n", intlog2(lv[i]), intlog10(lv[i]));
  u8 d[300]; fill(d, 300, 77); static const siphash_key_t k = { { 0x0706050403020100ull, 0x0f0e0d0c0b0a0908ull } }; static const hsiphash_key_t hk = { { 0x0706050403020100ull, 0x0f0e0d0c0b0a0908ull } }; for (int i = 0; i < 20; i++) o("%llx %x %x %x\n", siphash(d + 1, i * 3, &k), __hsiphash_unaligned(d + 1, i, &hk), hsiphash(d, i, &hk), xxh32(d, i * 7, i)); o("%llx %x %x %x %x\n", siphash_4u64(1, 2, 3, 4, &k), hsiphash_1u32(1, &hk), hsiphash_2u32(1, 2, &hk), hsiphash_3u32(1, 2, 3, &hk), hsiphash_4u32(1, 2, 3, 4, &hk)); for (int i = 0; i < 300; i += 37) o("crc: %x %llx %llx\n", crc32_be(~0, d + (i & 7), i), crc64_be(i, d + (i & 3), i), crc64_nvme(i, d, i)); struct rnd_state rs; prandom_seed_state(&rs, 42); prandom_bytes_state(&rs, d, 100); hx("random", d, 100);
  { struct minmax m; minmax_reset(&m, 0, 50); u32 v = 7; for (int i = 1; i < 40; i++) { v = v * 1103515245u + 12345; o("%u ", minmax_running_max(&m, 10, i, (v >> 16) % 100)); } o("\n"); }
}
static int less(const void *a, const void *b, const void *p) { return *(int *)a - *(int *)b; }
/* the plainest way to look for a pattern, over the blocks it's given */
struct own { u32 n; u8 p[16]; }; static unsigned own_find(struct ts_config *c, struct ts_state *s) { struct own *w = ts_config_priv(c); const u8 *b; unsigned at = s->offset, l, m = 0; while ((l = c->get_next_block(at, &b, c, s))) { for (unsigned i = 0; i < l; i++) { if (b[i] == w->p[m]) m++; else m = b[i] == w->p[0]; if (m == w->n) { s->offset = at + i + 1; return at + i + 1 - m; } } at += l; } return UINT_MAX; }
static struct ts_config *own_init(const void *p, unsigned n, gfp_t g, int fl) { struct ts_config *c = alloc_ts_config(sizeof(struct own), g); if (IS_ERR(c)) return c; struct own *w = ts_config_priv(c); w->n = n; memcpy(w->p, p, n); c->flags = fl; return c; } static void *own_p(struct ts_config *c) { return ((struct own *)ts_config_priv(c))->p; } static unsigned own_n(struct ts_config *c) { return ((struct own *)ts_config_priv(c))->n; }
static struct ts_ops mine = { .name = "mine", .find = own_find, .init = own_init, .get_pattern = own_p, .get_pattern_len = own_n, .owner = THIS_MODULE, .list = LIST_HEAD_INIT(mine.list) };
T(search) {
  o("register: %d ", textsearch_register(&mine)); o("%d\n", textsearch_register(&mine));
  static const char *const algo[] = { "kmp", "bm", "fsm", "mine" }; char *t = "the quick brown fox and the other fox, the last fox"; for (int i = 0; i < 4; i++) { struct ts_config *c = textsearch_prepare(algo[i], "fox", 3, GFP_KERNEL, TS_AUTOLOAD | (i == 0 ? TS_IGNORECASE : 0)); if (IS_ERR(c)) { o("%s: %ld\n", algo[i], PTR_ERR(c)); continue; } struct ts_state s; unsigned p = textsearch_find_continuous(c, &s, t, strlen(t)); o("%s:", algo[i]); while (p != UINT_MAX) { o(" %u", p); p = textsearch_next(c, &s); } o("\n"); textsearch_destroy(c); }  o("away: %d ", textsearch_unregister(&mine)); o("%d\n", textsearch_unregister(&mine)); { int a[64]; fill(a, sizeof a, 9); sort_nonatomic(a, 64, 4, (cmp_func_t)less, NULL); int ok = 1; for (int i = 0; i < 64; i++) a[i] &= 0xffffff; for (int i = 1; i < 64; i++) ok &= a[i - 1] <= a[i]; fill(a, sizeof a, 10); for (int i = 0; i < 64; i++) a[i] &= 0xffffff; sort_r_nonatomic(a, 64, 4, less, NULL, NULL); for (int i = 1; i < 64; i++) ok &= a[i - 1] <= a[i]; o("sorted: %d %x\n", ok, sum(a, sizeof a)); }
}
T(names16) {
  ucs2_char_t a[] = { 'h', 0xe9, 0x20ac, 'x', 0 }, b[8], c[] = { 'h', 0xe9, 'z', 0 }; u8 u[20] = {}; o("wide: %lu %lu %lu %lu %d %d %d\n", ucs2_strlen(a), ucs2_strnlen(a, 2), ucs2_strsize(a, 100), ucs2_utf8size(a), ucs2_strncmp(a, c, 2), ucs2_strncmp(a, c, 3) > 0, ucs2_strncmp(c, a, 3) < 0); o("copied: %zd %zd", ucs2_strscpy(b, a, 8), ucs2_strscpy(b, a, 3)); o(" %lu %*phN %lu\n", ucs2_as_utf8(u, a, 20), 9, u, ucs2_as_utf8(u, a, 4));
}
