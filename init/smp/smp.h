/* What the parts for several processors share, beside the net program's library: threads that begin together, each on a processor of its own, and that say nothing themselves: the first thread tells what each counted, `cpu N: ..`. Ours. */
#include "../net/net.h"
enum { N_dup3 = 292, N_renameat2 = 316, N_linkat = 265, N_statfs = 137, N_rseq = 334, N_semget = 64, N_semop = 65, N_semctl = 66, N_msgget = 68, N_msgsnd = 69, N_msgrcv = 70, N_msgctl = 71, N_delete_module = 176, MOST = 8 };
struct w { int live, me, cpu; long pid, r[8]; void (*f)(struct w *); void *stack; };
extern int cpus, W; extern struct w who[MOST];                 /* processors there are; threads at work: as many, two on one processor, eight at most */
extern int go_;
void there(void);                                              /* learns both from where the process may run */
#define ADD(p, v) __atomic_add_fetch(p, v, __ATOMIC_SEQ_CST)
#define GET(p) __atomic_load_n(p, __ATOMIC_ACQUIRE)
#define PUT(p, v) __atomic_store_n(p, v, __ATOMIC_RELEASE)
#define SWAP(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
#define futex(p, op, v, ...) sys(futex, p, op, v, ##__VA_ARGS__)
long pin(int cpu);                                             /* the calling thread; -1: anywhere */
int here(void);
void begin(void (*f)(struct w *), int pinned); void joined(void);
void all(void (*f)(struct w *));                               /* both, each pinned */
void meet(int *place);                                         /* waits until W threads have come here */
long total(int k); void each(const char *w, int k);            /* the sum of r[k]; the same, told one processor a line */
void lock(u32 *l); void unlock(u32 *l);
