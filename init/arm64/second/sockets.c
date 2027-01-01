/* Sockets within one machine: unix(7), socketpair(2), sendmsg(2), recvmsg(2), cmsg(3). The names used: one abstract, one file a64.sock in the current directory. */
#include "parts.h"

struct name { unsigned short family; char path[108]; };
struct vec { void *p; u64 n; };
struct msg { void *name; u32 namelen; struct vec *v; u64 vn; void *c; u64 cn; u32 flags; };
struct ctl { u64 len; int level, type; u32 data[8]; };
enum { STREAM = 1, DGRAM = 2, SEQ = 5, NOBLOCK = 04000, PEEK = 2, DONTWAIT = 0x40, NOSIGNAL = 0x4000, TRUNC = 0x20 };

static long put_msg(int f, const char *t, u64 n, struct ctl *c, u64 cn) { struct vec v = { (void *)t, n }; struct msg m = { 0, 0, &v, 1, c, cn, 0 }; return C3(sendmsg, f, &m, NOSIGNAL); }
static char b[64]; static u32 flags;
static long get_msg(int f, u64 n, struct ctl *c, u64 cn, int how) { struct vec v = { b, n }; struct msg m = { 0, 0, &v, 1, c, cn, 0 }; memset(b, 0, sizeof b); long k = C3(recvmsg, f, &m, how); flags = m.flags; return k; }
static void show(const char *w, long k) { s(w); s(": "); num(k); s(" "); if (k > 0) for (long i = 0; i < k; i++) put(b[i]); end(); }

static void names(const char *w, struct name *n, u32 len) {
  int l = C3(socket, 1, STREAM | NOBLOCK, 0), c = C3(socket, 1, STREAM | NOBLOCK, 0), d = C3(socket, 1, STREAM, 0), a; struct name got; u32 k = sizeof got; char x;
  s(w); end();
  tell("  nobody there, a name, the name taken, a second name", 4, C3(connect, c, n, len), C3(bind, l, n, len), C3(bind, d, n, len), C3(bind, l, n, len));
  tell("  not listening yet, listens, no one to accept", 3, C3(connect, c, n, len), C2(listen, l, 1), C4(accept4, l, 0, 0, 0));
  tell("  connects, twice", 2, C3(connect, c, n, len), C3(connect, c, n, len)); a = C4(accept4, l, 0, 0, NOBLOCK); tell("  accepted", 1, L(a >= 0));
  C3(getpeername, c, &got, &k); { int same = k == len; for (u32 i = 0; i < len - 2 && same; i++) same = got.path[i] == n->path[i]; tell("  the other's name: its length, the same", 2, L(k), L(same)); }
  k = sizeof got; C3(getpeername, a, &got, &k); tell("  the caller has none: length", 1, L(k));
  { u32 cred[3]; u32 z = sizeof cred; long q = C5(getsockopt, a, 1, 17, cred, &z); tell("  who called: result, length, this process", 3, q, L(z), L(cred[0] == C0(getpid))); }
  C3(write, c, "over", 4); show("  said", get_msg(a, 64, 0, 0, 0)); C1(close, a); tell("  the other gone: read", 1, C3(read, c, &x, 1)); show("  write", put_msg(c, "x", 1, 0, 0));
  C1(close, l); C1(close, c); C1(close, d);
}

void sockets(void) {
  int p[2], w[2]; char x; long k; struct ctl c;
  k = C4(socketpair, 1, STREAM | NOBLOCK, 0, p); tell("a pair; of no such kind", 2, k, C4(socketpair, 1, 9, 0, w));
  k = get_msg(p[1], 64, 0, 0, 0); tell("empty", 1, k); put_msg(p[0], "one", 3, 0, 0); put_msg(p[0], "two", 3, 0, 0);
  show("looked at", get_msg(p[1], 64, 0, 0, PEEK)); show("read", get_msg(p[1], 4, 0, 0, 0)); show("the rest", get_msg(p[1], 64, 0, 0, 0));
  { int n = 0; u32 z = 4; put_msg(p[0], "12345", 5, 0, 0); k = C3(ioctl, p[1], 0x541b, &n); tell("how much waits", 2, k, L(n)); int size = 0; k = C5(getsockopt, p[0], 1, 3, &size, &z); tell("its kind", 2, k, L(size)); }
  tell("one direction shut, the end read after what is left", 3, C2(shutdown, p[0], 1), get_msg(p[1], 64, 0, 0, 0), get_msg(p[1], 64, 0, 0, 0)); show("written into it", put_msg(p[0], "x", 1, 0, 0));
  k = put_msg(p[1], "back", 4, 0, 0); show("the other direction", get_msg(p[0], 64, 0, 0, 0));

  /* a descriptor in a message */
  C2(pipe2, w, 0); c.len = 16 + 4; c.level = 1; c.type = 1; c.data[0] = w[1]; k = put_msg(p[1], "fd", 2, &c, 24); C1(close, w[1]);
  memset(&c, 0, sizeof c); long g = get_msg(p[0], 64, &c, sizeof c, 0); tell("a descriptor sent, received, its record's length, level, type", 5, k, g, L(c.len), L(c.level), L(c.type));
  C3(write, c.data[0], "through", 7); k = C3(read, w[0], b, 7); show("written to it, read at the pipe", k); C1(close, c.data[0]); tell("closed, the pipe's end", 1, C3(read, w[0], &x, 1));
  c.len = 20; c.level = 1; c.type = 1; c.data[0] = 999; tell("one that isn't", 1, put_msg(p[1], "fd", 2, &c, 24));
  { int one = 1; C5(setsockopt, p[0], 1, 16, &one, 4); put_msg(p[1], "id", 2, 0, 0); memset(&c, 0, sizeof c); k = get_msg(p[0], 64, &c, sizeof c, 0); tell("who sent it: read, length, type, this process", 4, k, L(c.len), L(c.type), L(c.data[0] == C0(getpid))); }
  C1(close, p[0]); C1(close, p[1]); C1(close, w[0]);

  int kind[] = { DGRAM, SEQ };
  for (int i = 0; i < 2; i++) {
    C4(socketpair, 1, kind[i] | NOBLOCK, 0, p); s(i ? "packets" : "datagrams"); end(); put_msg(p[0], "first", 5, 0, 0); put_msg(p[0], "", 0, 0, 0); put_msg(p[0], "second", 6, 0, 0);
    show("  one", get_msg(p[1], 64, 0, 0, 0)); tell("  an empty one", 1, get_msg(p[1], 64, 0, 0, 0)); k = get_msg(p[1], 3, 0, 0, 0); tell("  cut short: read, said so", 2, k, L(!!(flags & TRUNC))); tell("  nothing left", 1, get_msg(p[1], 64, 0, 0, 0));
    C1(close, p[1]); tell("  the other gone: write, read", 2, put_msg(p[0], "x", 1, 0, 0), get_msg(p[0], 64, 0, 0, 0)); C1(close, p[0]);
  }
  static struct name n = { 1, "\0a64-of-our-own" }, file = { 1, "a64.sock" };
  names("an abstract name", &n, 2 + 15);
  C3(unlinkat, -100, file.path, 0); names("a name in a directory", &file, 2 + 9); tell("the file taken away, and now", 2, C3(unlinkat, -100, file.path, 0), ({ int f = C3(socket, 1, STREAM, 0); long q = C3(connect, f, &file, 11); C1(close, f); q; }));
}
