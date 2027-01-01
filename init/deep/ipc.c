/* System V's semaphores, shared memory and messages, POSIX message queues, asynchronous reads and writes, locks and leases, by their native calls and by the 32-bit ones. Ours. */
#include "abi.h"
#include <linux/sem.h>
#include <linux/shm.h>
#include <linux/msg.h>
#include <linux/mqueue.h>
#include <linux/aio_abi.h>
#include <linux/fcntl.h>
#include <linux/signal.h>
static long semid, shmid, msgid;
static void one_sem(const char *w, int num_, int op, int flg) { struct sembuf b = { num_, op, flg }; tell(w, sys(semop, semid, &b, 1), sys(semctl, semid, num_, 12 /*GETVAL*/, 0)); }
static void takes_two(void) { struct sembuf b[2] = { { 0, -2, 0 }, { 1, 1, SEM_UNDO } }; struct ts t = msec(5000); tell("sem: waited for two", sys(semtimedop, semid, b, 2, &t)); }
static void waits_zero(void) { struct sembuf b = { 2, 0, 0 }; tell("sem: waited for zero", sys(semop, semid, &b, 1)); }
static void waits_gone(void) { struct sembuf b = { 0, -30000, 0 }; tell("sem: its set removed while it waits", sys(semop, semid, &b, 1)); }
void part_sem(void) {
  semid = sys(semget, 0x4b44, 3, 0600 | 01000); tell("sem: made", semid >= 0, sys(semget, 0x4b44, 3, 0600 | 01000 | 02000), sys(semget, 0x4b44, 9, 0), sys(semget, 0x4b45, 1, 0), sys(semget, 0, 99999, 01000), sys(semget, 0, 0, 01000));
  u16 v[3] = { 1, 0, 1 }, g[3] = { 9, 9, 9 }; tell("sem: all set", sys(semctl, semid, 0, 17, v), sys(semctl, semid, 0, 13, g), g[0], g[1], g[2]);
  one_sem("sem: one more", 0, 1, 0); one_sem("sem: too many without waiting", 1, -5, 04000); one_sem("sem: over the top", 0, 32767, 0); one_sem("sem: no such one", 7, 1, 0); one_sem("sem: zero without waiting", 0, 0, 04000);
  struct ts t = msec(30); struct sembuf b = { 1, -1, 0 }; tell("sem: time over", sys(semtimedop, semid, &b, 1, &t)); struct ts badt = { 0, -1 }; tell("sem: no time", sys(semtimedop, semid, &b, 1, &badt), sys(semop, semid, &b, 0), sys(semop, semid, &b, 5000), sys(semop, semid, 8, 1));
  sys(semctl, semid, 0, 16, 0); long p = child(takes_two); UNTIL(sys(semctl, semid, 0, 14, 0) == 1, 3000); tell("sem: waiting for more", sys(semctl, semid, 0, 14, 0), sys(semctl, semid, 0, 15, 0)); struct sembuf two = { 0, 2, 0 }; sys(semop, semid, &two, 1); end_of("sem: the waiter", state(p, 0)); tell("sem: undone at its end", sys(semctl, semid, 1, 12, 0), sys(semctl, semid, 0, 12, 0), sys(semctl, semid, 0, 11, 0) == p);
  p = child(waits_zero); UNTIL(sys(semctl, semid, 2, 15, 0) == 1, 3000); tell("sem: waiting for zero", sys(semctl, semid, 2, 15, 0)); sys(semctl, semid, 2, 16, 0); end_of("sem: that waiter", state(p, 0));
  struct semid64_ds d = { 0 }; tell("sem: status", sys(semctl, semid, 0, 2, &d), d.sem_nsems, d.sem_perm.mode, d.sem_perm.uid, d.sem_otime > 0); d.sem_perm.mode = 0640; tell("sem: mode set", sys(semctl, semid, 0, 1, &d), sys(semctl, semid, 0, 2, &d), d.sem_perm.mode);
  struct seminfo i = { 0 }; tell("sem: limits", sys(semctl, 0, 0, 3, &i) >= 0, i.semmni, i.semmns, i.semmsl, i.semopm, i.semvmx, i.semaem); tell("sem: used", sys(semctl, 0, 0, 19, &i) >= 0, i.semusz, i.semaem); tell("sem: by place", sys(semctl, 0, 0, 18, &d) == semid, sys(semctl, 0, 0, 20, &d) == semid, sys(semctl, 999, 0, 18, &d)); shown("/proc/sysvipc/sem", 90);
  tell("sem: wrong values", sys(semctl, semid, 0, 16, 40000), sys(semctl, semid, 0, 16, -1), sys(semctl, semid, 8, 16, 1), sys(semctl, semid, 0, 99, 1), sys(semctl, -1, 0, 12, 0));
  p = child(waits_gone); UNTIL(sys(semctl, semid, 0, 14, 0) == 1, 3000); tell("sem: removed", sys(semctl, semid, 0, 0, 0)); end_of("sem: the last waiter", state(p, 0)); tell("sem: after", sys(semctl, semid, 0, 12, 0), sys(semget, 0x4b44, 3, 0));
}
static void shm_child(void) { char *p = (char *)sys(shmat, shmid, 0, 0); s("shm: a child reads "); s(p); end(); p[0] = 'S'; }
void part_shm(void) {
  shmid = sys(shmget, 0x4b46, 10000, 01600); tell("shm: made", shmid >= 0, sys(shmget, 0x4b46, 10000, 03600), sys(shmget, 0x4b46, 20000, 0), sys(shmget, 0x4b47, 1, 0), sys(shmget, 0, 0, 01000));
  char *p = (char *)sys(shmat, shmid, 0, 0); tell("shm: joined", (long)p > 0); cat2(p, "shared words", ""); end_of("shm: the child", state(child(shm_child), 0)); s("shm: then "); s(p); end();
  char *q = (char *)sys(shmat, shmid, 0, 010000); s("shm: read only "); s(q); end(); tell("shm: places", sys(shmat, shmid, 12345, 0), (long)sys(shmat, shmid, 0x700000001234, 020000) == 0x700000001000, sys(shmat, shmid, p, 0), sys(shmat, -1, 0, 0), sys(shmat, shmid, p, 040000) == L(p));
  struct shmid64_ds d = { 0 }; tell("shm: status", sys(shmctl, shmid, 2, &d), d.shm_segsz, d.shm_nattch, d.shm_perm.mode, d.shm_cpid == sys(getpid), d.shm_lpid == sys(getpid)); d.shm_perm.mode = 0644; tell("shm: mode", sys(shmctl, shmid, 1, &d), sys(shmctl, shmid, 2, &d), d.shm_perm.mode);
  struct shminfo64 i = { 0 }; tell("shm: limits", sys(shmctl, 0, 3, &i) >= 0, i.shmmin, i.shmmni, i.shmseg); struct shm_info u = { 0 }; tell("shm: used", sys(shmctl, 0, 14, &u) >= 0, u.used_ids, u.shm_tot, u.shm_rss, u.shm_swp); tell("shm: by place", sys(shmctl, 0, 13, &d) == shmid, sys(shmctl, 0, 15, &d) == shmid);
  tell("shm: locked", sys(shmctl, shmid, 11, 0), sys(shmctl, shmid, 2, &d), d.shm_perm.mode, sys(shmctl, shmid, 12, 0), sys(shmctl, shmid, 2, &d), d.shm_perm.mode); shown("/proc/sysvipc/shm", 120);
  long h = sys(shmget, 0, 4 << 20, 01600 | 04000); tell("shm: of large pages", h >= 0 ? 0 : h); if (h >= 0) { char *z = (char *)sys(shmat, h, 0, 0); if ((long)z > 0) z[0] = 1; tell("shm: joined", (long)z > 0); sys(shmdt, z); sys(shmctl, h, 0, 0); }
  tell("shm: removed", sys(shmctl, shmid, 0, 0), sys(shmctl, shmid, 2, &d), d.shm_nattch, d.shm_perm.mode, sys(shmget, 0x4b46, 1, 0)); tell("shm: left", sys(shmdt, p), sys(shmdt, p), sys(shmdt, q), sys(shmdt, 0x700000001000)); tell("shm: after", sys(shmctl, shmid, 2, &d));
}
struct m { long type; char w[60]; };
static void send(long type, const char *w, int fl) { struct m m; m.type = type; memset(m.w, 0, 60); cat2(m.w, w, ""); tell("msg: sent", type, sys(msgsnd, msgid, &m, len(w) + 1, fl)); }
static void take(const char *w, long type, long room, int fl) { struct m m = { 0 }; long r = sys(msgrcv, msgid, &m, room, type, fl); s(w); s(": "); num(r); put(' '); num(m.type); put(' '); s(r > 0 ? m.w : ""); end(); }
static void full(void) { struct m m = { 1 }; static struct { long t; char b[8000]; } big = { 5 }; int n = 0; while (sys(msgsnd, msgid, &big, 8000, 04000) == 0) n++; tell("msg: until it is full", n); tell("msg: then waits", sys(msgsnd, msgid, &big, 8000, 0)); }
static void rcv(void) { take("msg: waited", 77, 60, 0); }
void part_msg(void) {
  msgid = sys(msgget, 0x4b48, 01600); tell("msg: made", msgid >= 0, sys(msgget, 0x4b48, 03600), sys(msgget, 0x4b49, 0));
  send(3, "three", 0); send(1, "one", 0); send(2, "two", 0); send(0, "none", 0); send(9, "nine and more words", 0); struct m m = { 1 }; tell("msg: too long", sys(msgsnd, msgid, &m, 9999999, 0), sys(msgsnd, msgid, &m, -1, 0));
  take("msg: looked at the second", 1, 60, 040000 | 04000); take("msg: lowest up to two", -2, 60, 0); take("msg: not of three", 3, 60, 020000); take("msg: too small", 9, 4, 0); take("msg: cut", 9, 4, 010000); take("msg: any", 0, 60, 0); take("msg: none", 0, 60, 04000); take("msg: copied from empty", 0, 60, 040000 | 04000); take("msg: copy with both", 0, 60, 040000 | 020000);
  long p = child(rcv); nap(30); send(77, "late", 0); end_of("msg: the taker", state(p, 0));
  struct msqid64_ds d = { 0 }; tell("msg: status", sys(msgctl, msgid, 2, &d), d.msg_qnum, d.msg_qbytes, d.msg_cbytes, d.msg_perm.mode); d.msg_qbytes = 20000; d.msg_perm.mode = 0640; tell("msg: set", sys(msgctl, msgid, 1, &d), sys(msgctl, msgid, 2, &d), d.msg_qbytes, d.msg_perm.mode);
  p = child(full); UNTIL((sys(msgctl, msgid, 2, &d), d.msg_qnum) == 2, 3000); nap(20); tell("msg: held", d.msg_qnum, d.msg_cbytes); static struct { long t; char b[8000]; } big; tell("msg: one taken", sys(msgrcv, msgid, &big, 8000, 0, 0)); end_of("msg: the sender", state(p, 0));
  struct msginfo i = { 0 }; tell("msg: limits", sys(msgctl, 0, 3, &i) >= 0, i.msgmax, i.msgmnb, i.msgmni); tell("msg: used", sys(msgctl, 0, 12, &i) >= 0, i.msgpool, i.msgmap, i.msgtql); tell("msg: by place", sys(msgctl, 0, 11, &d) == msgid, sys(msgctl, 0, 13, &d) == msgid, sys(msgctl, 88, 11, &d)); shown("/proc/sysvipc/msg", 100);
  tell("msg: removed", sys(msgctl, msgid, 0, 0), sys(msgctl, msgid, 2, &d), sys(msgctl, msgid, 99, 0));
}
static volatile int came; static void got(int sig) { came = sig; }
void part_mqueue(void) {
  struct mq_attr a = { 0, 4, 32 }, b = { 0 }; tell("mq: mounted", mounted("mq", "/tmp/mq", "mqueue", 0, 0)); long q = sys(mq_open, "one", 0x42 | 0x800, 0600, &a); tell("mq: made", q >= 0, sys(mq_open, "one", 0xc2, 0600, &a), sys(mq_open, "two", 2, 0, 0), sys(mq_open, "a/b", 0x42, 0600, 0));
  struct mq_attr no = { 0, 0, 32 }, much = { 0, 99999999, 32 }; tell("mq: wrong sizes", sys(mq_open, "three", 0x42, 0600, &no), sys(mq_open, "three", 0x42, 0600, &much));
  struct ts past = { 1, 0 }; for (int i = 0; i < 5; i++) { char w[8] = "word"; w[4] = '0' + i; tell("mq: sent", i, sys(mq_timedsend, q, w, 6, i % 3, 0)); } tell("mq: too long", sys(mq_timedsend, q, text, 33, 0, 0), sys(mq_timedsend, q, "x", 1, 99999, 0)); tell("mq: attributes", sys(mq_getsetattr, q, 0, &b), b.mq_flags, b.mq_maxmsg, b.mq_msgsize, b.mq_curmsgs); shown("/tmp/mq/one", 100);
  char r[40]; u32 pr; for (int i = 0; i < 5; i++) { memset(r, 0, 40); pr = 99; long k = sys(mq_timedreceive, q, r, 32, &pr, 0); s("mq: taken "); num(k); put(' '); num(pr); put(' '); s(k > 0 ? r : ""); end(); } tell("mq: room too small", sys(mq_timedreceive, q, r, 8, 0, 0));
  a.mq_flags = 0; tell("mq: waits now", sys(mq_getsetattr, q, &a, &b), b.mq_flags); tell("mq: time over", sys(mq_timedreceive, q, r, 32, 0, &past));
  struct { long v; int signo, how; void *f, *g; char pad[64]; } e = { 7, 10, 0 }; on(10, got, 0); tell("mq: told when one comes", sys(mq_notify, q, &e), sys(mq_notify, q, &e)); sys(mq_timedsend, q, "x", 1, 0, 0); UNTIL(came, 1000); tell("mq: came", came, sys(mq_notify, q, &e), sys(mq_notify, q, 0)); shown("/tmp/mq/one", 100);
  sys(close, q); tell("mq: removed", sys(mq_unlink, "one"), sys(mq_unlink, "one")); long f = sys(openat, AT, "/tmp/mq/four", 0x42, 0600); tell("mq: a file made there", f >= 0); shown("/tmp/mq/four", 100); sys(close, f);
}
void part_aio(void) {
  aio_context_t c = 0; tell("aio: set up", sys(io_setup, 8, &c), sys(io_setup, 0, &c), sys(io_setup, 8, 0)); long f = sys(openat, AT, "/tmp/aio", 0x42, 0600), e = sys(eventfd2, 0, 0); static char w[4096], r[8192]; for (int i = 0; i < 4096; i++) w[i] = i * 7;
  struct iocb b[6] = { 0 }; struct iocb *p[6]; struct io_event ev[8]; struct { void *p; u64 n; } v[2] = { { r, 1000 }, { r + 5000, 3000 } };
  for (int i = 0; i < 6; i++) { p[i] = &b[i]; b[i].aio_data = 100 + i; b[i].aio_fildes = f; }
  b[0].aio_lio_opcode = IOCB_CMD_PWRITE; b[0].aio_buf = L(w); b[0].aio_nbytes = 4096; b[0].aio_flags = IOCB_FLAG_RESFD; b[0].aio_resfd = e; tell("aio: a write", sys(io_submit, c, 1, p), sys(io_getevents, c, 1, 8, ev, 0), ev[0].data, ev[0].res, ev[0].res2); u64 n = 0; sys(read, e, &n, 8); tell("aio: told", n);
  b[1].aio_lio_opcode = IOCB_CMD_PREAD; b[1].aio_buf = L(r); b[1].aio_nbytes = 100; b[1].aio_offset = 4000; b[2].aio_lio_opcode = IOCB_CMD_PREADV; b[2].aio_buf = L(v); b[2].aio_nbytes = 2; b[3].aio_lio_opcode = IOCB_CMD_FSYNC; b[4].aio_lio_opcode = IOCB_CMD_FDSYNC; b[5].aio_lio_opcode = 77;
  long k = sys(io_submit, c, 5, p + 1); tell("aio: five, the last none", k); struct ts t = msec(500); k = sys(io_getevents, c, 4, 8, ev, &t); for (int i = 0; i < k; i++) tell("aio: done", ev[i].data, ev[i].res, ev[i].res2); tell("aio: what was read", memcmp(r, w, 1000), memcmp(r + 5000, w + 1000, 3000));
  int q[2]; sys(pipe2, q, 0); b[0].aio_lio_opcode = IOCB_CMD_POLL; b[0].aio_fildes = q[0]; b[0].aio_buf = 1; b[0].aio_nbytes = 0; b[0].aio_flags = 0; tell("aio: a poll", sys(io_submit, c, 1, p), sys(io_getevents, c, 0, 8, ev, 0)); sys(write, q[1], "x", 1); k = sys(io_getevents, c, 1, 8, ev, &t); tell("aio: polled", k, ev[0].data, ev[0].res); sys(read, q[0], r, 1);
  sys(io_submit, c, 1, p); tell("aio: put off", sys(io_cancel, c, &b[0], ev), sys(io_cancel, c, &b[1], ev)); k = sys(io_pgetevents, c, 1, 8, ev, &t, 0); tell("aio: then", k, ev[0].data, ev[0].res); tell("aio: ended", sys(io_destroy, c), sys(io_destroy, c), sys(io_submit, c, 1, p));
}
static long lockf; static struct flock64_ { short type, whence; long start, n; int pid; } fl_;
static void lk(const char *w, int cmd, int type, long a, long n) { struct flock64_ l = { type, 0, a, n, 0 }; long r = sys(fcntl, lockf, cmd, &l); tell(w, r, l.type, l.start, l.n, l.pid > 0); }
static void other(void) { lk("lock: another asks", 5, 1, 0, 100); lk("lock: another takes", 6, 1, 5, 10); lk("lock: another's free part", 6, 1, 200, 10); lk("lock: an open file's", 37, 1, 0, 10); long f = sys(openat, AT, "/tmp/lock", 2, 0); tell("lock: whole, shared", sys(flock, f, 5), sys(flock, f, 6), sys(flock, f, 8), sys(flock, f, 99)); }
static void waiter(void) { lk("lock: waited for", 7, 1, 10, 5); }
static void opener(void) { long f = sys(openat, AT, "/tmp/lock", 2 | 0x800, 0); tell("lease: opened without waiting", f); f = sys(openat, AT, "/tmp/lock", 2, 0); tell("lease: opened", f >= 0); }
void part_locks(void) {
  make("/tmp/lock", "some words to lock"); lockf = sys(openat, AT, "/tmp/lock", 2, 0); lk("lock: taken", 6, 1, 10, 20); lk("lock: a part to read", 6, 0, 15, 5); lk("lock: a part free", 6, 2, 25, 2); tell("lock: whole", sys(flock, lockf, 2)); shown("/proc/locks", 600); end_of("lock: the other", state(child(other), 0));
  long p = child(waiter); UNTIL((rd("/proc/locks"), find(text, "->")) != 0, 3000); shown("/proc/locks", 600); lk("lock: let go", 6, 2, 0, 0); end_of("lock: the waiter", state(p, 0)); lk("lock: an open file's own", 37, 1, 0, 0); lk("lock: asked", 36, 0, 0, 0); lk("lock: wrong", 6, 9, 0, 0); lk("lock: wrong place", 6, 1, -5, 2); lk("lock: let go", 37, 2, 0, 0); sys(flock, lockf, 8);
  long f = sys(openat, AT, "/tmp/lock", 0, 0); sys(close, lockf); on(29, got, 0); came = 0; tell("lease: taken", sys(fcntl, f, 1024, 0), sys(fcntl, f, 1025, 0), sys(fcntl, f, 1024, 9)); shown("/proc/locks", 300); p = child(opener); UNTIL(came, 3000); tell("lease: told", came, sys(fcntl, f, 1025, 0)); tell("lease: given up", sys(fcntl, f, 1024, 2)); end_of("lease: the opener", state(p, 0));
  long d = sys(openat, AT, "/tmp", 0x10000, 0); came = 0; tell("notes: asked", sys(fcntl, d, 1026, 0x80000004)); make("/tmp/new", "x"); UNTIL(came, 1000); tell("notes: told", came);
}
