# One guest, 95 parts: files, memory, disks, security, BPF, tracing, rings and time on Alpine's x86-64 kernel

`init/deep` is process 1 of a guest: a C program without a libc, each of its parts a process of its own. It asks what no boot, program or machine of this demo had asked, and prints an answer to each question; `bin/boot-deep` starts it on the C kernel and on a kernel with
Rust in it. `net/`, the drivers, `arch/x86` and `crypto/` are other pages' subjects (`plan/NET.md`). 

**State, 2026-12-28: on `alp-8` it enters 7,824 Rust functions that nothing had entered before. What it says there is what it says on C's kernel, but for the differences read below; one of them is the translation's, and one start stood still without an explanation. `alp-9`, `alp-10` and the hardened `alp-11h` ran the ordinary sets once.**

## How it is run and compared

- `bin/boot-deep program DIR` builds the program, its BPF objects, an ext4, an exFAT and four squashfs volumes, and packs them with C's modules (`init/deep/mods.list`, built like those of `init/net/tools/mods.sh`; `MODULES`).
- `bin/boot-deep run MACHINE KERNEL OUT only=PART,..` is one start: q1, q2 under KVM with one processor or two, n2 with two memory nodes, t1, t2 under QEMU's emulation (to measure). `init/deep/sets.tsv` says which parts share a start.
- `init/deep/words.tsv` has the starts that need words of their own on the command line: sleep, a crash and what it leaves, a restart, an oops, a processor kept from ticks, slabs with marks, no root, and so on.
- `bin/boot-deep judge OURS C C` holds each word and number that two starts of C have alike, and lets free what C itself varies. Addresses, sizes of the image and process numbers in the kernel's own lines are left out. The log of the kernel is part of the transcript.
- Before each part its process numbers are set to a value of its own, so that two kernels name the same process alike.
- A line prints a sum of what was read, a count or an error number, not a time or an address.

## The parts

| file | parts | what |
|---|---|---|
| `files.c` | sysfiles procfiles debugfiles given knobs | every file of /proc, /sys and debugfs read; those that take a value given good and bad ones |
| `ipc.c` | sem shm msg mqueue aio locks | System V's and POSIX's calls, native and by 32 bits |
| `sweep.c` | compat sweep64 sweep32 | each number of a call, by both ways in, with four sets of arguments |
| `bpf*.c`, `bpf/` | bpfmaps bpfkfuncs bpfgraph bpfiters bpftrace bpfgroups bpfjoined bpfnames bpfmore bpfwalks | a loader of our own; maps, kfuncs, trees and lists, walks, tracing, refusals of the verifier word for word |
| `uring.c` | uringsetup uringfiles uringregs uringbufs uringwaits ruled | rings in each way of being set up; rules a task gives itself |
| `mm.c`, `left.c` | huge thp ksm swap advice policy memblocks great | great pages split, forbidden, shared; pages made one, put out, moved |
| `groups.c`, `last.c`, `rests.c` | cgtree cgold sched hotplug clocks far pressure peaks | groups, partitions of processors, classes of scheduling, processors taken away |
| `trace.c`, `events.c` | tracefs tracewords probes perf evtrace evperf evbpf evtwo | tracing's files; each event seen by a file, by perf, by a program, and by two at once |
| `sec.c`, `armor.c` | seccomp ptrace keys audit landlock armor | AppArmor by policies made here byte for byte |
| `ns.c`, `sigs.c` | ns mounts watch core signals faults rseq old32 | name spaces, mounts, an end with its memory left behind, faults, the 32-bit program |
| `block.c`, `disks.c` | disk tables limits mirror quota cipher sealed holes over served | the block layer over loop devices, ext4 with quotas, ciphers and sums, one file system over another, one served by us |
| `rests.c`, `packs.c` | flash beneath hugefiles asides packed layers squash | exFAT, mounts beneath, zram at every level of zstd with and without a dictionary, a mapper's targets, packed volumes |
| `words.c`, `ends.c` | x_ parts | only with words of their own |

## What was entered

On `alp-8` (sha256 of its bzImage fc912cd6a413…), measured under QEMU's emulation. The list to begin with is of the functions no start, program or machine had entered.

