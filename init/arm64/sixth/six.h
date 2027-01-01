/* What the sixth program's parts share: devices' interrupts as /proc/interrupts counts them, the clock chip, the line. From proc(5), rtc(4), ioctl_tty(2), and the uapi headers' names and numbers. */
#pragma once
#include "more.h"
#include <asm/ioctls.h>
#include <asm/termbits.h>
#include <linux/rtc.h>
#include <linux/timex.h>
#include <linux/perf_event.h>
static long set(const char *p, const char *v) { return store(p, v); }
/* the number of the last processor that is there: "0-1" 1, "0" 0 */
static long last_cpu(void) { long v = 0; load("/sys/devices/system/cpu/online"); for (const char *c = text; *c && *c != '\n'; c++) v = *c >= '0' && *c <= '9' ? v * 10 + *c - '0' : 0; return v; }
/* interrupts of the device WHO: all together, or (cpu >= 0) one processor's; its number in irq_n; -1 when there is none */
static long irq_n;
static long irqs(const char *who, int cpu) {
  load("/proc/interrupts"); const char *p = find(text, who); irq_n = -1; if (!p) return -1; while (p > text && p[-1] != '\n') p--;
  while (*p == ' ') p++; long v = 0; while (*p >= '0' && *p <= '9') v = v * 10 + *p++ - '0'; irq_n = v; if (*p++ != ':') return -1;
  long sum = 0; for (int i = 0;; i++) { while (*p == ' ') p++; const char *q = p; v = 0; while (*q >= '0' && *q <= '9') v = v * 10 + *q++ - '0'; if (q == p || *q != ' ') break; if (cpu < 0 || cpu == i) sum += v; p = q; } return sum;
}
static void of_irq(char *to, const char *dir, const char *f) { name(to, dir, irq_n, f); }
static void line_of(const char *w, const char *p) { long r = load(p); s(w); s(": "); if (r < 0) num(r); for (int i = 0; r > 0 && text[i] && text[i] != '\n' && i < 60; i++) put(text[i]); end(); }
/* waits by turning, not by sleeping: under -icount a sleeper's clock runs ahead of whoever feeds the line */
#define TURNING(c, n) ({ long t_ = now_ms() + (n); int c_; while (!(c_ = !!(c)) && now_ms() < t_) ; c_; })
static long ready(int fd, long n) { struct pfd p = { fd, 1, 0 }; ts_t t = ms(n); return C5(ppoll, &p, 1, &t, 0, 8); }
/* the clock chip's alarm N seconds from its own now */
static long alarm_in(int fd, int n) { struct rtc_wkalrm a; memset(&a, 0, sizeof a); long r = C3(ioctl, fd, RTC_RD_TIME, &a.time); if (r) return r; int t = a.time.tm_hour * 3600 + a.time.tm_min * 60 + a.time.tm_sec + n; if (t >= 86400) t = 86399; a.time.tm_hour = t / 3600; a.time.tm_min = t / 60 % 60; a.time.tm_sec = t % 60; a.enabled = 1; return C3(ioctl, fd, RTC_WKALM_SET, &a); }
/* what a read of it gives: 0xNNKK, how many and of what kind; -999 none in 20 s */
static long told(int fd) { u64 v = 0; if (ready(fd, 20000) <= 0) return -999; long r = C3(read, fd, &v, 8); return r < 0 ? r : (long)v; }
