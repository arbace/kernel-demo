/* Bad addresses handed to the kernel: EFAULT, or a part; and tags in them, with and without the leave of prctl(2)'s PR_SET_TAGGED_ADDR_CTRL. */
#include "tries.h"
#include <linux/uio.h>
void copies(void) {
  u8 *p = PAGES(3, 3, 0x22); C3(mprotect, p + 4096, 4096, 0); C3(mprotect, p + 8192, 4096, 1); for (int i = 0; i < 4096; i++) p[i] = i;
  long f = C2(memfd_create, "b", 0), a, b; u64 bad[] = { 0, 16, (u64)p + 4096, 0xffff800080000000, ~0UL - 7, 1UL << 52, 1UL << 47 };
  for (int i = 0; i < 7; i++) {
    u64 q = bad[i]; s("address "); num(i); int fds[2] = { -1, -1 };
    tell(", write, read, uname, clock_gettime, sigaction, pipe2, getcwd, nanosleep, futex", 9, C4(pwrite64, f, q, 8, 0), C4(pread64, f, q, 8, 0), C1(uname, q), C2(clock_gettime, 1, q), C4(rt_sigaction, SIGUSR1, q, 0, 8), C2(pipe2, q, 0), C2(getcwd, q, 100),
         C2(nanosleep, q, 0), C6(futex, q, 0 | 128, 1, 0, 0, 0));
    C2(ftruncate, f, 0); C4(pwrite64, f, p, 64, 0);
  }
  C2(ftruncate, f, 0);
  tell("written from a page's last 100 and on", 1, C4(pwrite64, f, p + 3996, 300, 0)); tell("the file's length", 1, C3(lseek, f, 0, 2)); C4(pwrite64, f, p, 4096, 0);
  tell("read into a page's last 7 and on", 2, C4(pread64, f, p + 4089, 300, 0), L(p[4095])); tell("read into a page to be read only", 1, C4(pread64, f, p + 8192, 10, 0));
  struct iovec v[3] = { { p, 10 }, { p + 4096, 10 }, { p, 10 } }; tell("of three pieces the second is bad", 2, C4(pwritev, f, v, 3, 0), C4(preadv, f, v, 3, 0)); tell("the list itself is", 1, C4(pwritev, f, 16, 3, 0));
  int e[2]; C2(pipe2, e, 04000); tell("into a pipe from a page's last 3", 2, C3(write, e[1], p + 4093, 10), C3(read, e[0], p, 10));
  for (int off = 0; off < 17; off += 3) { a = C4(pwrite64, f, p + 4096 - off, 16, 0); s("the last "); num(off); tell(" bytes, 16 asked", 2, a, C4(pread64, f, p + 4096 - off, 16, 0)); }
  tell("a name from a page's last 4, no end in sight", 1, (p[4092] = p[4093] = p[4094] = p[4095] = 'x', C3(openat, -100, p + 4092, 0))); p[4095] = 0; tell("with an end", 1, C3(openat, -100, p + 4092, 0));
  u64 word = 1, tag = (u64)p | 0x2aUL << 56; int st = 0;
  tell("a tagged address without leave", 3, C4(pwrite64, f, tag, 8, 0), C4(pread64, f, tag, 8, 0), C1(uname, tag + 1024));
  tell("leave", 1, C5(prctl, PR_SET_TAGGED_ADDR_CTRL, 1, 0, 0, 0)); tell("with it", 3, C4(pwrite64, f, tag, 8, 0), C4(pread64, f, tag, 8, 0), C1(uname, tag + 1024));
  tell("a tagged address of nothing", 1, C4(pwrite64, f, tag + 4096, 8, 0)); tell("a kernel's stays one", 1, C4(pwrite64, f, 0xff00800080000000, 8, 0)); tell("mprotect, munmap by a tag", 2, C3(mprotect, tag, 4096, 3), C2(munmap, tag + 8192, 4096));
  tell("leave taken", 2, C5(prctl, PR_SET_TAGGED_ADDR_CTRL, 0, 0, 0, 0), C4(pwrite64, f, tag, 8, 0));
}