| | before | with this program |
|---|---|---|
| Rust functions of alp-8 entered, of 49,677 | 21,822 | 29,646 |

These 7,824 are in 805 units and stand in `results/k4/alp-8.deep.tsv`. By directory:

| directory | never entered before | entered now |
|---|---|---|
| `kernel/` | 5,936 | 2,912 |
| `mm/` | 2,020 | 1,200 |
| `fs/` | 1,648 | 901 |
| `drivers/` | 7,764 | 599 |
| `lib/` | 1,021 | 523 |
| `block/` | 843 | 515 |
| `security/` | 608 | 409 (AppArmor 273, Landlock 72) |
| `arch/x86/` | 3,518 | 325 |
| `io_uring/` | 385 | 191 |
| `ipc/` | 140 | 113 |
| `net/`, `init/`, `crypto/` | 3,967 | 136 |

- 1,092 of them are entered only because a module of ours calls them from within (`init/deep/inner`, set s9). No program can ask for those.
- 789 also stand in the lists of `init/net` or `init/devs`, which were measured from the same beginning. The three together enter 12,905 of the 27,855; 14,950 are left, by the lists as they stood on 2026-12-28 at 16:26 UTC.
- In the measurement `evtwo`, `evbpf`, `packed` and one part of set s8 did not come to their end in the time given: emulation is slow. What they had entered until then is counted.

## What the transcript notices

48 places were drawn by a seed (`init/deep/plant.py`) among the functions only this program enters, in instructions a start did reach: two of three a condition turned round, the third a number raised by one. The first 24 were tried on `alp-8`, one start each with
one processor; the other 24 were not. **13 of 24 were noticed, 8 of them because the kernel complained or a part didn't come to its end.** The control starts without a fault differed from C as `alp-8` does (`results/k4/alp-8.deep-faults.tsv`).

- By words of the transcript, 5: the verifier's checks of a lock (`process_spin_lock`), of a type (`btf_func_resolve`), of an argument (`is_kfunc_arg_dynptr`) and of what a security hook may return (`bpf_lsm_get_retval_range`); the list of processes to trace, read as empty (`p_start`).
- By a complaint of the kernel or a part that didn't end, 8: `invalidate_rcu_protected_refs`, `bpf_prog_ksym_find`, `dummy_ops_call_op`, perf's side of `module_refcnt`, the caller of the listeners of `vm_unmapped_area`, `partition_is_populated`, `fchmod` by the 32-bit way in, `hugetlb_vma_trylock_write`.
- Not noticed, 11: `audit_free_rule`, `aa_remount`, `make_huge_pte`, `tg_throttle_down`, `sem_lock`, `bfq_put_idle_entity`, `resilient_queued_spin_lock_slowpath`, `mmap_write_lock_killable`, the caller of the listeners of `mm_vmscan_memcg_reclaim_end`,
  perf's side of `landlock_create_domain` and bpf's of `io_uring_queue_async_work`. Their transcripts do differ from C's in some words, all of kinds that vary without a fault: times, counts, which event came last. That is my reading, from one start each. Why each fault stays unseen was not looked into. So a line entered is not a line checked.

## What was found

`alp-8` ran on 2026-12-28: the ten ordinary sets once with one processor and once with two, each against two starts of C, and the 37 starts with words of their own. On the same day the ten ordinary sets ran once more with one processor and with two on `alp-9`
(all 2,229 C units in Rust, sha256 of its bzImage 62f157d4c174…). All 20 starts of `alp-9` came to their end; 19 of the 20 of `alp-8` did.

What differs between ours and C was read line by line for `alp-8` with one processor; for the starts with two processors and for `alp-9` by kind.

On 2026-12-29 the ten ordinary sets ran on `alp-10` (no function of a C unit in C; sha256 of its bzImage 839535578704…), once with one processor and once with two. All 20 starts came to their end. The differences were read line by line; what one start could not tell was repeated on both kernels, and is in the table.

