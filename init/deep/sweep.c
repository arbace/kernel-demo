/* Every number a system call can have, by the 64-bit way in and by int 0x80, with four sets of arguments: what each refuses and how. Then the 32-bit calls that answer with structures, the structures told byte for byte. Ours. */
#include "abi.h"
static long *said; static int way, nr_, set_; static char *lo;
static long go(int w, long n, const long *a) { return w ? call32(n, a[0], a[1], a[2], a[3], a[4], a[5]) : call6(n, a[0], a[1], a[2], a[3], a[4], a[5]); }
static void one(void) {
  long f = sys(openat, AT, "/tmp/sweep", 2, 0); struct { struct ts i, v; } it = { { 0, 0 }, { 0, 400000000 } }; it.i.sec = 0; it.v.nsec = 400000; sys(setitimer, 0, &it, 0);
  long a[4][6] = { { -1, -1, -1, -1, -1, -1 }, { 0, 0, 0, 0, 0, 0 }, { f, L(lo), 8, 0, 0, 0 }, { AT, L(lo + 4096), L(lo), 64, 0, 0 } };
  said[1] = 1; said[0] = go(way, nr_, a[set_]); said[1] = 2;
}
static int left_out(int w, int n) {
  static const short a[2][16] = { { 56, 57, 58, 60, 231, 169, 62, 15, 234, 200, -1 }, { 1, 2, 120, 190, 252, 88, 37, 119, 173, 238, 270, -1 } };
  for (int i = 0; a[w][i] >= 0; i++) if (a[w][i] == n) return 1; return 0;
}
static void sweep(int w, int most) {
  way = w; said = (long *)sys(mmap, 0, 4096, 3, 0x21, -1, 0); lo = low(1 << 16); make("/tmp/sweep", "some text in a file"); cat2(lo + 4096, "/tmp/none", "");
  for (nr_ = 0; nr_ < most; nr_++) {
    if (left_out(w, nr_)) continue;
    s(w ? "int 0x80 number " : "syscall number "); num(nr_); put(':');
    for (set_ = 0; set_ < 4; set_++) {
      said[0] = said[1] = 0; long p = child(one), k = 0; int st = 0; put(' ');
      if (!UNTIL((k = sys(wait4, p, &st, 0x40000001, 0)) != 0, 1500)) { sys(kill, p, 9); sys(wait4, p, &st, 0x40000000, 0); s("held"); }
      else if (said[1] == 2) num(said[0]); else { put('('); how(st); put(')'); }
    }
    end();
  }
}
void part_sweep64(void) { sweep(0, 480); }
void part_sweep32(void) { sweep(1, 480); }

