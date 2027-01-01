/* What threads on several processors do to one another through the kernel's calls: locks and waiting, memory, names, files. Ours. */
#include "smp.h"
static long sum_; static u32 l_; static int m_[2];
static void at_(struct w *w) { w->r[0] = here(); }
void count(void) { there(); tell("processors", cpus); shown("/sys/devices/system/cpu/online"); shown("/sys/devices/system/cpu/present"); all(at_); each("runs on", 0); }

enum { LOCKS = 200000 };
static void locks_(struct w *w) { for (int i = 0; i < LOCKS; i++) { lock(&l_); sum_++; unlock(&l_); w->r[0]++; } }
/* the owner's lock (PI): the word holds the thread's number, the kernel hands it over */
static void owned(struct w *w) { u32 me = w->pid; for (int i = 0; i < LOCKS / 4; i++) { u32 c = 0; if (!__atomic_compare_exchange_n(&l_, &c, me, 0, __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE)) { long r; while ((r = futex(&l_, 6, 0, 0)) == -4 || r == -11) ; if (r) w->r[1]++; } sum_++; c = me; if (!__atomic_compare_exchange_n(&l_, &c, 0, 0, __ATOMIC_RELEASE, __ATOMIC_RELAXED) && futex(&l_, 7, 0)) w->r[1]++; w->r[0]++; } }
void locks(void) { there(); l_ = sum_ = 0; all(locks_); each("held the lock", 0); tell("under one lock, lost", total(0) - sum_); l_ = sum_ = 0; all(owned); each("held the owner's lock", 0); tell("under the owner's lock, lost, refused", total(0) - sum_, total(1)); tell("left in the word", l_); }

/* semaphores of System V: taken with undo, and by a thread that ends while it holds */
static long sem_;
static void sem_op(int n, int fl) { struct { u16 n; short op, fl; } o = { 0, n, fl }; while (sys(semop, sem_, &o, 1) == -4) ; }
static void lent_(struct w *w) { for (int i = 0; i < 20000; i++) { sem_op(-1, i & 1 ? 0x1000 : 0); sum_++; sem_op(1, i & 1 ? 0x1000 : 0); w->r[0]++; } }
static void keeps(void) { sem_op(-1, 0x1000); }                 /* (its undo gives it back) */
void lent(void) { there(); sum_ = 0; sem_ = sys(semget, 0, 1, 0600); tell("a semaphore", sem_ < 0 ? sem_ : 0, sys(semctl, sem_, 0, 16, 1)); all(lent_); each("held the semaphore", 0); tell("under the semaphore, lost", total(0) - sum_); for (int i = 0; i < 200; i++) { long p = child(keeps); int st = 0; sys(wait4, p, &st, 0, 0); } tell("after 200 that ended with it", sys(semctl, sem_, 0, 12, 0), sys(semctl, sem_, 0, 0, 0)); }

/* two that wake each other in turn, on two processors: by a futex, a pipe, an eventfd */
static u32 ball[MOST / 2]; static int fds[MOST][2]; static int how_;
static void turns_(struct w *w) {
  int p = w->me / 2, side = w->me & 1; if ((w->me | 1) >= W) return; u64 v = 1; char c = 1;
  for (int i = 0; i < 30000; i++) if (how_ == 0) { u32 b; while ((b = GET(ball + p)) % 2 != side) futex(ball + p, 0, b, 0); ADD(ball + p, 1); futex(ball + p, 1, 1); w->r[0]++; }
    else { long a = fds[w->me][0], b = fds[w->me ^ 1][1]; void *x = how_ == 1 ? (void *)&c : &v; int n = how_ == 1 ? 1 : 8; if (side) w->r[0] += sys(read, a, x, n) == n, sys(write, b, x, n); else sys(write, b, x, n), w->r[0] += sys(read, a, x, n) == n; if (how_ == 2 && v != 1) w->r[1]++; }
}
void turns(void) { there(); static const char *const n[] = { "by a futex", "by a pipe", "by an eventfd" }; for (how_ = 0; how_ < 3; how_++) { for (int i = 0; i < W; i++) if (how_ == 1) sys(pipe2, fds[i], 0); else if (how_ == 2) fds[i][0] = fds[i][1] = sys(eventfd2, 0, 0); memset(ball, 0, sizeof ball); all(turns_); each(n[how_], 0); tell("  wrong", total(1)); } }