On the same day they ran on `alp-11h`, the kernel whose Rust is hardened as the C is (`plan/HARDENING.md`), judged against the same two starts of C: 20 starts, all came to their end, and the only complaint in any is the one C has there too. What it says that `alp-10` had not said was read line by line, the rest by kind:
clocks, sizes, the order of two processors, and `kprobes/blacklist` with 762 names (the pieces that clear registers are among them). `/proc/self/stack` shows c2r's own entries around `do_syscall_64`. No difference is the hardening's as far as I can read them. One part ended early:

**`asks` ended by signal 1, and that was this program's own fault.** The part left two orphans behind that ended half a second later. If one ended while a child of the part stood stopped, the kernel hung the whole process group up, as POSIX has it. It hit once, with two processors on a loaded host.
Two copies that wait 0.37 and 0.4 s before that place, one start each, get the signal on C's kernel both and on `alp-11h` one of them. The part now waits for its two children: the same copies then come through on both kernels, 4 of 4. The set repeated on `alp-11h` with the program as it was came through too, and says what C says but for one line of the log that stands in the next part.

**Three differences are the translation's.** The first: the functions that hand a trace point to perf don't return early when nobody listens. The kernel's text asks `__builtin_constant_p` there; gcc answers yes, c2r no, and the question is dropped. In C's object 506 of the 507
functions that ask for perf's buffer have a jump before that call, in `alp-8` 84 of 522. It showed in one place: perf's record of `kyber/kyber_latency` has four bytes nobody writes, which are 0 in C and a clock's value in ours. That fits the record of
`timer/timer_expire_entry`, written with no listener; I haven't proved that this event wrote it. No other word of a record was wrong. `alp-9` and `alp-10` have it too.

The second: in perf's record of six trace points, the address given as the trace point's caller is another (`devlink_hwerr`, `devlink_trap_report`, `devlink_health_report`, `devlink_health_recover_aborted`, `devlink_health_reporter_state_update`, `device_pm_callback_start`). gcc puts `do_perf_trace_X` into `perf_trace_X`; ours keeps the two apart, so the address lies in `perf_trace_X` itself. C leaves that to the compiler, and nothing else in the record is touched. `alp-8` to `alp-12` have it; it was read in the code of both kernels, not seen in a transcript.

The third: at the very end of a program's memory our kernel is stricter. Where a buffer begins inside that memory and runs over its end, gcc's kernel begins the work and then fails, sometimes having cleared or counted the part before the end; ours refuses at once. A futex at exactly the end's address, 0x7ffffffff000, answers "nobody waiting" in gcc's kernel and EFAULT in ours. Ours never accepts what gcc's refuses.

One cause is behind it. Before the kernel touches a program's buffer, it tests whether the buffer lies in the program's memory. Where the size isn't one number but is known to be small, gcc decides while compiling that it's enough to test where the buffer begins; our Rust tests its end too. The source allows both. This was read in the code of both kernels, and two such calls were run in an emulator; none was tried on a booted kernel. The places were looked for by a pattern, and that the list is complete is not proven.

**One start of `alp-8` stood still and is not explained.** Set s4 with two processors: in the part `hotplug` the watchdog said "soft lockup - CPU#0 stuck" 17 times, until the limit. It was seen once. `hotplug` was then repeated within one start, alone and after the other parts of its set, in most starts with the kernel told to stop at a soft lockup: it did not come again in 10,435 rounds on `alp-8` (56 starts) and 9,214 on `alp-9` (49 starts), and C never showed it in 9,440 (47 starts). The whole set was started 60 times more on `alp-8`, and each start came to its end. That does not say whose fault it is.

**One start of C didn't come to its end either**, on 2026-12-29: set s5 with two processors, in the part `perf`. 7 more with this part and one of the whole set did. It doesn't explain the stand of `alp-8`.

**One more stand is not the translation's.** One of 17 starts of `alp-8` that sleep (`sleep2`) stopped at the very end, none of 13 of C. The power had been switched off right after waking. A start made to hit that moment (one sleep, then the power off 270 to 300 ms after waking)
stopped so on both kernels: C once in 42 starts, `alp-8` once in 42.

The other differences, by their cause:

