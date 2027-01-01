/* What the parts of init/deep share: Linux's calls without a libc (their numbers and structures from the kernel's uapi headers, which the build is given and nothing here copies), and lines on the console. Ours.
   A line says what a call answered. What must vary from start to start (an address, a time, a count of the machine's) is judged by its shape alone: bin/lib/judge_deep.py learns from several starts of C's kernel which words vary. */
#include <asm/unistd_64.h>
#include <linux/types.h>
typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
typedef long i64;
static inline long call6(long n, long a, long b, long c, long d, long e, long f) {
  register long r10 asm("r10") = d, r8 asm("r8") = e, r9 asm("r9") = f; long r;
  asm volatile("syscall" : "=a"(r) : "0"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory", "cc");
  return r;
}
/* int 0x80: the 32-bit calls, whose arguments must lie below 4 GiB (low) */
static inline long call32(long n, long a, long b, long c, long d, long e, long f) {
  int r;
  asm volatile("push %%rbp\n mov %7, %%ebp\n int $0x80\n pop %%rbp" : "=a"(r) : "0"((int)n), "b"((int)a), "c"((int)b), "d"((int)c), "S"((int)d), "D"((int)e), "m"(*(int[]){ (int)f }) : "r8", "r9", "r10", "r11", "memory", "cc");
  return r;
}
#define L(x) ((long)(x))
#define PICK(a0, a, b, c, d, e, f, name, ...) name
#define C_0(n) call6(__NR_##n, 0, 0, 0, 0, 0, 0)
#define C_1(n, a) call6(__NR_##n, L(a), 0, 0, 0, 0, 0)
#define C_2(n, a, b) call6(__NR_##n, L(a), L(b), 0, 0, 0, 0)
#define C_3(n, a, b, c) call6(__NR_##n, L(a), L(b), L(c), 0, 0, 0)
#define C_4(n, a, b, c, d) call6(__NR_##n, L(a), L(b), L(c), L(d), 0, 0)
#define C_5(n, a, b, c, d, e) call6(__NR_##n, L(a), L(b), L(c), L(d), L(e), 0)
#define C_6(n, a, b, c, d, e, f) call6(__NR_##n, L(a), L(b), L(c), L(d), L(e), L(f))
#define sys(...) PICK(__VA_ARGS__, C_6, C_5, C_4, C_3, C_2, C_1, C_0)(__VA_ARGS__)
#define AT -100

void *memset(void *p, int v, u64 n); void *memcpy(void *p, const void *q, u64 n); int memcmp(const void *p, const void *q, u64 n); void *memmove(void *p, const void *q, u64 n);
u64 len(const char *p);
int eq(const char *a, const char *b);
int begins(const char *a, const char *w);
const char *find(const char *hay, const char *w);
/* one line at a time, each process its own */
extern char line[4096]; extern int at, quiet;   /* quiet: nothing is told, the part is only work */
void put(char c); void s(const char *p); void sn(const char *p, u64 n); void end(void); void num(long v); void hex(u64 v); void bytes(const void *p, u64 n);
void told_(const char *w, int n, const long *a);
#define tell(w, ...) ({ long a_[] = { __VA_ARGS__ }; told_(w, sizeof a_ / sizeof *a_, a_); })
/* files: text holds what was read last */
extern char text[1 << 20]; extern long textn;
long rd(const char *p);                       /* the file into text */
long wr(const char *p, const char *w);        /* one write, its answer */
long wrn(const char *p, const void *w, u64 n);
void show(const char *p);                     /* `p: text`, its lines joined by | */
void shown(const char *p, long limit);
void set(const char *p, const char *w);       /* `p < w: answer, then the text` */
void sets(const char *p, const char *w);      /* the same, and what stood there put back */
long make(const char *p, const char *w);      /* a file with this text, 0644 */
char *cat2(char *to, const char *a, const char *b); char *cat3(char *to, const char *a, const char *b, const char *c); char *dec(char *to, long v);
void walk(const char *dir, int depth, void (*f)(const char *path, int type));   /* names sorted */
void fdinfo(const char *w, int fd);             /* but the number of its inode */
int lines_of(char *t, char **l, int most);    /* cuts t into lines */
struct ts { long sec, nsec; };
struct ts msec(long n); void nap(long n); long now(void);     /* now: monotonic ms */
#define UNTIL(c, n) ({ long t_ = now() + (n); int c_; while (!(c_ = !!(c)) && now() < t_) nap(3); c_; })
struct act { void *f; u64 flags; void *restorer; u64 mask; };
long on(int sig, void *h, u64 flags); long mask(int how, u64 m);
long child(void (*f)(void)); long state(long p, int how); void how(long st); void end_of(const char *w, long st);
long start_child(void); /* fork */
void *map(u64 size); void *low(u64 size);      /* zeroed memory; low: below 4 GiB */
long mounted(const char *what, const char *dir, const char *type, u64 flags, const char *data);
void thread(void (*f)(void *), void *a);       /* a thread with a stack of its own; ends itself by sys(exit, 0) */
long module(const char *name);                /* /mods/name.ko */
long bpf_(int cmd, void *attr, u64 n);
