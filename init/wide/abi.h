/* What the wide program needs of Linux on x86-64, without a libc and without a header: the numbers are those of the manual pages (section 2)
 * and of the processor's manual. Of our own writing. */
typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef short i16; typedef int i32; typedef long i64;
enum {
  N_read = 0, N_write = 1, N_close = 3, N_stat = 4, N_fstat = 5, N_lstat = 6, N_poll = 7, N_lseek = 8, N_mmap = 9, N_mprotect = 10, N_munmap = 11, N_brk = 12,
  N_rt_sigaction = 13, N_rt_sigprocmask = 14, N_ioctl = 16, N_pread = 17, N_pwrite = 18, N_readv = 19, N_writev = 20, N_access = 21, N_pipe = 22, N_select = 23,
  N_sched_yield = 24, N_mremap = 25, N_msync = 26, N_mincore = 27, N_madvise = 28, N_dup = 32, N_dup2 = 33, N_pause = 34, N_nanosleep = 35, N_getitimer = 36,
  N_alarm = 37, N_setitimer = 38, N_getpid = 39, N_sendfile = 40, N_socket = 41, N_clone = 56, N_fork = 57, N_vfork = 58, N_execve = 59, N_exit = 60, N_wait4 = 61,
  N_kill = 62, N_uname = 63, N_fcntl = 72, N_flock = 73, N_fsync = 74, N_fdatasync = 75, N_truncate = 76, N_ftruncate = 77, N_getdents = 78, N_getcwd = 79,
  N_chdir = 80, N_fchdir = 81, N_rename = 82, N_mkdir = 83, N_rmdir = 84, N_creat = 85, N_link = 86, N_unlink = 87, N_symlink = 88, N_readlink = 89, N_chmod = 90,
  N_fchmod = 91, N_chown = 92, N_fchown = 93, N_lchown = 94, N_umask = 95, N_gettimeofday = 96, N_getrlimit = 97, N_getrusage = 98, N_sysinfo = 99, N_times = 100,
  N_ptrace = 101, N_getuid = 102, N_syslog = 103, N_getgid = 104, N_setuid = 105, N_setgid = 106, N_geteuid = 107, N_getegid = 108, N_setpgid = 109, N_getppid = 110,
  N_setsid = 112, N_setreuid = 113, N_setregid = 114, N_getgroups = 115, N_setgroups = 116, N_setresuid = 117, N_getresuid = 118, N_setresgid = 119,
  N_getresgid = 120, N_getpgid = 121, N_setfsuid = 122, N_setfsgid = 123, N_getsid = 124, N_capget = 125, N_capset = 126, N_rt_sigpending = 127,
  N_rt_sigtimedwait = 128, N_rt_sigqueueinfo = 129, N_rt_sigsuspend = 130, N_sigaltstack = 131, N_mknod = 133, N_personality = 135, N_ustat = 136, N_statfs = 137,
  N_fstatfs = 138, N_sysfs = 139, N_getpriority = 140, N_setpriority = 141, N_sched_setparam = 142, N_sched_getparam = 143, N_sched_setscheduler = 144,
  N_sched_getscheduler = 145, N_sched_max = 146, N_sched_min = 147, N_sched_rr_interval = 148, N_mlock = 149, N_munlock = 150, N_mlockall = 151, N_munlockall = 152,
  N_vhangup = 153, N_modify_ldt = 154, N_pivot_root = 155, N_prctl = 157, N_arch_prctl = 158, N_adjtimex = 159, N_setrlimit = 160, N_chroot = 161, N_sync = 162,
  N_settimeofday = 164, N_mount = 165, N_umount2 = 166, N_reboot = 169, N_sethostname = 170, N_iopl = 172, N_ioperm = 173, N_gettid = 186, N_readahead = 187, N_setxattr = 188,
  N_lsetxattr = 189, N_fsetxattr = 190, N_getxattr = 191, N_lgetxattr = 192, N_fgetxattr = 193, N_listxattr = 194, N_llistxattr = 195, N_flistxattr = 196,
  N_removexattr = 197, N_lremovexattr = 198, N_fremovexattr = 199, N_tkill = 200, N_time = 201, N_futex = 202, N_sched_setaffinity = 203, N_sched_getaffinity = 204,
  N_epoll_create = 213, N_remap_file_pages = 216, N_getdents64 = 217, N_set_tid_address = 218, N_restart_syscall = 219, N_timer_create = 222, N_timer_settime = 223,
  N_timer_gettime = 224, N_timer_getoverrun = 225, N_timer_delete = 226, N_clock_settime = 227, N_clock_gettime = 228, N_clock_getres = 229, N_clock_nanosleep = 230,
  N_exit_group = 231, N_epoll_wait = 232, N_epoll_ctl = 233, N_tgkill = 234, N_utimes = 235, N_waitid = 247, N_ioprio_set = 251, N_ioprio_get = 252, N_openat = 257,
  N_mknodat = 259, N_fchownat = 260, N_newfstatat = 262, N_unlinkat = 263, N_renameat = 264, N_linkat = 265, N_fchmodat = 268, N_pselect6 = 270, N_ppoll = 271,
  N_unshare = 272, N_set_robust_list = 273, N_get_robust_list = 274, N_splice = 275, N_tee = 276, N_sync_file_range = 277, N_vmsplice = 278, N_utimensat = 280,
  N_epoll_pwait = 281, N_eventfd = 284, N_fallocate = 285, N_timerfd_settime = 286, N_timerfd_gettime = 287, N_eventfd2 = 290, N_epoll_create1 = 291, N_dup3 = 292,
  N_pipe2 = 293, N_preadv = 295, N_pwritev = 296, N_rt_tgsigqueueinfo = 297, N_perf_event_open = 298, N_prlimit = 302, N_name_to_handle_at = 303,
  N_open_by_handle_at = 304, N_clock_adjtime = 305, N_syncfs = 306, N_setns = 308, N_getcpu = 309, N_process_vm_readv = 310, N_process_vm_writev = 311, N_kcmp = 312, N_finit_module = 313,
  N_sched_setattr = 314, N_sched_getattr = 315, N_renameat2 = 316, N_getrandom = 318, N_memfd_create = 319, N_execveat = 322, N_membarrier = 324, N_mlock2 = 325,
  N_copy_file_range = 326, N_preadv2 = 327, N_pwritev2 = 328, N_pkey_mprotect = 329, N_pkey_alloc = 330, N_pkey_free = 331, N_statx = 332, N_timerfd_create = 283,
  N_pidfd_send_signal = 424, N_open_tree = 428, N_move_mount = 429, N_fsopen = 430, N_fsconfig = 431, N_fsmount = 432, N_fspick = 433, N_pidfd_open = 434,
  N_clone3 = 435, N_close_range = 436, N_openat2 = 437, N_pidfd_getfd = 438, N_faccessat2 = 439, N_process_madvise = 440, N_epoll_pwait2 = 441,
  N_mount_setattr = 442, N_process_mrelease = 448, N_futex_waitv = 449, N_cachestat = 451, N_fchmodat2 = 452, N_futex_wake = 454, N_futex_wait = 455,
  N_futex_requeue = 456, N_statmount = 457, N_listmount = 458, N_setxattrat = 463, N_getxattrat = 464, N_listxattrat = 465, N_removexattrat = 466, N_open_tree_attr = 467 };