| difference | cause |
|---|---|
| the order of `dynamic_debug/control`, the numbers of events | the order of tables in the image; `alp-9` has C's order |
| `kprobes/blacklist`: 706 names in C, 711 in `alp-8`, 723 in `alp-10` | functions gcc put into one |
| names of callers in stacks, `call_site` of an allocation, frames in a BPF program's stack | which function is put into which |
| free memory, blocks of a file system, page numbers | the size of the image |
| times, counts of interrupts, pressure, seconds a file was dirty, clock sources | the clock |
| what swap, ksm, khugepaged and the killer for want of memory counted | when they came to run; other starts of C vary there too |
| with two processors: which one was first at a lock, a queue, a thread | the two processors |
| `peaks` with two processors: the killer called when the limit is set to 0, or not | whether the other processor has given back its reserve in time: C said yes in 4 starts of the whole set and no in 4 of the part alone, `alp-8` no in 1 and yes in 2 of 3 |
| with two processors: which maps of the part before `bpfiters` still finds | when they are freed: C has three forms in 8 starts, `alp-10` the same three |
| with two processors: whether two of the first sixteen answers of `uring: every call with nothing` are the workers' | the second processor: C in 2 of 52 starts, `alp-10` in 4 of 52 |
| `evtrace` with two processors: 64 kB more shared memory in every process the killer took | C in 3 of 7 starts of these parts, `alp-10` in none of 7, but in the one of the whole set |
| `thp: split`: a huge page still there | C in 2 of 15 starts of the part alone, `alp-10` in none of 15, but in one of the whole set |
| `probes`: the word `$stack1` | what lies above the return address: in C the gap of the randomised stack, which nobody writes; in ours a saved register, always 0 here |
| `packed`: "capacity change" lines begin with the other of a pair | the limiter lets ten through in five seconds |
| `owndisk`, one start of `alp-9` with three sums of files read back and one of `alp-11h` with two | our own disk's fault, see the last section; the sums are those of a file read in two requests, reckoned after |

Of the 37 starts with words of their own 24 say what C says word for word. The other 13 differ in lines of the clock, in where the console was cut, in addresses and names by the size of the image, and in what stood in memory when all of it was printed
(`sysrq`, `oops`, `fall`).

## What is not reached, and why

Of the areas this program is for (`kernel`, `mm`, `fs`, `block`, `io_uring`, `ipc`, `lib`, `security`, `init`, `certs`) 12,683 functions had never been entered; 5,714 are left after the three programs. By their names:

| why | functions |
|---|---|
| wrappers of trace points nothing here sets off, or not in the way that wrapper is for | 1,185 |
| weak twins: the default of a function that another unit replaces; no caller comes to them | 642 |
| calls that stand in no table of calls: the wrappers for the other word size | 199 |
| made by the translation: checks of a warning's arguments, second bodies | 176 |
| undoing: exit, unregister, destroy | 155 |
| calls of the 32-bit table left out on purpose (`tkill`, `tgkill`, `reboot`) | 3 |
| the rest, not looked at one by one | 3,354 |

What can be said of the rest by its units:

- 291 are zstd's.
- 114 are of `kernel/irq`: mostly chips, per-processor and non-maskable interrupts that this machine hasn't got.
- 29 of `kernel/bpf/offload` and 36 of `io_uring/zcrx` need a network card that can do it. 23 of `kernel/dma/swiotlb` need a device that can't reach all memory.
- 408 are of `kernel/bpf`, 248 of `kernel/trace`, 122 of `kernel/sched`, 95 of `kernel/events`, 444 of `mm`, 408 of `fs`. They are the next program's list.
- `arch/x86` (2,866 left) and `drivers` (4,251 left) were not this program's work.

Not covered either:

- AppArmor is entered by the policies `armor` makes, no more.
- Sleep, crash and the other starts of this program with words of their own ran on `alp-8` only.
- Each start of ours was run once with one processor and once with two, against two of C. What differs only now and then can be missed.
- The disk of our own module changes each byte by the number of the first page of its request, not of its own page. Where a file is written in one request and read in two, the sum read back is another, on C too. It should count by page; that is not changed here.
