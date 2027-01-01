/* A small loader for BPF objects that the pinned clang made of the folder bpf. Ours. */
#include "abi.h"
#include <linux/bpf.h>
#include <linux/btf.h>
struct bobj;
struct bobj *bo_open(const char *name);                      /* /bpf/NAME.o: its maps made, its programs loaded and joined to what their sections name; a line for each */
void bo_run(struct bobj *o);                                 /* its programs of kind "syscall", tc, xdp, socket once by BPF_PROG_TEST_RUN, its iterators read */
void bo_tell(struct bobj *o);                                /* its global variables by their names */
int bo_map(struct bobj *o, const char *name);
int bo_prog(struct bobj *o, const char *name);
int bo_link(struct bobj *o, const char *name);
void *bo_var(struct bobj *o, const char *name);
void bo_close(struct bobj *o);
u32 kbtf(const char *name, int kind);                        /* a type of the running kernel by its name */
long bcmd(int cmd, union bpf_attr *a);
extern int bo_loud; extern int bo_cgroup;                    /* the whole of the verifier's words; the group that cgroup programs join */
#define ATTR(x) union bpf_attr x; memset(&x, 0, sizeof x)
