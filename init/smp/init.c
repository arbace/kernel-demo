/* A process 1 for an x86-64 kernel with two processors or more: races on purpose, each with one right answer whatever the order. A lost addition, a value that was already gone, two winners of one name, a waiter nobody woke: each would be another line, or a part not through in its time.
   The rules are the net program's (init/net/init.c): no address, no time, no drawn number in a line. With one processor it runs too, two threads on it: the same lines but the processors' names. Ours. */
#define PARTS(X) X(count) X(locks) X(lent) X(turns) X(crowd) X(pipes) X(numbers) X(mapped) X(protected_) X(touched) X(names) X(ends) X(swapped) X(opened) X(looked) X(fences) X(restarted) X(packets) X(born) X(signals) X(timers) X(roaming) X(inside_) X(gone_) X(inside_again)
#include "../net/init.c"