/* the 32-bit calls by their numbers in asm/unistd_32.h, what they write told as it lies in memory */
#define c32(n, ...) C32_(n, ##__VA_ARGS__, 0, 0, 0, 0, 0, 0)
#define C32_(n, a, b, c, d, e, f, ...) call32(n, L(a), L(b), L(c), L(d), L(e), L(f))
static void out(const char *w, long r, const void *p, int n) { s("32: "); s(w); s(": "); num(r); if (n) put(' '), bytes(p, n); end(); }
void part_compat(void) {
  char *b = low(1 << 16), *p = b + 32768, *q = b + 40960; u32 *u = (u32 *)b; make("/tmp/c32", "a file for the thirty-two bit calls"); cat2(p, "/tmp/c32", ""); cat2(q, "/tmp", "");
#define Z memset(b, 0, 4096)
  long f = c32(5, p, 2, 0); tell("32: opened", f >= 0);
  Z; out("stat", c32(106, p, b), b, 64); Z; out("lstat", c32(107, p, b), b, 64); Z; out("fstat", c32(108, f, b), b, 64); Z; out("stat64", c32(195, p, b), b, 96); Z; out("lstat64", c32(196, p, b), b, 96); Z; out("fstat64", c32(197, f, b), b, 96); Z; out("fstatat64", c32(300, AT, p, b, 0), b, 96);
  Z; out("statfs", c32(99, q, b), b, 64); Z; out("fstatfs", c32(100, f, b), b, 64); Z; out("statfs64", c32(268, q, 84, b), b, 84); Z; out("fstatfs64", c32(269, f, 84, b), b, 84); Z; out("ustat", c32(62, 0x16, b), b, 20);
  Z; out("newuname", c32(122, b), b, 65); Z; out("olduname", c32(59, b), b, 45); Z; out("uname", c32(109, b), b, 65); Z; out("sysinfo", c32(116, b), b, 64); Z; out("getrlimit", c32(76, 7, b), b, 8); Z; out("ugetrlimit", c32(191, 7, b), b, 8); Z; out("getrusage", c32(77, 0, b), b, 72); Z; out("prlimit64", c32(340, 0, 7, 0, b), b, 16);
  Z; out("times", c32(43, b), b, 16); Z; out("time", c32(13, b), b, 4); Z; out("gettimeofday", c32(78, b, b + 8), b, 16); Z; out("clock_gettime", c32(265, 0, b), b, 8); Z; out("clock_getres", c32(266, 1, b), b, 8); Z; out("clock_gettime64", c32(403, 1, b), b, 16);
  u[0] = 0; u[1] = 2000000; u[2] = u[3] = 7; out("nanosleep", c32(162, b, b + 8), b + 8, 8); u[0] = 0; u[1] = 2000000; out("clock_nanosleep", c32(267, 1, 0, b, b + 8), b + 8, 8); u[1] = 2000000000; out("nanosleep, too many", c32(162, b, 0), b, 0);
  u[0] = L(p); u[1] = 3; u[2] = L(p) + 4; u[3] = 4; out("writev", c32(146, f, b, 2), b, 0); c32(19, f, 0, 0); memset(b + 64, 0, 64); u[0] = L(b) + 64; u[1] = 5; u[2] = L(b) + 80; u[3] = 9; out("readv", c32(145, f, b, 2), b + 64, 32); out("preadv", c32(333, f, b, 2, 4, 0), b + 64, 32); out("preadv2", c32(378, f, b, 2, 2, 0, 0), b + 64, 32); out("pread64", c32(180, f, b + 64, 6, 10, 0), b + 64, 16); out("pwrite64", c32(181, f, p, 6, 30, 0), b, 0); out("pwritev", c32(334, f, b, 2, 50, 0), b, 0);
  u[0] = 9; u[1] = 0; out("_llseek", c32(140, f, 0, 12, b, 0), b, 8); out("lseek", c32(19, f, -3, 2), b, 0); out("truncate64", c32(193, p, 20, 0), b, 0); out("ftruncate64", c32(194, f, 33, 0), b, 0); out("truncate", c32(92, p, 30), b, 0); out("ftruncate", c32(93, f, 31), b, 0); out("fallocate", c32(324, f, 0, 0, 0, 100, 0), b, 0); out("fadvise64", c32(250, f, 0, 0, 100, 1), b, 0); out("fadvise64_64", c32(272, f, 0, 0, 100, 0, 1), b, 0); out("readahead", c32(225, f, 0, 0, 100), b, 0); out("sync_file_range", c32(314, f, 0, 0, 100, 0, 2), b, 0);
  long d = c32(5, "/proc/sys" == 0 ? 0 : (cat2(q, "/proc/sys", ""), q), 0x10000, 0); Z; out("getdents", c32(141, d, b, 300), b, 160); c32(19, d, 0, 0); Z; out("getdents64", c32(220, d, b, 300), b, 200); c32(19, d, 0, 0); Z; out("old readdir", c32(89, d, b, 1), b, 32); c32(6, d);
  u[0] = 1; u[1] = 0; u[2] = 0; out("select", c32(142, 1, 0, b, 0, b + 4), b, 12); u[0] = 0; u[1] = 0; out("pselect6", c32(308, 0, 0, 0, 0, b, 0), b, 8); u[0] = f; u[1] = 5; out("poll", c32(168, b, 1, 10), b, 8); u[2] = u[3] = 0; out("ppoll", c32(309, b, 1, b + 8, 0, 0), b, 16);
  u[0] = 10; u[1] = 0; memset(b + 16, 0, 64); u[4] = 1; u[5] = 0; u[6] = 0x10000000; u[7] = 0; u[8] = 0; out("rt_sigaction", c32(174, 10, b + 16, b + 48, 8), b + 48, 20); out("rt_sigaction asked", c32(174, 10, 0, b + 48, 8), b + 48, 20); u[4] = 1; u[5] = 0x200; u[6] = 0; u[7] = 0; out("sigaction", c32(67, 12, b + 16, b + 48), b + 48, 16); out("sigaction asked", c32(67, 12, 0, b + 48), b + 48, 16); out("signal", c32(48, 12, 1), b, 0);
  u[0] = 0x800; u[1] = 0; out("sigprocmask", c32(126, 0, b, b + 8), b + 8, 4); out("rt_sigprocmask", c32(175, 0, b, b + 8, 8), b + 8, 8); c32(48, 12, 0); c32(20); sys(kill, sys(getpid), 12); out("sigpending", c32(73, b + 8), b + 8, 4); out("rt_sigpending", c32(176, b + 8, 8), b + 8, 8); u[0] = 0x800; u[1] = 0; u[2] = 0; u[3] = 1000; memset(b + 64, 0, 128); out("rt_sigtimedwait", c32(177, b, b + 64, b + 8, 8), b + 64, 32); out("sgetmask", c32(68), b, 0); out("ssetmask", c32(69, 0), b, 0);
  Z; out("sigaltstack", c32(186, 0, b), b, 12); u[0] = 0; u[1] = 0; u[2] = 5; u[3] = 0; out("setitimer", c32(104, 0, b, b + 16), b + 16, 16); out("getitimer", c32(105, 0, b + 16), b + 16, 16); out("alarm", c32(27, 0), b, 0);
  Z; u[0] = 77; u[1] = 10; u[2] = 1; out("timer_create", c32(259, 1, b, b + 64), b + 64, 4); u[0] = 3; u[1] = 0; u[2] = 9; u[3] = 0; long t = u[16]; out("timer_settime", c32(260, t, 0, b, b + 32), b + 32, 16); out("timer_gettime", c32(261, t, b + 32), b + 32, 16); out("timer_getoverrun", c32(262, t), b, 0); out("timer_delete", c32(263, t), b, 0);
  long g = c32(322, 1, 0); u[0] = 0; u[1] = 0; u[2] = 7; u[3] = 0; out("timerfd_settime", c32(325, g, 0, b, b + 32), b + 32, 16); out("timerfd_gettime", c32(326, g, b + 32), b + 32, 16); c32(6, g);
  u[0] = 1000; u[1] = 2000; out("utime", c32(30, p, b), b, 0); u[0] = 11; u[1] = 12; u[2] = 13; u[3] = 14; out("utimes", c32(271, p, b), b, 0); out("futimesat", c32(299, AT, p, b), b, 0); out("utimensat", c32(320, AT, p, b, 0), b, 0); Z; c32(195, p, b); out("times then", 0, b + 64, 24);
  u[0] = 5; u[1] = 0; u[2] = 1000000; out("futex, time over", c32(240, b, 0, 5, b + 4, 0, 0), b, 0); out("futex, another value", c32(240, b, 0, 6, 0, 0, 0), b, 0); out("futex, none woken", c32(240, b, 1, 1), b, 0); u[4] = 0; u[5] = 0; out("robust list", c32(311, b + 16, 12), b, 0); Z; out("its place", c32(312, 0, b, b + 8), b + 4, 8);
  Z; *(u16 *)b = 1; out("fcntl lock", c32(55, f, 6, b), b, 16); Z; *(u16 *)b = 1; u[1] = 3; u[3] = 9; out("fcntl64 lock", c32(221, f, 13, b), b, 24); Z; *(u16 *)b = 1; out("fcntl64 asked", c32(221, f, 12, b), b, 24); Z; out("fcntl64 owner", c32(221, f, 16, b), b, 8);
  out("ipc: a set", c32(117, 2, 0, 2, 01600, 0, 0) >= 0, b, 0); { long id = c32(117, 2, 0, 2, 01600, 0, 0); Z; u[0] = L(b) + 64; out("ipc: its status", c32(117, 3, id, 0, 0x102, b, 0), b + 64, 64); *(u16 *)(b + 64) = 1; *(u16 *)(b + 66) = 3; *(u16 *)(b + 68) = 0; out("ipc: one more", c32(117, 1, id, 1, 0, b + 64, 0), b, 0); out("ipc: its value", c32(117, 3, id, 1, 12, b, 0), b, 0); out("semctl", c32(394, id, 1, 12, 0), b, 0); out("ipc: removed", c32(117, 3, id, 0, 0, b, 0), b, 0); }
  { long id = c32(117, 13, 0, 01600, 0, 0, 0); Z; u[0] = 4; cat2(b + 4, "word", ""); out("ipc: a message", c32(117, 11, id, 5, 0, b, 0), b, 0); Z; u[0] = L(b) + 64; out("ipc: taken", c32(117, 12, id, 20, 0, b, 0), b + 64, 12); Z; out("ipc: queue's status", c32(117, 14, id, 0x102, 0, b, 0), b, 88); out("msgctl", c32(402, id, 0x102, b), b, 88); out("ipc: removed", c32(117, 14, id, 0, 0, 0, 0), b, 0); }
  { long id = c32(117, 23, 0, 5000, 01600, 0, 0); Z; out("ipc: memory joined", c32(117, 21, id, 0, b, 0, 0), b, 0); *(char *)(u64)u[0] = 'x'; long w = u[0]; Z; out("ipc: its status", c32(117, 24, id, 0x102, 0, b, 0), b, 84); out("ipc: left", c32(117, 22, 0, 0, 0, w, 0), b, 0); Z; out("shmctl", c32(396, id, 0x102, b), b, 84); out("ipc: removed", c32(117, 24, id, 0, 0, 0, 0), b, 0); out("ipc: none such", c32(117, 99), b, 0); }
  Z; u[0] = 0; u[1] = 4; u[2] = 16; cat2(p + 100, "mq32", ""); long m = c32(277, p + 100, 0x42, 0600, b); u[4] = 9; out("mq_open", m >= 0, b, 0); out("mq_send", c32(279, m, p, 5, 3, 0), b, 0); Z; out("mq_getsetattr", c32(282, m, 0, b), b, 16); Z; out("mq_receive", c32(280, m, b, 16, b + 32, 0), b, 36); c32(6, m); out("mq_unlink", c32(278, p + 100), b, 0);
  Z; out("io_setup", c32(245, 4, b), b, 0); { long c = u[0]; Z; u[0] = 42; u[4] = 0 | 0; *(u16 *)(b + 16) = 0; u[5] = f; u[6] = L(b) + 512; u[8] = 9; u[128 + 100] = 0; u[200] = L(b); out("io_submit", c32(248, c, 1, b + 800), b, 0); memset(b + 600, 0, 40); out("io_getevents", c32(247, c, 1, 1, b + 600, 0), b + 600, 8); out("what was read", 0, b + 512, 12); out("io_destroy", c32(246, c), b, 0); }
  out("ids", c32(24) * 1000 + c32(47), b, 0); out("ids", c32(49) + c32(50), b, 0); out("setreuid16", c32(70, 0xffff, 0xffff), b, 0); out("setregid16", c32(71, 0xffff, 0xffff), b, 0); Z; out("getresuid16", c32(165, b, b + 2, b + 4), b, 6); out("getresgid16", c32(171, b, b + 2, b + 4), b, 6); out("getgroups16", c32(80, 0, 0), b, 0); *(u16 *)b = 7; *(u16 *)(b + 2) = 0xffff; out("setgroups16", c32(81, 2, b), b, 0); Z; out("getgroups16", c32(80, 4, b), b, 8); out("getgroups", c32(205, 4, b), b, 8); out("chown16", c32(182, p, 5, 0xffff), b, 0); out("lchown16", c32(16, p, 0xffff, 6), b, 0); out("fchown16", c32(95, f, 8, 9), b, 0); Z; c32(195, p, b); out("whose then", 0, b + 24, 8); out("setfsuid16", c32(138, 0xffff), b, 0); out("setfsgid16", c32(139, 0xffff), b, 0);
  out("setresuid16", c32(164, 5, 6, 0xffff), b, 0); out("setuid16", c32(23, 0), b, 0); Z; out("getresuid16", c32(165, b, b + 2, b + 4), b, 6); out("setresgid16", c32(170, 1, 2, 3), b, 0); out("setgid16", c32(46, 0), b, 0);
  Z; out("sched_rr_get_interval", c32(161, 0, b), b, 8); u[0] = 1; out("sched_setaffinity", c32(241, 0, 4, b), b, 0); Z; out("sched_getaffinity", c32(242, 0, 128, b), b, 8); Z; out("get_mempolicy", c32(275, b, 0, 0, 0, 0), b, 4); u[0] = 1; out("set_mempolicy", c32(276, 1, b, 32), b, 0); out("mbind", c32(274, L(b), 4096, 1, b, 32, 0), b, 0); out("nice", c32(34, 3), b, 0); out("getpriority", c32(96, 0, 0), b, 0);
  out("mmap2", (c32(192, 0x50000000, 8192, 3, 0x32, -1, 0) & 0xffffffff) == 0x50000000, b, 0); u[0] = 0x50004000; u[1] = 4096; u[2] = 3; u[3] = 0x32; u[4] = -1; u[5] = 0; out("old mmap", (c32(90, b) & 0xffffffff) == 0x50004000, b, 0); out("munmap", c32(91, 0x50000000, 8192), b, 0); u[0] = 0x50004000; u[1] = 4096; out("process_madvise", c32(440, -1, b, 1, 21, 0), b, 0); out("vmsplice", c32(316, f, b, 1, 0), b, 0);
  { long k = sys(getpid); u[0] = L(p); u[1] = 8; u[2] = L(b) + 64; u[3] = 8; memset(b + 64, 0, 16); out("process_vm_readv", c32(347, k, b + 8, 1, b, 1, 0), b + 64, 12); out("process_vm_writev", c32(348, k, b, 1, b + 8, 1, 0), b, 0); }
  c32(6, f);
}