/* many wait for one word; one is woken, the others are moved to the lock's queue */
static u32 bell;
static void crowd_(struct w *w) {
  for (int i = 0; i < 3000; i++) {
    if (w->me) { lock(&l_); u32 b = bell; sum_++; while (GET(&bell) == b) { unlock(&l_); futex(&bell, 0, b, 0); while (SWAP(&l_, 2)) futex(&l_, 0, 2, 0); } w->r[0]++; unlock(&l_); meet(m_); }
    else { for (;;) { lock(&l_); if (sum_ == W - 1) break; unlock(&l_); sys(sched_yield); } sum_ = 0; ADD(&bell, 1); futex(&bell, 4, 1, 1000, &l_, bell); unlock(&l_); futex(&l_, 1, 1); w->r[0]++; meet(m_); }
  }
}
void crowd(void) { there(); sum_ = l_ = bell = 0; m_[0] = m_[1] = 0; all(crowd_); each("rounds of the bell", 0); }

/* all but one write records into one pipe, the first reads: whole, and each writer's in its order */
struct rec { u32 from, n; u8 fill[56]; }; enum { RECS = 20000 };
static void pipes_(struct w *w) {
  struct rec r; if (w->me) { for (u32 i = 0; i < RECS; i++) { r.from = w->me; r.n = i; memset(r.fill, w->me * 31 + i, 56); w->r[0] += sys(write, fds[0][1], &r, 64) == 64; } return; }
  u32 next[MOST] = { 0 }; for (long k = 0; k < L(RECS) * (W - 1); k++) { long n = pull(fds[0][0], &r, 64); if (n != 64) { w->r[1]++; break; } if (r.from >= MOST || r.n != next[r.from]++) w->r[2]++; for (int j = 0; j < 56; j++) if (r.fill[j] != (u8)(r.from * 31 + r.n)) { w->r[3]++; break; } w->r[0]++; }
}
/* (the reader takes whatever comes: were it to wait for one writer's, the others could have filled the queue and that one never get in) */
static void letters_(struct w *w) { struct { long type; u32 n; u32 pad; } m; u32 next[MOST] = { 0 }; if (w->me) for (u32 i = 0; i < RECS / 4; i++) { m.type = w->me; m.n = i; w->r[0] += !sys(msgsnd, sem_, &m, 8, 0); } else for (long k = 0; k < L(RECS / 4) * (W - 1); k++) { long r = sys(msgrcv, sem_, &m, 8, 0, 0); w->r[0]++; if (r != 8 || m.type < 1 || m.type >= MOST || m.n != next[m.type]++) w->r[2]++; } }
void pipes(void) { there(); sys(pipe2, fds[0], 0); all(pipes_); each("records", 0); tell("short, out of order, mixed", total(1), total(2), total(3)); sem_ = sys(msgget, 0, 0600); all(letters_); each("letters", 0); tell("out of order", total(2)); tell("the queue gone", sys(msgctl, sem_, 0, 0)); }

/* numbers that every processor counts for itself and the kernel adds up */
static void numbers_(struct w *w) { char p[] = "/tmp/n/0"; p[7] += w->me; for (int i = 0; i < 400; i++) { long f = file(p, 0102); w->r[0] += sys(write, f, big, 40960) == 40960; sys(ftruncate, f, i & 1 ? 0 : 4096); sys(close, f); if (i & 1) sys(unlinkat, -100, p, 0); } }
static void room(const char *w) { long b[15] = { 0 }; long r = sys(statfs, "/tmp/n", b); tell(w, r, b[2], b[3], b[5], b[6]); }
void numbers(void) { there(); sys(mkdirat, -100, "/tmp/n", 0755); tell("a file system in memory", sys(mount, "n", "/tmp/n", "tmpfs", 0, "size=64m,nr_inodes=1000")); room("blocks, free, files, free, before"); all(numbers_); each("writes", 0); room("and after"); }