static inline i64 call6(i64 n, i64 a, i64 b, i64 c, i64 d, i64 e, i64 f)
{
	i64 r;
	register i64 r10 __asm__("r10") = d;
	register i64 r8 __asm__("r8") = e;
	register i64 r9 __asm__("r9") = f;
	__asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
	return r;
}
#define L(x) ((i64)(x))
#define S7_(n, a, b, c, d, e, f, ...) call6(N_##n, L(a), L(b), L(c), L(d), L(e), L(f))
/* sys(name, arguments...), the ones not given 0 */
#define sys(...) S7_(__VA_ARGS__, 0, 0, 0, 0, 0, 0, 0)
#define LEN(a) (sizeof(a) / sizeof *(a))
#define UNUSED __attribute__((unused))
#define WORD(p) (*(volatile u32 *)(p))

void *memset(void *p, int v, u64 n);
void *memcpy(void *p, const void *q, u64 n);
int same(const void *p, const void *q, u64 n);
u64 length(const char *p);
/* one line at a time, each one write */
void put(char c);
void s(const char *p);
void end(void);
void num(i64 v);
void hex(u64 v);
void told_(const char *w, int n, const i64 *a);
/* tell("words", a, b, ...): the words, then each number, from the first to the last */
#define tell(w, ...) do { i64 a_[] = { __VA_ARGS__ }; told_(w, LEN(a_), a_); } while (0)
/* 1 for a descriptor, else the error */
static inline i64 ok(i64 v) { return v >= 0 ? 1 : v; }

