/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
/* What the parts of the module share. Ours. */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/string.h>
#include <linux/mm.h>
#include <linux/fs.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/mman.h>
#include <linux/file.h>
#include <linux/namei.h>
void o(const char *f, ...) __printf(1, 2);
void hx(const char *w, const void *p, size_t n);
u32 sum(const void *p, size_t n);
void fill(void *p, size_t n, u32 seed);
extern struct device *here;
/* those that end the machine or stain it: called by name, not listed */
#define APART(X) X(warns) X(falls) X(disk0) X(disksum) X(diskip) X(diskpoll) X(diskkeys) X(diskforgets) X(diskmany) X(diskgone) X(hold) X(let) X(spoil) X(queues)
#define TESTS(X) X(text) X(numbers) X(bits) X(fifos) X(pools) X(pieces) X(maples) X(arrays) X(radix) X(heaps) X(digests) X(ciphers) X(bignums) X(names16) X(search) X(lists) X(shrink) X(iters) X(moder) X(ports) X(works) X(kthreads) X(rcu) X(srcu) X(locks) X(padat) X(params) X(rest) X(debugs) X(pages) X(maps) X(slabs) X(inodes) X(irqs) X(places) X(quality) X(prints) X(times) X(notes) X(gups) X(nls) X(acls) X(bios) X(folios) X(vfs) X(leases) X(tiers) X(balloons) X(perfs) X(seqs) X(super) X(dentries) X(cgroups) X(trees)
#define T(n) void t_##n(void); void t_##n(void)