/* one page put anew in one place, on and on, while the others read there: 0 (not written yet) or as new as was said, never older. Older would be a translation some processor still held */
static u64 *volatile page_; static u64 said_; static int over;
static void mapped_(struct w *w) {
  if (!w->me) { for (u64 g = 1; g <= 20000; g++) { long r = sys(mmap, page_, 4096, 3, 0x32, -1, 0); if (r < 0) w->r[1]++; PUT(page_, g); PUT(&said_, g); w->r[0]++; } PUT(&over, 1); return; }
  while (!GET(&over)) { u64 g = GET(&said_), v = GET(page_); if (v && v < g) w->r[1]++; }
}
void mapped(void) { there(); over = said_ = 0; page_ = map(4096, 3); all(mapped_); tell("pages put anew", who[0].r[0]); tell("an old page seen, refused", total(1) - who[0].r[1], who[0].r[1]); }
/* a page made read-only: what stands there then stays, though the others go on writing (by the kernel's hand, so that a refusal is an answer and no signal) */
static void protected__(struct w *w) {
  if (!w->me) { for (int i = 0; i < 20000; i++) { if (sys(mprotect, page_, 4096, 1)) w->r[2]++; u64 a = GET(page_ + 1); for (int k = 0; k < 50; k++) if (GET(page_ + 1) != a) { w->r[1]++; break; } if (sys(mprotect, page_, 4096, 3)) w->r[2]++; w->r[0]++; } PUT(&over, 1); return; }
  while (!GET(&over)) { long r = sys(clock_gettime, 1, page_); if (r && r != -14) w->r[1]++; }
}
void protected_(void) { there(); over = 0; page_ = map(4096, 3); all(protected__); tell("times made read-only", who[0].r[0]); tell("changed all the same, refused, another error", who[0].r[1], who[0].r[2], total(1) - who[0].r[1]); }
/* all touch the same new pages first, at once; one throws them away between the rounds */
static u32 *many;
static void touched_(struct w *w) { for (int r = 0; r < 150; r++) { meet(m_); for (int i = 0; i < 512; i++) { int k = w->me & 1 ? 511 - i : i; ADD(many + k * 1024 + 5, 1); } meet(m_); if (!w->me) { for (int i = 0; i < 512; i++) w->r[0] += many[i * 1024 + 5]; w->r[1] |= sys(madvise, many, 512 * 4096, 4); } } }
void touched(void) { there(); m_[0] = m_[1] = 0; many = map(512 * 4096, 3); all(touched_); tell("touched together, lost, thrown away", 150L * 512 * W - who[0].r[0], who[0].r[1]); }

/* of all that make, name, link, take away one thing, one alone has done it */
static void names_(struct w *w) {
  for (int i = 0; i < 4000; i++) { char me[] = "/tmp/m/a0"; me[8] += w->me; meet(m_);
#define ONE(k, e) ({ long r = (e); if (r >= 0) w->r[k]++; r; })
    long f = ONE(0, file("/tmp/m/x", 0301)); if (f >= 0) sys(close, f); meet(m_); ONE(1, sys(renameat2, -100, "/tmp/m/x", -100, me, 0)); meet(m_); ONE(2, sys(mkdirat, -100, "/tmp/m/d", 0755)); if (sys(linkat, -100, me, -100, "/tmp/m/y", 0) >= 0) w->r[3]++; meet(m_); ONE(4, sys(unlinkat, -100, "/tmp/m/d", 0x200)); ONE(5, sys(unlinkat, -100, "/tmp/m/y", 0)); ONE(6, sys(unlinkat, -100, me, 0)); }
}
void names(void) { there(); m_[0] = m_[1] = 0; sys(mkdirat, -100, "/tmp/m", 0755); all(names_); tell("rounds", 4000); tell("made, renamed, a directory made, linked, the directory gone, the link gone, the name gone", total(0), total(1), total(2), total(3), total(4), total(5), total(6)); tell("the place is empty", sys(unlinkat, -100, "/tmp/m", 0x200)); }
/* all write at the end of one file */
static void ends_(struct w *w) { long f = file("/tmp/e", 02001 | 0100); for (u32 i = 0; i < 5000; i++) { u32 r[4] = { w->me, i, ~i, 7 }; w->r[0] += sys(write, f, r, 16) == 16; } sys(close, f); }
void ends(void) { there(); all(ends_); each("written at the end", 0); long f = file("/tmp/e", 0), k = 0, bad = 0; u32 r[4], next[MOST] = { 0 }; while (sys(read, f, r, 16) == 16) { k++; if (r[0] >= MOST || r[1] != next[r[0]]++ || r[2] != ~r[1] || r[3] != 7) bad++; } tell("read again, lost, out of order", k - 5000L * W, bad); sys(close, f); sys(unlinkat, -100, "/tmp/e", 0); }

