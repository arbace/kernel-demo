/* faults: a child of process 1 loads each of five modules (fault.c) whose first function meets a fault inside the kernel; what became of the child, and whether the kernel goes on */
#include "../tiny.h"
#include "../loads.h"
static char name[] = "/fault0.ko"; static u8 b[300];
__attribute__((used)) static void go(void) {
  console(); guest();
  for (int w = 1; w <= 5; w++) {
    name[6] = '0' + w; long n; take(name, &n)[1] = 1; long c = child(); if (!c) { t1("the call came back", load(n)); leave(5); }
    long st = ended(c); nap(200); s(name); s(": its end: status, signal: "); num(st >> 8); s(" "); num(st & 127); end();
  }
  long f = sys(56, -100, (long)"/proc/sys/kernel/tainted", 0, 0, 0, 0), n = sys(63, f, (long)b, 200, 0, 0, 0); b[n > 0 ? n - 1 : 0] = 0; s("tainted: "); s((char *)b); end();
  long c = child(); if (!c) leave(9); t1("a child after all that ends with", ended(c) >> 8); off();
}
