/* execve(2), execveat(2): what is refused, what is passed on, what is taken away. */
#include "more.h"
#define FILE_(n) "t4/" n
static const char *env0[] = { 0 };
static long tries(const char *p, const char **av, const char **ev) { return C3(execve, p, av, ev); }
/* in a child: its end, or the value of the call that came back, in 256ths */
static struct { const char *p; const char **av, **ev; long r; } *job_; static void does(void) { job_->r = tries(job_->p, job_->av, job_->ev); C1(exit_group, 255); }
static long run(const char *p, const char **av, const char **ev) { if (!job_) job_ = (void *)C6(mmap, 0, 4096, 3, 0x21, -1, 0); job_->p = p; job_->av = av; job_->ev = ev; job_->r = 0; long st = ends(untraced(does)); return job_->r ? job_->r : st & 127 ? 1000 + (st & 127) : st >> 8; }
#define RUN(p, ...) ({ const char *v_[] = { __VA_ARGS__, 0 }; run(p, v_, env0); })
static u8 head[64];
static void copy_head(const char *to, int at_, u8 with, long n) { long f = open_(say_at, 0); C3(read, f, head, 64); C1(close, f); if (at_ >= 0) head[at_] = with; f = C4(openat, -100, to, 0x241, 0755); C3(write, f, head, n); C1(close, f); }
static void refused(void) {
  C3(mkdirat, -100, "t4", 0755); make(FILE_("plain"), "nothing much\n", 0755); make(FILE_("empty"), "", 0755); make(FILE_("shut"), "#!/none\n", 0644);
  tell("no such, a directory, through a file, not to be run, nonsense, empty, no name, a bad place", 8, RUN(FILE_("none"), "a"), RUN("t4", "a"), RUN(FILE_("plain/x"), "a"), RUN(FILE_("shut"), "a"), RUN(FILE_("plain"), "a"), RUN(FILE_("empty"), "a"), RUN("", "a"), RUN((char *)8, "a"));
  static char longname[5000]; for (int i = 0; i < 4999; i++) longname[i] = 'a'; tell("a name too long", 1, RUN(longname, "a")); C3(symlinkat, "ring", -100, FILE_("ring")); tell("a ring of links", 1, RUN(FILE_("ring"), "a")); C3(unlinkat, -100, FILE_("ring"), 0);
  copy_head(FILE_("cut"), -1, 0, 40); long a = RUN(FILE_("cut"), "a"); copy_head(FILE_("cut"), 18, 0x3e, 64); long b = RUN(FILE_("cut"), "a"); copy_head(FILE_("cut"), 16, 1, 64); long c = RUN(FILE_("cut"), "a"); copy_head(FILE_("cut"), 56, 0, 64); long d = RUN(FILE_("cut"), "a"); copy_head(FILE_("cut"), 54, 7, 64); tell("of our own format, wrong: 40 bytes of it, another machine, not a program, no parts, parts of a wrong size", 5, a, b, c, d, RUN(FILE_("cut"), "a"));
  long f = C4(openat, -100, FILE_("cut"), 1, 0); a = RUN(FILE_("cut"), "a"); C1(close, f); tell("open to be written", 1, a); long m = C2(memfd_create, "m", 0); tell("a bad list, a bad word in it, a bad environment", 3, run(say_at, (void *)8, env0), ({ const char *v[] = { "a", (char *)8, 0 }; run(say_at, v, env0); }), ({ const char *v[] = { "a", "5", 0 }; run(say_at, v, (void *)8); })); C1(close, m);
}
static char big[140000]; static const char *lots[40001];
static void limits(void) {
  memset(big, 'x', 131072); big[131071] = 0; const char *v[] = { "say", "long", big, 0 }; tell("a word of 131071 letters", 1, run(say_at, v, env0)); big[131071] = 'x'; big[131072] = 0; tell("and one more", 1, run(say_at, v, env0)); lots[0] = "say"; lots[1] = "long"; for (int i = 2; i < 40000; i++) lots[i] = "0123456789"; tell("40000 words", 1, run(say_at, lots, env0)); const char *w[] = { "say", "long", 0 }; tell("40000 of the environment", 1, run(say_at, w, lots));
  big[100000] = 0; for (int i = 2; i < 40; i++) lots[i] = big; lots[40] = 0; tell("38 of 100000: beyond a quarter of the stack's limit", 1, run(say_at, lots, env0)); lots[12] = 0; tell("ten of them", 1, run(say_at, lots, env0)); struct { u64 cur, max; } l, was; C4(prlimit64, 0, 3, 0, &was); l = was; l.cur = 1 << 20; C4(prlimit64, 0, 3, &l, 0); tell("with a stack of 1 MiB: too many", 1, run(say_at, lots, env0)); lots[4] = 0; tell("two", 1, run(say_at, lots, env0)); C4(prlimit64, 0, 3, &was, 0);
  const char *none[] = { 0 }; tell("no words at all: one empty is given", 1, run(say_at, none, env0)); tell("no list at all", 1, run(say_at, 0, 0)); const char *e[] = { "A=1", "B=2", 0 }, *g[] = { "say", "args", "one", "", "three", 0 }; tell("words and environment", 1, run(say_at, g, e));
}
static char path_[400]; static char *join(const char *a, const char *b, const char *c) { char *t = path_; while (*a) *t++ = *a++; while (*b) *t++ = *b++; while (*c) *t++ = *c++; *t = 0; return path_; }
static void scripts(void) {
  make(FILE_("s1"), join("#!", say_at, "\n"), 0755); tell("a script", 1, RUN(FILE_("s1"), "zero", "one", "two")); make(FILE_("s2"), join("#! \t", say_at, " its own words \n"), 0755); tell("with words of its own", 1, RUN(FILE_("s2"), "zero", "one")); make(FILE_("s3"), join("#!", say_at, " 9"), 0755); tell("that end without a new line", 1, RUN(FILE_("s3"), "zero"));
  make(FILE_("s4"), "#!t4/s1 b\n", 0755); tell("by a script", 1, RUN(FILE_("s4"), "zero", "one")); make(FILE_("s5"), "#!t4/s4 c\n", 0755); make(FILE_("s6"), "#!t4/s5 d\n", 0755); make(FILE_("s7"), "#!t4/s6 e\n", 0755); make(FILE_("s8"), "#!t4/s7 f\n", 0755); tell("three, four, five, six deep", 4, RUN(FILE_("s5"), "0"), RUN(FILE_("s6"), "0"), RUN(FILE_("s7"), "0"), RUN(FILE_("s8"), "0"));
  make(FILE_("s9"), "#!t4/none\n", 0755); make(FILE_("s0"), "#!  \n", 0755); make(FILE_("sa"), "#!t4\n", 0755); make(FILE_("sb"), "#!t4/shut\n", 0755); static char l[400] = "#!"; for (int i = 2; i < 390; i++) l[i] = 'a'; make(FILE_("sc"), l, 0755); make(FILE_("sd"), "#!t4/s\0d", 0755); tell("none such, no name, a directory, not to be run, a name too long, a nought in it", 6, RUN(FILE_("s9"), "0"), RUN(FILE_("s0"), "0"), RUN(FILE_("sa"), "0"), RUN(FILE_("sb"), "0"), RUN(FILE_("sc"), "0"), RUN(FILE_("sd"), "0"));
}
static int fd_; static const char *at_name; static int at_flags; static const char *at_words[] = { "say", "31", 0 }; static void does_at(void) { long r = C5(execveat, fd_, at_name, at_words, env0, at_flags); C1(exit_group, r ? -r : 200); }
static long run_at(int fd, const char *n, int flags) { fd_ = fd; at_name = n; at_flags = flags; return ends(untraced(does_at)) >> 8; }
static void by_file(void) {
  long f = open_(say_at, 0), d = open_("t4", 0x4000), c = open_(say_at, 0x80000), z = open_(FILE_("s1"), 0x80000), y = open_(FILE_("s3"), 0); const char *p = say_at; for (const char *q = p; *q; q++) if (*q == '/') p = q + 1; long top = open_(say_at[0] == '/' ? "/" : ".", 0x4000);
  tell("by a descriptor (its end, or the error): it, no such, the flag forgotten, a wrong flag, one closed by it", 5, run_at(f, "", 0x1000), run_at(77, "", 0x1000), run_at(f, "", 0), run_at(f, "", 1), run_at(c, "", 0x1000)); tell("by a directory; a script there; a script by its descriptor, closed by it; not closed", 4, run_at(top, p, 0), run_at(d, "s3", 0), run_at(z, "", 0x1000), L(run_at(y, "", 0x1000)));
  C3(symlinkat, say_at[0] == '/' ? say_at : "../say", -100, FILE_("link")); tell("a link: followed, not to be followed", 2, run_at(d, "link", 0), run_at(d, "link", 0x100)); tell("only asked whether it may: it, one not to be run, nonsense", 3, run_at(f, "", 0x11000), run_at(d, "shut", 0x10000), run_at(d, "plain", 0x10000)); C1(close, f); C1(close, d); C1(close, c); C1(close, z); C1(close, y); C1(close, top); C3(unlinkat, -100, FILE_("link"), 0);
}
static u8 alt[16384]; static const char *state_words[] = { "say", "state", 0 };
static void prepared(void) { stack_t st = { alt, 0, sizeof alt }; C2(sigaltstack, &st, 0); note(SIGUSR1, 0); on(SIGUSR2, (void *)1, 0, 0); on(SIGPIPE, (void *)1, 0, 0); note(SIGALRM, 0); mask(0, P_(SIGUSR1) | P_(SIGRTMIN + 3), 0); me(SIGUSR1); struct { u64 a, b, c, d; } it = { 0, 0, 100, 0 }; C3(setitimer, 0, &it, 0); struct { u64 v; int signo, notify; u64 pad[6]; } e = { 0, SIGUSR1, 0 }; int id; C3(timer_create, 1, &e, &id); C3(close_range, 3, 100, 0); C1(dup, 0); C3(openat, -100, "t4", 0x84000); C3(fcntl, 0, 0, 7); C3(fcntl, 0, 1030, 9); C5(prctl, 15, "before", 0, 0, 0); C5(prctl, 4, 0, 0, 0, 0); }
static void passed_on(void) { prepared(); tries(say_at, state_words, env0); C1(exit_group, 99); }
static volatile int leader_waits; static void second(void *x) { nap(20); tries(say_at, state_words, env0); C1(exit_group, 98); }
static void third(void *x) { for (;;) nap(1000); }
static struct thread t1, t2, t3; static void by_thread(void) { C3(close_range, 3, 100, 0); start_thread(&t2, third, 0); start_thread(&t3, third, 0); start_thread(&t1, second, 0); for (;;) nap(1000); }
static void by_last(void) { C3(close_range, 3, 100, 0); start_thread(&t2, third, 0); start_thread(&t1, second, 0); C1(exit, 0); }
static void passed(void) {
  tell("what a new program keeps and what not", 1, ends(untraced(passed_on)) >> 8); long p = untraced(by_thread); tell("begun by a second thread: its number is the first's, its end", 1, ends(p) >> 8); tell("the first gone before", 1, ends(untraced(by_last)) >> 8);
  int f[2]; C2(pipe2, f, 0x80000); p = C5(clone, CLONE_VM | CLONE_VFORK | SIGCHLD, 0, 0, 0, 0); if (!p) { const char *v[] = { "say", "17", 0 }; tries(say_at, v, env0); C1(exit, 99); } int c1 = C3(fcntl, f[0], 1, 0); tell("from a child that shares our memory: its end, our descriptors stay", 2, ends(p) >> 8, L(c1)); C1(close, f[0]); C1(close, f[1]);
  C3(fchmodat, -100, FILE_("s3"), 06755); tell("a script that asks for its owner's rights", 1, RUN(FILE_("s3"), "0")); long n = 0; for (int i = 0; i < 40; i++) n += RUN(say_at, "say", "3"); tell("forty, one after another: their ends together", 1, n);
}
void execs(void) { refused(); limits(); scripts(); by_file(); passed(); static const char *all[] = { "plain", "empty", "shut", "cut", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "sa", "sb", "sc", "sd" }; long f = open_("t4", 0x4000), n = 0; for (int i = 0; i < 18; i++) n += C3(unlinkat, f, all[i], 0) == 0; C1(close, f); tell("taken away", 2, n, C3(unlinkat, -100, "t4", 0x200)); }
