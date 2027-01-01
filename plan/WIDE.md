# The wide program

One first program, `init/wide/`, for two C kernels: B4's and Alpine's (alp, tree a). It asks what the other boots leave out, so that units that stand in
Rust can be judged by more than a start. `bin/boot-wide b4` and `bin/boot-wide alp` boot it and judge it against `ref/wide/`; a boot takes 20 to 35 seconds and less than 1 GiB.
**"Entered" means that a function ran**, not that what it did was judged. What is judged is the transcript: every line is a result, held byte for byte.

## Why B4 and not K0

K0 has no ELF loader, no initramfs, no /proc and no block device: it starts no program, so nothing can ask it for more, in C or in Rust.
Of K0's 539 C units 536 are in B4's kernel too, but **only 9 of them with the same text after the preprocessor**: what is printed in Rust for K0 is not a unit of B4's or of Alpine's kernel, and is printed
again for each. A unit is judged here once its Rust is made for this configuration.

## What it could enter, and what it enters

Counted before the program was written, by the calls between the functions of B4's image (an upper bound): 2,045 functions of K0's units that no boot entered and a program might; the honest estimate was 1,250 to 1,600.

**Measured, 2026-12-26 18:42 UTC**, the machine stopped once at each function's entry, the transcript judged in the same boot:

| | B4's kernel | Alpine's kernel |
|---|---|---|
| functions of C units in the image | 14,735 in 774 units | 48,778 in 2,230 |
| entered by the other boots (B4: six of `bin/reach`; alp: five) | 5,409 in 606 | 15,443 in 1,804 |
| entered by this program | 7,256 in 613 | 10,673 in 1,283 |
| **of these by no other** | **2,244**, in 32 units the first | **2,090**, in 4 units the first |
| together | 7,653 in 638 | 17,533 in 1,808 |

Against the bound, which counts the keyboard's boot too: 1,541 more functions of K0's units (5,827 of 11,022 together) and 671 of B4's own (1,881). `ref/reach.tsv` and
`ref/reach-alp.tsv` have a column `wide`; they count a unit by its source, the table above by its object, hence small differences (alp: 17,460 in 1,787 there).

For the Rust that exists: of the 975 functions of the 21 units that the ladder prints first for B4, 711 are entered (470 by the other boots), in all 21 units (19).
Of the 1,101 functions of the 81 units of the first batch for Alpine's kernel, 301 (394 by the others, 462 together), in 61 units together (60): there this program adds functions, not units.

What is missed in K0's units and in B4's own, by the first reason that fits (a rule over names and places, read and not run; a unit a row in `ref/wide/missed.tsv`):

| reason | K0's units | B4's own |
|---|---|---|
| no way there from a call, a fault or what a boot runs | 2,099 | 641 |
| another machine: a processor, bus or device that kdvmm has not | 1,365 | 29 |
| none of the others fits: a program might | 819 | 845 |
| called by drivers or by configurations that this image lacks | 410 | 128 |
| runs in the start alone, under no command line used | 333 | 53 |
| a broken kernel, a machine check, memory that fails, and their reports | 127 | 43 |
| a second processor, suspend, memory that comes and goes | 42 | 13 |
| all | 5,195 | 1,752 |

## The parts

Each is a process of its own with a limit of a minute; after each the kernel's log is read for complaints of itself (0 on both). The order is by use: first the parts that ask the units
that ladder's list for B4 and Alpine's batch have in Rust, then the rest.

| file | parts | what is asked |
|---|---|---|
| `files.c` | descriptors, reading, opening, piping, lists | locks, leases, owners, vectors, offsets, splices, `openat2`, watches, directories, asynchronous I/O |
| `mounts.c` | namespaces, mounts, running | each kind of namespace made and entered, mounts old and new, spread, moved, another root; programs of a few instructions begun, crooked ELF files refused, a core |
| `waits.c` | epolls, futexes, signals, forks, clocks | nested sets, the older and the newer futex calls, owned ones, ends of a robust list; queued signals, stops, groups; `clone3`, descriptors of processes, orphans; the clock set and bent, timers |
| `terms.c` | terminals, port, screens | a pair with a session, every key and setting; the serial port; the screen read back by its file |
| `own.c` | attributes, memory, tracing, users, classes, counters, asking, tables | a file's words and lists of rights; each advice, `mremap`, `userfaults` (refused: neither has it), swap; another process followed; powers; the scheduler's classes; perf; `prctl`; every readable file of /proc and /sys |
| `odds.c` | odds | calls that may be missing, by number; files without a store; ranges, freezing |
| `x86.c` | exceptions, processor | each fault with its signal, code, number and error word; the old place of three calls; the 32-bit ways in; the state in a signal's frame, whole and crooked; tables of segments, ports, keys, the vdso |

What the kernel refuses is asked too; an error in the transcript is then the expected answer.

## One binary, two kernels

Of the program's 750 lines **730 are the same on both kernels**, 20 differ by the configuration: `ref/wide/kernels.tsv` has each with both answers and the setting that makes it (calls that
B4's kernel lacks: 3 lines; files of /proc: 7; the 32-bit ways in: 2; the rest one each). The settings were read in both configurations; that a setting makes the line is our reading, not an experiment.

`bin/boot-wide --controls` holds the two records line against line: they must be as many, with the same words, and differ in the lines of the table and in no others; a row too few and one too many are refused.
Each record has a second boot that passes; six values changed and six lines lost are refused by name, on both.

## A kernel with units in Rust

`bin/boot-batch NAME wide` boots a batch of the ladder, on B4 or on Alpine's kernel, with this program and the recorded archive, and judges it by the C kernel's record. Since 2026-12-27 kernels with units in Rust have run it and passed: those of B4 up to `b4-773`, and Alpine's from `alp-2` to `alp-12h`
(`results/k4/boots/NAME/wide.txt`).

## Choices, not ruled

- Three words on the command line that B4's boot has not: `vsyscall=xonly` (else the old place of three calls only faults), `slab_debug=FZPU,dentry` (the checks of one slab), `nokaslr`. So this is B4's image, not B4's boot.
- The kernel's messages are kept from the console while the program runs, but for the keys of last resort, which print ten headings; 60 ms lie after each, so that they stay in order.
- Alpine's kernel has its disk's driver and ext2 as modules: the archive carries the three beside the program, which loads what it finds.
- Lines that depended on time were changed until the boots agreed, not put into a class: who sees a stop, a continued child, a free screen or a stopped terminal first; how long a clock runs before it counts. After that ten boots of Alpine's kernel had the same lines, one line was still found by the
slower, traced boot and changed too; since then two boots and a traced one of each kernel agree.
- **Three lines still depend on time** (counted on 31 December, when a boot of `alp-12` was refused for the first of them). A copy of the program ran one part hundreds of times in a boot:

  | the line | what strays | gcc's kernel | `alp-12` |
  |---|---|---|---|
  | `tracing`, "on:" | a dead child's signal is told one stop later, or not at all | 5 of 600 passes | 3 of 450 |
  | `terminals`, "its other half after that" | the bytes are asked for before the kernel's worker has brought them | 2 of 796 | 2 of 796 |
  | `terminals`, "as packets" | the first byte tells of another change | 3 of 796 | 0 of 796 |

  All parts, run 52 times more on each kernel, showed no other line that changes. A boot that is refused for one of these three says nothing of the kernel; it is to be run again, and said. The program will be changed so that they don't depend on time.
- It isn't for a host: as any process but 1 it says so and ends.
