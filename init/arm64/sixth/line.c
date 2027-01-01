/* The serial line's interrupt: what bin/arm64-round types into QEMU's stdin when it reads "feed: WORDS" at a line's beginning. */
#include "six.h"
#include <linux/serial.h>
static char in_[2048]; static int tty; static struct termios was;
/* asks to be fed, then takes N bytes, turning; how many came */
static long fed(const char *w, long n) { s("feed: "); s(w); end(); long k = 0, t = now_ms() + 40000; while (k < n && now_ms() < t) { struct pfd p = { tty, 1, 0 }; ts_t z = { 0, 0 }; if (C5(ppoll, &p, 1, &z, 0, 8) > 0) { long r = C3(read, tty, in_ + k, sizeof in_ - 1 - k); if (r <= 0) break; k += r; } } in_[k] = 0; return k; }
static long same(const char *w) { long i = 0; while (w[i] && in_[i] == w[i]) i++; return !w[i] && !in_[i]; }
static long mode(int canon) { struct termios t = was; t.c_lflag &= ~(ECHO | ECHOE | ECHOK | ECHONL | ICANON | ISIG | IEXTEN); if (canon) t.c_lflag |= ICANON | ISIG; t.c_iflag &= ~(IXON | IXOFF | ISTRIP | ICRNL | INLCR | IGNCR); t.c_cc[VMIN] = 1; t.c_cc[VTIME] = 0; t.c_cc[VERASE] = 0x7f; t.c_cc[VINTR] = 3; t.c_cc[VKILL] = 21; return C3(ioctl, tty, TCSETSF, &t); }
static volatile int hit_n; static void hit_(int g) { hit_n++; }
void line_(void) {
  long c = irqs("uart-pl011", -1); tell("the line's interrupt has a line of its own", 1, L(c >= 0)); C0(setsid); tty = open_("/dev/ttyAMA0", 2 | 0x100); tell("the line: opened, no one's letters wait", 2, L(tty >= 0), ready(tty, 0)); if (tty < 0) return; tell("  it is this session's", 2, C3(ioctl, tty, TIOCSCTTY, 0), L(C3(ioctl, tty, TIOCGPGRP, in_) == 0));
  struct serial_icounter_struct a, b; memset(&a, 0, sizeof a); tell("  its ways read; its counters; its wires", 3, C3(ioctl, tty, TCGETS, &was), C3(ioctl, tty, TIOCGICOUNT, &a), C3(ioctl, tty, TIOCMGET, in_)); tell("  letters as they come, unseen", 1, mode(0));
  long k = fed("three letters", 3); if (!k) { s("nobody feeds the line: the rest of this part is left out"); end(); goto out; }
  tell("three letters: came, right", 2, k, same("abc")); tell("  the interrupts are more, the counter by three", 3, L(irqs("uart-pl011", -1) > c), C3(ioctl, tty, TIOCGICOUNT, &b), L(b.rx - a.rx)); c = irqs("uart-pl011", -1);
  mode(1); k = fed("a line", 6); tell("a line: came, right", 2, k, same("hello\n")); k = fed("a line mended", 6); tell("two letters taken back before its end: came, right", 2, k, same("helo!\n")); k = fed("a line given up", 4); tell("all taken back, another: came, right", 2, k, same("new\n"));
  on(SIGINT, hit_, 0, 0); s("feed: an interrupt"); end(); tell("the letter that interrupts", 1, L(TURNING(hit_n, 40000))); on(SIGINT, 0, 0, 0);
  mode(0); k = fed("six hundred", 600); long bad = 0; for (long i = 0; i < k; i++) bad += in_[i] != '0' + i % 10; tell("six hundred at once: came, wrong ones", 2, k, bad); tell("  none lost by the chip", 2, C3(ioctl, tty, TIOCGICOUNT, &a), L(a.overrun - b.overrun));
  hit_n = 0; on(SIGIO, hit_, 0, 0); tell("a signal for what comes: whose, on", 2, C3(fcntl, tty, 8, C0(getpid)), C3(fcntl, tty, 4, 2 | 0x2000)); s("feed: one"); end(); k = TURNING(hit_n, 40000); tell("  it came, the letter too", 2, k, L(ready(tty, 0))); C3(read, tty, in_, 100); C3(fcntl, tty, 4, 2); on(SIGIO, 0, 0, 0);
  long l = last_cpu(), t0 = irqs("uart-pl011", l); char p[64], m[24]; of_irq(p, "/proc/irq/", "/smp_affinity"); name(m, "", 1 << l, ""); long w = set(p, m); k = fed("after the move", 5); tell("moved to the last processor: set, came, right, counted there", 4, w, k, same("moved"), L(irqs("uart-pl011", l) > t0)); set(p, "1");
  tell("a second opener, gone again; the first still hears", 1, ({ int o = open_("/dev/ttyAMA0", 2 | 0x100); C1(close, o); })); k = fed("again", 5); tell("  came, right", 2, k, same("again"));
out:
  memset(in_, '.', 300); in_[300] = '\n'; tell("300 letters out by the line itself, all gone out, started, flushed", 4, C3(write, tty, in_, 301), C3(ioctl, tty, TCSBRK, 1), C3(ioctl, tty, TCXONC, 1), C3(ioctl, tty, TCFLSH, 2)); C3(ioctl, tty, TCSETSF, &was); C3(ioctl, tty, TIOCNOTTY, 0); C1(close, tty);
}