typedef struct { i64 sec, nsec; } ts_t;
#define MS 1000000L
static inline ts_t ms(i64 n) { ts_t t = { n / 1000, n % 1000 * MS }; return t; }
void nap(i64 n);
i64 now_ms(void);
i64 ns_of(int clock);
/* waits at most N ms for C; 1 if it came */
#define UNTIL(c, n) ({ i64 t_ = now_ms() + (n); int c_; while (!(c_ = !!(c)) && now_ms() < t_) nap(2); c_; })

enum { HUP = 1, INT = 2, QUIT = 3, ILL = 4, TRAP = 5, ABRT = 6, BUS = 7, FPE = 8, KILL = 9, USR1 = 10, SEGV = 11, USR2 = 12, PIPE = 13, ALRM = 14, TERM = 15, CHLD = 17, CONT = 18,
       STOP = 19, TSTP = 20, TTIN = 21, TTOU = 22, XCPU = 24, XFSZ = 25, WINCH = 28, IO = 29, SYS = 31 };
typedef struct { i32 signo, err, code, pad; union { u64 addr; struct { i32 pid, uid; i64 value; }; struct { i64 band; i32 fd; }; }; u64 rest[12]; } info_t;
/* the machine's state as a handler sees it: r8-r15, di, si, bp, bx, dx, ax, cx, sp, ip, flags, the segments, error, trap, the old mask, cr2 */
typedef struct { u64 flags; void *link; u64 stack[3]; u64 r[23]; u8 *fp; u64 pad[8]; u64 mask; } ctx_t;
enum { R8, R9, R10, R11, R12, R13, R14, R15, DI, SI, BP, BX, DX, AX, CX, SP, IP, FL, CSX, ERR, TRAPNO, OLDMASK, CR2 };
struct act { void *f; u64 flags; void *restorer; u64 mask; };
enum { SIGINFO = 4, NOCLDWAIT = 2, ONSTACK = 0x08000000, RESTART = 0x10000000, NODEFER = 0x40000000, RESETHAND = (int)0x80000000 };
#define BIT(sig) (1UL << ((sig) - 1))
i64 on(int sig, void *h, u64 flags);
i64 mask(int how, u64 m);
i64 me(int sig);
/* came() is the common handler: how often, the last signal, its code and value */
extern volatile int came, came_sig, came_code; extern volatile i64 came_value;
void comes(int sig, info_t *i, void *c);
i64 take(u64 m, info_t *i, i64 lim);

enum { RDONLY = 0, WRONLY = 1, RDWR = 2, CREAT = 0100, EXCL = 0200, NOCTTY = 0400, TRUNC = 01000, APPEND = 02000, NONBLOCK = 04000, DIRECT = 040000, DIRECTORY = 0200000, PATH = 010000000 };
i64 file(const char *p, int how);
i64 shut(i64 f);
i64 say(const char *p, const char *w);
extern char text[1 << 16];
i64 read_all(const char *p);
i64 times(const char *w);              /* how often W stands in TEXT */
char *number_in(char *p, i64 n);       /* N's digits at P; the place behind them */
const char *of(i64 pid, const char *w);/* "/proc/PID/W" */
void *map(u64 size, int prot);
int is_bad(const void *p);

i64 child(void (*f)(void));
i64 state(i64 p, int how);             /* the state a child has come to, or -999 after three seconds */
void how(i64 st);
void end_of(const char *w, i64 st);
void done(int code) __attribute__((noreturn));
/* a thread: F(X) on a stack of its own; its number goes to 0 when it is gone, the word a futex(2) waits on */
struct thread { i32 id; i64 made, result; i64 (*f)(i64); i64 x; u8 stack[16384] __attribute__((aligned(16))); };
i64 start_thread(struct thread *t, i64 (*f)(i64), i64 x);
int gone(struct thread *t);            /* whether it ended within ten seconds */
