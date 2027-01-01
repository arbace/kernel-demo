/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
/* A module of the demo's own, for the guest only: it calls what the kernel offers to modules and nothing in the image itself calls, or only in machines we have not, and tells the answers. /proc/deep: a name written runs that test, what is read then is its report. Ours. */
#include "inner.h"
#include <linux/proc_fs.h>
#include <linux/platform_device.h>
static char *said; static size_t saidn; enum { ROOM = 1 << 18 }; 
struct device *here; static struct platform_device *pd;
void o(const char *f, ...) { va_list a; va_start(a, f); saidn += vscnprintf(said + saidn, ROOM - saidn, f, a); va_end(a); }
u32 sum(const void *p, size_t n) { const u8 *q = p; u32 h = 2166136261u; while (n--) h = (h ^ *q++) * 16777619u; return h; }
void hx(const char *w, const void *p, size_t n) { if (n <= 64) o("%s: %*phN\n", w, (int)n, p); else o("%s: sum %08x of %zu\n", w, sum(p, n), n); }
void fill(void *p, size_t n, u32 seed) { u8 *q = p; while (n--) { seed = seed * 1103515245u + 12345; *q++ = seed >> 16; } }
#define D(n) void t_##n(void);
TESTS(D) APART(D)
static const struct { const char *n; void (*f)(void); } all[] = {
#define R(n) { #n, t_##n },
  APART(R) TESTS(R) };
#define C(n) + 1
enum { FIRST = 0 APART(C) };
T(warns) { int n = said == NULL; WARN(!n, "deep: warned of %d\n", 5); WARN_ON(!n); o("%d\n", WARN_ON_ONCE(!n)); }
T(falls) { o("falls\n"); BUG(); }
static ssize_t w_(struct file *f, const char __user *b, size_t n, loff_t *p) { char s[32] = ""; if (n > 31 || copy_from_user(s, b, n)) return -EINVAL; strim(s); for (int i = 0; i < ARRAY_SIZE(all); i++) if (!strcmp(s, all[i].n)) { saidn = 0; all[i].f(); return n; } return -ENOENT; }
static ssize_t r_(struct file *f, char __user *b, size_t n, loff_t *p) { if (!*p && !saidn) { for (int i = FIRST; i < ARRAY_SIZE(all); i++) o("%s\n", all[i].n); } return simple_read_from_buffer(b, n, p, said, saidn); }
static const struct proc_ops ops = { .proc_read = r_, .proc_write = w_, .proc_lseek = default_llseek };
static int __init in_(void) { said = vzalloc(ROOM); if (!said) return -ENOMEM; pd = platform_device_register_simple("deep", -1, NULL, 0); if (IS_ERR(pd)) return PTR_ERR(pd); here = &pd->dev; proc_create("deep", 0600, NULL, &ops); return 0; }
static void __exit out_(void) { remove_proc_entry("deep", NULL); platform_device_unregister(pd); vfree(said); }
module_init(in_); module_exit(out_); MODULE_LICENSE("Dual MIT/GPL"); MODULE_IMPORT_NS("CRYPTO_INTERNAL"); MODULE_DESCRIPTION("the demo's calls from within");
