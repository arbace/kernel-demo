/* The parts as an ordinary program, for a look before the boot: ./try PART.. in a directory of its own, beside `again` and `a32`. Not here: `files`, which mounts. */
#include "parts.h"
long *start_sp; const char *again_at = "./again", *a32_at = "./a32";
static const struct { const char *name; void (*f)(void); } part[] = {
#include "list.h"
};
static int same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
__attribute__((used)) void start(long *sp) {
  start_sp = sp;
  for (long i = 1; i < sp[0]; i++) for (u64 k = 0; k < sizeof part / sizeof *part; k++) if (same((char *)sp[1 + i], part[k].name)) {
    int st = 0; long got = 0; s(part[k].name); end(); long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { part[k].f(); C1(exit_group, 0); for (;;) ; }
    if (!UNTIL((got = C4(wait4, p, &st, 1, 0)) != 0, 60000)) { C2(kill, p, SIGKILL); C4(wait4, p, &st, 0, 0); s("NOT THROUGH "); } s(part[k].name); s(" ends "); hex(st); end();
  }
  C1(exit_group, 0); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
