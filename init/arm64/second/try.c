/* The same parts as an ordinary program, for a look before the boot: only those that send no signal but to themselves and start no process. */
#include "parts.h"
__attribute__((used)) void start(long *sp) {
  s("signals"); end(); signals(); s("faults"); end(); faults(); s("futexes"); end(); futexes(); s("polls"); end(); polls(); s("sockets"); end(); sockets(); s("ends"); end();
  C1(exit_group, 0); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
