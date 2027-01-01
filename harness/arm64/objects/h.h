/* Our own writing: what the harnesses of single arm64 units share (bin/arm64-objects): numbers from a fixed seed, a sum over what a unit answers, and printf (Arbace's a64/stdio.h). */
#include <stdio.h>
typedef unsigned long ul; typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef _Bool bool;
static ul seed = 88172645463325252ul;
static ul rnd(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed; }
static ul some(int k) { ul v = rnd(); switch (k % 5) { case 0: return v; case 1: return v >> (v & 63); case 2: return v & 0xff; case 3: return ~(v & 0xfff); default: return 1ul << (v & 63); } }
static ul sum = 14695981039346656037ul;
static void add(ul v) { sum = (sum ^ v) * 1099511628211ul; sum ^= sum >> 29; }
static void adds(const void *p, ul n) { for (const u8 *b = p; n--;) add(*b++); }
static void said(const char *what) { printf("%s %016lx\n", what, sum); }
