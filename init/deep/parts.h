/* the calls from within need a module of ours beside these programs; without its source they are left out */
#if __has_include("inner/inner.h")
#define WITHIN(X) X(within) X(owndisk)
#else
#define WITHIN(X)
#endif
/* the parts in their order; those that begin with x_ run only when named */
#define PARTS(X) X(sysfiles) X(procfiles) X(debugfiles) X(given) X(knobs) X(sem) X(shm) X(msg) X(mqueue) X(aio) X(locks) X(compat) X(sweep64) X(sweep32) X(bpfmaps) X(bpfkfuncs) X(bpfgraph) X(bpfiters) X(bpftrace) X(bpfgroups) X(bpfjoined) X(bpfnames) X(bpfmore) X(bpfwalks) X(uringsetup) X(uringfiles) X(uringregs) X(uringbufs) X(uringwaits) X(huge) X(thp) X(ksm) X(swap) X(advice) X(policy) X(memblocks) X(tracefs) X(tracewords) X(probes) X(perf) X(cgtree) X(cgold) X(sched) X(hotplug) X(clocks) X(seccomp) X(ptrace) X(keys) X(audit) X(landlock) X(ns) X(mounts) X(watch) X(core) X(disk) X(tables) X(limits) X(mirror) X(quota) X(cipher) X(sealed) X(holes) X(over) X(served) X(flash) X(beneath) X(peaks) X(hugefiles) X(asides) X(packed) X(layers) X(squash) X(pressure) X(far) X(bpflate) X(asks) X(great) X(ruled) X(armor) X(signals) X(faults) X(rseq) X(old32) WITHIN(X) X(evtrace) X(evperf) X(evbpf) X(evtwo) X(x_words) X(x_cores) X(x_core) X(x_given) X(x_sleep) X(x_doze) X(x_sysrq) X(x_next) X(x_crash) X(x_restart) X(x_warm) X(x_oops) X(x_fall)
/* the parts that are work for the events (events.c) */
#define WORK(X) X(sem) X(shm) X(msg) X(mqueue) X(aio) X(locks) X(uringfiles) X(uringregs) X(uringbufs) X(uringwaits) X(huge) X(thp) X(ksm) X(swap) X(advice) X(policy) X(memblocks) X(cgtree) X(cgold) X(sched) X(hotplug) X(landlock) X(disk) X(limits) X(mirror) X(holes) X(cipher) X(mounts) X(signals)