/* two directories change places while the others look a name up in them: there always, and one of the two */
static void swapped_(struct w *w) {
  if (!w->me) { for (int i = 0; i < 20000; i++) w->r[0] += !sys(renameat2, -100, "/tmp/s/a", -100, "/tmp/s/b", 2); PUT(&over, 1); return; }
  while (!GET(&over)) { char c = 0; long f = file("/tmp/s/a/f", 0); if (f < 0) { w->r[1]++; continue; } if (sys(read, f, &c, 1) != 1 || (c != 'a' && c != 'b')) w->r[2]++; sys(close, f); }
}
void swapped(void) { there(); over = 0; sys(mkdirat, -100, "/tmp/s", 0755); sys(mkdirat, -100, "/tmp/s/a", 0755); sys(mkdirat, -100, "/tmp/s/b", 0755); sys(close, file("/tmp/s/a/f", 0101)); sys(close, file("/tmp/s/b/f", 0101)); tell("two names", say("/tmp/s/a/f", "a"), say("/tmp/s/b/f", "b")); all(swapped_); tell("changed places", who[0].r[0]); tell("not found, neither", total(1), total(2)); }
/* one number stands for two files in turn while the others read by it */
static long A_, B_, X_;
static void opened_(struct w *w) {
  if (!w->me) { for (int i = 0; i < 40000; i++) { w->r[0] += sys(dup3, i & 1 ? A_ : B_, X_, 0) == X_; if (i % 1000 == 0) { long h = sys(fcntl, A_, 0, 100 + i / 100); sys(close, h); } } PUT(&over, 1); return; }      /* (now and then a high number: the table grows) */
  while (!GET(&over)) { char c[8] = { 0 }; long r = sys(pread64, X_, c, 8, 0); if (r != 8) w->r[1]++; for (int i = 1; i < 8; i++) if (c[i] != c[0]) { w->r[2]++; break; } if (c[0] != 'A' && c[0] != 'B') w->r[2]++; }
}
void opened(void) { there(); over = 0; sys(close, file("/tmp/A", 0101)); sys(close, file("/tmp/B", 0101)); say("/tmp/A", "AAAAAAAA"); say("/tmp/B", "BBBBBBBB"); A_ = file("/tmp/A", 0); B_ = file("/tmp/B", 0); X_ = sys(fcntl, A_, 0, 60); all(opened_); tell("put in the other's place", who[0].r[0]); tell("not read, mixed", total(1), total(2)); }
/* files of the kernel's own read while what they speak of comes and goes */
static void looked_(struct w *w) {
  char b[4096]; if (!w->me) { for (int i = 0; i < 1500; i++) { long p = sys(clone, CHLD, 0, 0, 0, 0); if (!p) { sys(exit_group, 0); for (;;) ; } int st = 1; w->r[0] += sys(wait4, p, &st, 0, 0) == p && !st; } PUT(&over, 1); return; }
  while (!GET(&over)) { long d = file("/proc", 0200000), n; while ((n = sys(getdents64, d, b, sizeof b)) > 0) ; if (n) w->r[1]++; sys(close, d); long f = file("/proc/self/maps", 0); if (f < 0 || sys(read, f, b, sizeof b) <= 0) w->r[1]++; sys(close, f); }
}
void looked(void) { there(); over = 0; all(looked_); tell("came and went under the readers' eyes", who[0].r[0]); tell("not read", total(1)); }
