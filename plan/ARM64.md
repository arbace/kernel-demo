# arm64

**State, 2026-12-29: Alpine's kernel for arm64 boots in an emulator with all of its C in Rust but one file and one function, plain (`m2n` below) and with the protections that C's build has (`m2h`), and three programs that test what they do print the same as with the kernel in C.** The records are in `ref/arm64/`,
and `bin/demo check` holds them. `bin/arm64-kernel` links such a kernel ("Linked here" below) and `bin/arm64-round` boots it ("The round"), both from files of a store that this repository doesn't hold. Much of this page speaks of the first one with Rust, of twenty-two units, whose functions were counted. The other pages are about x86-64.

## What was booted

Linux 7.3.11 in the configuration of Alpine's `linux-virt` for aarch64. One kernel is all C, by gcc 15.2.0 and GNU ld. The others are the same objects linked again, with those of some units
replaced by what rustc 1.99.1 made of c2r's Rust. With gcc's own objects in every place the same linking step gives the C kernel's image byte for byte. Digests and sizes: `ref/arm64/kernels.tsv`.
GNU ld and Arbace's own linker make the same Image and System.map of the same objects, for the C kernel and eight kernels with units in Rust, the two recorded ones among them: `ref/arm64/linkers.tsv`, measured on 2026-12-29 ("Linked here" below). The image with
twenty-two units is not among them. That it, too, came out the same from both is reported, without a record here; the kernel's table of its own symbol names was then taken from the first link, not made by Arbace.

| unit | what it is | functions entered: six units, second program | twenty-two units, second program | all four programs | and with later processors |
|---|---|---|---|---|---|
| `arch/arm64/kernel/entry-common.c` | exceptions, interrupts and system calls, from the first C code on | 17 of 68 | 20 of 68 | 28 | 34 |
| `kernel/entry/common.c` | the way back from an interrupt | 3 of 9 | 3 of 9 | 3 | 3 |
| `kernel/signal.c` | signals | 70 of 150 | 70 of 150 | 102 | 102 |
| `kernel/futex/core.c` | futexes | 23 of 30 | 24 of 31 | 27 | 27 |
| `fs/eventpoll.c` | epoll | 27 of 39 | 27 of 39 | 30 | 30 |
| `security/apparmor/af_unix.c` | AppArmor's checks of unix sockets | 8 of 13 | 8 of 13 | 8 | 8 |
| `kernel/futex/pi.c` | futexes that lend priority |  | 10 of 13 | 13 | 13 |
| `kernel/futex/requeue.c` | futexes: waiters moved to another |  | 3 of 6 | 4 | 4 |
| `kernel/futex/waitwake.c` | futexes: wait and wake |  | 9 of 13 | 10 | 10 |
| `kernel/softirq.c` | the work put off by interrupts |  | 22 of 78 | 43 | 43 |
| `kernel/time/hrtimer.c` | timers, the exact ones |  | 30 of 48 | 37 | 37 |
| `kernel/time/timer.c` | timers, the ordinary ones |  | 32 of 143 | 111 | 111 |
| `net/unix/af_unix.c` | unix sockets |  | 41 of 77 | 61 | 61 |
| `arch/arm64/mm/fault.c` | page faults |  | 13 of 23 | 16 | 17 |
| `arch/arm64/kernel/traps.c` | undefined instructions and other traps |  | 5 of 57 | 14 | 19 |
| `arch/arm64/kernel/debug-monitors.c` | breakpoints and single steps |  | 10 of 28 | 15 | 15 |
| `arch/arm64/kernel/process.c` | the switch from one thread to another |  | 12 of 28 | 23 | 24 |
| `arch/arm64/kernel/ptrace.c` | tracing, a program's registers |  | 12 of 74 | 60 | 65 |
| `arch/arm64/kernel/syscall.c` | system calls |  | 4 of 6 | 5 | 5 |
| `arch/arm64/kernel/smp.c` | processors, and the calls between them |  | 14 of 41 | 26 | 26 |
| `drivers/irqchip/irq-gic.c` | the interrupt controller GICv2 |  | 17 of 45 | 20 | 20 |
| `drivers/clocksource/arm_arch_timer.c` | the processor's timer |  | 17 of 45 | 20 | 20 |
| together | | 148 of 309 | 403 of 1,035 | 676 | 694 |

Entered means that the first instruction ran. It does not mean that the function is right. The second program was counted on the machine `gic2` below, and so were the first and the third for the
column of all four; the fourth on `gic2`, `gic2-smp2` and `gic3-smp2`, and for the last column on `max` too. Names: `ref/arm64/entered.tsv`. Seven functions and variables of three units stay in C,
compiled by gcc (`ref/arm64/units.tsv`).

**Why the other 359 were not entered.** The reasons are sorted by the functions' names with a look at their callers, not proved one by one. Eighteen of them were entered on `max`.

| functions | what would have to be there |
|---|---|
| 63 | a fault of the kernel itself, of the memory or of the machine, or the kernel's own debugger |
| 46 | more of what 32-bit programs may ask (the third program has a small one) |
| 42 | another machine: ACPI, a second interrupt controller, a guest's hypervisor, a processor with a known fault, another timer |
| 36 | another part of the kernel, a driver or a module, that calls them; a program cannot |
| 27 | a later processor, with instructions these do not have (15 of them ran on `max`) |
| 27 | a tracer set on the trace point's own empty function |
| 19 | nothing: they are the compiler's copies or parts of a function, without a call in the source |
| 17 | a tasklet, an old way to put work off, which nothing here uses |
| 13 | suspend and resume, another way to power off, a processor that dies in trouble |
| 8 | a bpf program that walks over the sockets; a program could do it, ours do not |
| 7 | nobody calls them on this machine |
| 6 | five rarer calls (such as `kcmp` on an epoll); a program could make them, ours do not |
| 5 | a policy loaded into AppArmor |
| 3 | a race of two threads, not brought about |
| 40 | not looked into; most stand beside a path that did run |

## What was compared

Four programs of ours ran as process 1. The first, a small one (`init/arm64/small`), is not in this record; its boot counts for the last two columns above alone. The others print each answer they get (`init/arm64/`):

- **the second**, seven parts: signals, faults, futexes, epoll, unix sockets, child processes, tracing;
- **the third**, fourteen parts: undefined instructions, faults, stacks, copies from bad addresses, clocks, what is kept of a thread, settings, filters of system calls, register sets, single steps, breakpoints and watchpoints,
  programs (a 32-bit one too), the kernel's files, and, where there are two, a processor switched off and on;
- **the fourth**, fifteen parts: timers of every kind and thousands of them at once, futexes with their newer calls, locks that lend priority, unix sockets in depth, a second processor under load, taken away and brought back,
  trace points, rarer signals, and what only later processors have: signed addresses, tagged memory, long vectors.

QEMU 11.1.4 ran them on these machines:

| machine | processors | time | programs |
|---|---|---|---|
| `gic2`: interrupt controller GICv2, Cortex-A53 | 1 | counted in instructions, not the host's | second, third, fourth |
| `gic2-smp2`: the same | 2 | runs with the host's | second, third, fourth |
| `gic3`: GICv3, Neoverse N1; its interrupt driver is another one, in C | 1 | runs with the host's | second, third |
| `gic3-smp2`: the same | 2 | runs with the host's | fourth |
| `max`: GICv3, everything QEMU's processor can do | 1 | counted in instructions | fourth |

`bin/judge-arm64 KERNEL PROGRAM MACHINE` holds a console (399 to 420 lines with the second program, 1,058 to 1,079 with the third, 673 to 749 with the fourth) against the C kernel's with the same program on the same machine, byte for byte and in order.
**No line of the program's own may differ.** Of the kernel's lines some may, each checked by a rule of its own (`test/classes-arm64.edn`): figures that follow from the image's size, the symbol of the interrupt
handler, the host's clock, the place of seven lines that another thread prints, and what the kernel says while the third program provokes it: numbers of processes, times, and the registers of four processes that fall, whose
stacks begin at random places. Kernel and program write to one console, so a line of the kernel's may even fall between a line of the program's and its end; the judge takes it out there and holds it against C's.

- **The kernel with twenty-two units passes with all three programs on every machine they ran on**, the one with six with the second program, which alone it was given. The C kernel's own second boots with the third and the fourth
  pass too.
- **A planted fault is refused**, with the second program and with the fourth. In the Rust of `kernel/futex/core.c` one operator was changed by hand, where the kernel marks a lock whose owner died. Before each boot it was written down which lines of the
  program would be wrong: two of the second's, one of the fourth's. Those were, and no other (`ref/arm64/foretold.tsv`). It is one fault, in one unit: for the other parts of the programs nothing was planted.
- `bin/judge-arm64 --controls` also changes good transcripts in 51 ways, and gives the judge another machine's or another kernel's. It refuses each.

### The first kernel linked by Arbace itself: `m1`

On 2026-12-29 a kernel ran with 1,694 units in Rust and the 24 of nVHE (KVM's part at EL2), **linked by Arbace's own linker**. Its other objects are gcc's. It passes the judge with the three programs on every machine of `boots.tsv`, ten boots.
Wider sessions, whose transcripts are not here, are in `ref/arm64/sessions.tsv`: devices, network, C's modules, KVM guests, four processors, panics, Arbace's own arm64 machine. No fault of the translation was found in them.

The kernels before it had the C kernel's layout, objects of Rust in the places of gcc's. This one has a layout of its own, so four rules of the judge had to be put anew. The first is as strict as before. **The other three are bounds set after the boots were seen:**

- *Sizes.* `kernels.tsv` holds the kernel's own sizes, and the judge asks for exactly those.
- *Free memory at the line "Memory:".* On `gic2` it may be more or less than the sizes explain by one whole step of the processor's own list of free pages, 252, 504 or 1,008 KiB, and by nothing between. Pages on that list aren't counted as free. The kernel fills it from the
  zone by a batch, 63 pages on this machine for the C kernel and for `m1` (`batch: 63` in `/proc/zoneinfo`), and doubles that while pages are only taken: 63, 126, 252. All three boots of `m1` here have 1,008 KiB more, which is 252 pages (`second-gic2`, `third-gic2`, `fourth-gic2`); the two smaller steps
  and the ones downwards are allowed by this reasoning, no boot showed them. That such a step is the cause is an inference: the figure fits exactly, but how long the list was at that line was not measured. **The C kernel never showed it on this machine**: in 476 of its 478 boots kept the figure is one and the same,
  in the other two it differs by 356 KiB, which is no such step and is not explained. An earlier kernel with Rust showed the 1,008 KiB first, when nothing but nVHE's object had changed.
- *The place of a kernel's line among the program's.* Seven lines away is allowed, before it was four. One boot needs it, `m1`'s `third-gic2`, for one line, "Enabled cp15_barrier support". In 94 boots of the C kernel on this machine no line moved by more than three,
  and this one by one. On `gic2-smp2` and `gic3` the C kernel prints it at the very place where `m1` has it here; on `gic2-smp2` other lines of the C kernel's moved by up to eight between two of its boots.
- *A kernel's line inside one of the program's.* The end of the program's line may now follow after several whole lines of the kernel's, not only after one. One boot needs it, `m1`'s `third-gic2-smp2`. The C kernel's console does the same: 58 times in 198 kept boots of the third program, with up to 17 such lines.

For each of the three a control lies just outside the bound and is refused: 4 KiB more and 4 KiB less, eight lines, a program's line in between, and no end at all.

### All of the kernel's C in Rust, but one unit: `m2`

On the same day a kernel ran with **every C unit that has code in Rust, but `lib/crc/crc64-neon.c`**, whose vector instructions the translation refuses by name: 2,054 units of the kernel proper, the 43 that run before it or beside it (the EFI stub, the first mapping, the vDSO), and nVHE's 24.
gcc's remain that one, one function of `arch/arm64/kvm/nested.c` (`this_cpu_reset_vncr_fixmap`, an assembler statement; `ref/arm64/left.tsv`), and 16 units without any code; 52 objects are assembler, as in C's kernel. Arbace's linker made the kernel, the vDSO and nVHE. GNU ld makes the same bytes of the same objects (`ref/arm64/linkers.tsv`), and so for `m2n`. Compiled plain, without the protections that C's build has.

- **It passes the judge with the three programs on every machine of `boots.tsv`, ten boots**, and no bound had to be moved for it. It needs two of `m1`'s, at the very same places: 1,008 KiB more on `gic2`, and the seven lines of `third-gic2`.
- **No fault of the translation was found in the wider sessions** (`ref/arm64/sessions.tsv`). Where a script counts the lines that differ from the C kernel's, it counts none: devices on seven machines, network, C's modules, KVM guests plain and protected. The rest was read by hand.
- New among them: `getrandom` by the vDSO; what `/proc/PID/wchan` and `/proc/PID/stack` say of sleeping tasks; and plain faults inside the kernel, by five small modules (a read near address 0, a write to its own code, a jump to 0, an undefined instruction, a null task given to the scheduler).
  Each fault ends the task that met it and the machine goes on, in both kernels, with the same message but for the call trace, the processor's flags and the places inside the kernel's own functions.
- A call trace of these kernels names functions that C's doesn't have, such as `__schedule.c2r_ra`: helpers of the translation, named after the function they belong to.

### The recorded kernels: `m2n` and `m2h`

Two kernels are recorded for arm64, a row each, as `alp-11` and `alp-11h` are for x86-64: `m2n`, plain, and `m2h`, the same units compiled with the protections that C's build has (next section). Beside each stands a whole round of nearly the same kernel: `m2`'s for `m2n`, and for `m2h` that of its first link, which differs in one unit.

`m2n` is `m2`'s code and data. 654 static functions got the name that gcc gives their counterparts, with `.isra.0`, so the kernel's own table of names is 3,168 bytes longer, and what stands behind it moved by up to 4 KiB. **`m2n` is arm64's recorded plain kernel; `m2`'s full round stands beside it as the round of the same code.**

`m2n` itself passed the judge with the ten boots, **but one rule had to be widened after the boot was seen.** When the third program's bound process loses its processor, the kernel says on which one it stood last. `m2n` said `cpu0` there once, on `gic2-smp2`, where C's transcript has `cpu1`: that is a process which had not yet run on the processor it was bound to.
C's kernel varies there too: of 169 such lines looked at in its boots, 166 say `cpu1`, two `cpu2` (with four processors) and one `cpu0`, on this same machine; that it had not yet run there is read from the source, not seen. The judge now accepts a processor that the machine has; `cpu2` is refused there. Every other bound is `m2`'s.

It then ran a short session: one and four processors, devices from a device tree, the network, KVM guests plain and protected, two panics, `getrandom`, sleepers, the five fault modules, Arbace's own machine once, and 38 modules, C's and the Rust ones linked with the new names.
No line differed that the C kernel doesn't show too. `/proc/kallsyms` was asked for 26 names, two of them new or changed, and each stood as in the kernel's table of symbols. The call traces of the faults and the stacks of the sleepers now say `invoke_syscall.isra.0` and `el0_svc_common.isra.0`.

### The hardened kernel: `m2h`

On 2026-12-29 the same units ran **compiled with the three protections that C's build has**: the guard of the stack, signed return addresses, registers cleared before a return; one function, `__request_module`, has them only in part (`plan/HARDENING.md`). 2,054 units of the kernel proper, the 43 early ones and nVHE's 24, linked by Arbace's own linker. It was linked twice that day: the recorded link (Image `d68f2288ac49`) has another object of `kernel/module/kmod` than the first (`766a4bbcf71a`), and the same objects else. Its code is 13,632 KiB, `m2n`'s 12,224, the C kernel's 14,208.

- **Both links pass the judge with the ten boots, after three rules were widened for them,** two for the first and one for the recorded one. All three differences were looked into with further boots, whose transcripts are not here:
  - *Two lines the other way round.* The fourth program asks the kernel by `/proc/sysrq-trigger` where its processors are; the kernel's line and the program's next one come from two printers. The recorded link had the kernel's line first on `max`, C's transcript has it second.
    The C kernel does both: in six boots on `max` at several rates of counting instructions its own line came first in four, and `m2h` did the same at each rate. The recorded link at the record's own rate gave the other order in a second boot. The judge now takes that one line as it takes the kernel's others there: it must stand once, near its place in C's transcript.
  - *The bit SSBS in an oops, on one processor.* The first link had it set in one of four falls on `gic2`, C's transcript and the recorded link's in none. The kernel sets it when it switches to a process, so it tells of a switch before the message (its source says so). Where instructions are counted at another rate, or not at all, the C kernel sets it there too, in seven of eight boots.
    A kernel with a link of its own may differ in this bit on `gic2` now; before, only on `gic2-smp2`. Any other bit, or this one on `gic3`, is refused.
  - *4 KiB less at the line "Memory:".* `m2h` has one page less than its sizes explain, in every boot but those on `gic2`; the C kernel and `m2n` have none less, in 17 boots each on three machines and at several rates. **It comes from where the kernel ends**: `m2h` ends 256 KiB before a boundary of 2 MiB; C's has 1.6 MiB of room there, `m2n` 1.7.
    That was shown with C's own kernel: linked with unused memory at its end so that it ends 256 KiB before a boundary, it lacks the same page on the same machines; with 1.1 or 1.75 MiB of room it lacks none (two boots each on three machines, `ref/arm64/memory-end.tsv`).
    Why the end matters is read from the source: the stacks of the first threads are mapped right behind the kernel, and what lies past the boundary needs one more table. The table itself was not looked for in memory, and how near is too near is reckoned, not tried. The judge asks for exactly this page of a kernel that ends so (less than 480 KiB before the boundary, the stacks of 15 threads), and on `gic2` it may be seen or not. 4 KiB more or less than that are refused.
- **The whole round, by the first link, found no fault of the translation**: 101 machines beside the record's ten, on 97 of them every line as in the C kernel. On the other four, nine lines in all were read by hand (`ref/arm64/sessions.tsv`): each is a matter of timing, and the C kernel was seen to print the same at another time or at another rate of counting instructions.
- **The recorded link had a short session**: the 18 machines of `short`, the 38 modules in C and in Rust, `smash`, and 25 names asked of `/proc/kallsyms`, `__request_module` among them. Nothing was wrong; one machine printed one of the lines already read in the first link's round, a worker's last work.
- **All three protections work in it as in C's kernel** ("The protections at work", below).
- **What it lacks of them:** x16 and x17 aren't cleared, on purpose. One function, `__request_module`, c2r's entry for an open list of arguments, leaves x7 at its return and has no guard; the function that it calls has one. The 38 modules in Rust that it loads aren't hardened.
  Two judges that share no code read the whole kernel, the recorded link of it, and have these two findings alone that are real: `bin/lib/harden_arm.py` over the objects, and a second one over the linked kernel (`plan/HARDENING.md`, "The whole arm64 kernel" and "A second judge"; `ref/arm64/second-judge.tsv`).
- **Its texts are kept, but not here.** The 2,097 units' Rust, 1.03 GB, is in the store as `arm64/texts/m2h-texts.tar.xz` (14 MB, SHA-256 `e3352df58dad9048e2f4b8a5f4d8dd4787aeb08b9d4d8f3eba1982b29d15b01f`),
  with a list that names for each unit the digest of its text and that of its object, the one in `ref/arm64/units.tsv`. They are translations of the kernel, so GPL-2.0, and not part of this repository.

### The round: `bin/arm64-round KERNEL-FOLDER`

One command makes the round again: it boots the folder's `Image` and the C kernel on the same machines, with the same programs, and compares what they print. `record` makes the ten boots that `bin/judge-arm64` judges. The other parts are the first six programs, ACPI, devices on seven machines, the network, KVM guests,
38 of C's modules and the same 38 in Rust, an SMMU, the boot before the first line, the EFI stub, four processors, panics with SysRq's keys, `getrandom`, sleepers, faults, Arbace's own arm64 machine, names looked up in `/proc/kallsyms`, and the protections (below). `short` is a choice of them, for a kernel whose code has already been through the whole.

- **What it compares:** every line, as often as it comes. Left out is what follows from the build or the clock: process numbers, which processor a line was for, addresses in an oops, places inside a function, sizes of memory, times. A call trace's functions are left out too, so a wrong one is not seen here. The C kernel is booted twice, and up to six times when a line differs:
  a line that one of its boots has as often is no difference. What is left is printed, to be read by a person. A boot without its end, or with another number of alarms than C's, is wrong.
- **What it starts from** is in the store's `arm64/round`, held to `pin/arm64-round.tsv`. Five programs are made from their sources here (`init/arm64/random`, `sleepers`, `names`, `faults`, `smash`, by `tiny-make.sh`). The first, the fifth, the sixth, the devices' program with its ACPI tables, the network's and the two with KVM guests are made by `later-make.sh`.
  On x86-64, with clang and lld 23.1.5, the devices', the network's and the guests' archives and the tables came out byte for byte as pinned. The first, the fifth and the sixth were built by gcc 15.2.0 on an arm64 host, and were not built again here.
  **Still missing is the source of the program that loads the 38 modules**; the modules themselves are the kernel's and stay in the store. So without that store the whole round can't be made yet.
- `bin/arm64-round --enter` writes a kernel's rows and transcripts into `ref/arm64/`. `bin/arm64-round --controls` tries the comparison on the transcripts here: `m2`'s pass, and with one thing wrong each they are refused.
- The rows of `m1` and `m2` in `sessions.tsv` were made before this command, by the scripts it was written from.

### The protections at work: `smash`

The C kernel is built with three protections; `m2h` has them, `m2n` hasn't. The part `smash` shows each on the kernel's own code, not on a module's: `kallsyms_on_each_symbol` has an array of 512 bytes in its frame and hands it to a function that its caller names. A module of ours names one, which then stands right above a frame of the kernel's.
The processor is QEMU's `max`, which signs return addresses; the older ones of the other parts don't, and there no kernel could show it.

| what is done | the C kernel and `m2h` | `m2n`, without the protections |
|---|---|---|
| the array filled to its end | goes on | goes on |
| written over its end | the machine stops: "stack-protector: Kernel stack is corrupted in: kallsyms_on_each_symbol" | the return goes to 0x41414141414141; the task ends |
| the frame's return address changed | the check of the signature fails (FPAC), the task ends, nothing of ours runs | it returns to a place of ours |
| the return addresses kept on the stack, of the kernel's own frames | all signed | bare, but `invoke_syscall.c2r_down`'s |
| x1 to x15 behind seven functions | nothing left but 0 and what the caller had put there | values of the functions' own left in each |

- **A program alone can show none of the three on a sound kernel:** it can't write into the kernel's stack, and the way back to a program puts all registers as they were. So a module is needed. Its loader goes on only as process 1 of a machine where nobody mounted `/proc`, with `arbace.guest` among the kernel's words, and the module does nothing unless that loader has written into it (`test/guest-only-test`).
- x16 and x17 are told, not judged: a call to a far place uses them, and clearing them is left out on purpose (`plan/HARDENING.md`).
- It shows the protections in one function's frame, in the frames of one system call and behind seven functions. That the other functions have them, but for those named above, is read from the linked kernel, not seen here.
- `planted` is for a kernel whose `fs/pipe` holds a planted overrun in `init_pipe_fs`: the guard must stop it while it starts, before any program. On 2026-12-29 such a kernel, `m2h`'s units with 40 bytes written into an array of 16 there (Image `a9fa71d33f51`), stopped so on two machines, with the guard's message naming `init_pipe_fs`. `m2n`, which has no such fault, is refused by this part.

## What a boot found

An earlier kernel, with fifteen units, did not pass, and its transcript is kept (`ref/arm64/fifteen/`). The kernel stopped nine times at its own check of copies to and from programs. That check is
meant only for copies whose size the compiler cannot tell. The translator had answered "cannot tell" for every caller of an inlined function, so a copy of eight bytes was checked that C never checks, and
the check refused it. **It was a fault of the translation.** The comparisons of the objects made before the boot had not shown it. The unit concerned, `arch/arm64/kernel/signal.c`, is not among the twenty-two.
Four of those (`kernel/signal.c`, `fs/eventpoll.c`, `ptrace.c`, `net/unix/af_unix.c`) have the same needless question in some places; there the check lets the copy pass.

The other way round, **one check that gcc's object makes is missing in the Rust**: on the length of a copy, in the 32-bit form of one system call in `kernel/signal.c`. The caller has already refused a larger
length just before, so nothing gets past it, but the second lock is not there.

## What it does not show

- Nothing of the functions that were not entered: 359 of 1,035, with all four programs (341 with `max`).
- **Protections only in `m2h`.** The other kernels' Rust has no guard of the stack, no signed return addresses and no cleared registers; gcc's C has them. The 38 modules in Rust that `m2h` loads were compiled without them too.
- On two processors with GICv2 the kernel sometimes tells of 248 KiB more memory at its start. **That is not the Rust's doing:** in 24 short boots made to see it, twelve of each kernel, it came once, under C
  (`ref/arm64/memory-smp2.tsv`). The judge allows that figure there and no other; why it comes was not looked for.
- One bit of a fallen process's state (SSBS) comes by chance, under C and under Rust. The kernel sets it in a process's saved state when it switches to that process (`ssbs_thread_switch`), so by reading the source it tells whether the process was preempted between its fall and the message. The judge allows it on two processors.
  With one processor and the time counted in instructions a kernel always has the same bits, but another build may have others: such a kernel's transcript the judge would refuse. `m1`'s and `m2`'s have C's.
- Nothing of memory order. arm64 lets a processor reorder more than x86-64 does, and an emulator does not show what real processors would. Eight units were read for it and no silent fault was found; that is a reading, not a test.
- **No kernel with Rust has run on a real arm64 processor.** The programs alone have, under Alpine's own C kernel: five parts of the second, 156 lines, one other than in the emulator (`ref/arm64/real-second.txt`); and the third
  without its last part and its 32-bit program, 641 lines, 100 of which tell of the processor itself. Of the other 541 four are other than in the emulator (`ref/arm64/real-third.tsv`). They are places
  where the emulator is laxer or built otherwise: an unaligned stack pointer or exclusive store that raises no fault, a counter's register that may be read, a protection of jumps that the emulated processors do not have. **What the first three do in the Rust was therefore not tried**; the protection of jumps was, by the fourth program on `max`.
  The fourth runs only as process 1, so it has not run on a real processor at all.
- **One comparison call by call has a record here**, of `m2n` over one boot with the small program (`results/compare/m2n-strict.tsv`; "`m2n` compared by the stricter judge", below). It holds the numbers of the whole run and no line a unit. Three older ones are reported only: below.
- **Randomness early in the startup.** The C kernel was built with gcc's plugin `latent_entropy`, as Alpine's is; it is not the case of x86-64, where the reference has it off (`plan/ALP.md`, ALP-D2). The plugin puts random numbers into two starting values and code into the functions of the startup that stirs
  them. A unit in Rust has none of that code. Neither of the two values stands in one of the twenty-two units. In a later kernel, with 144 units, one of them, `compiletime_seed`, is 64 bytes of zero and the other, `latent_entropy`, begins at zero. So a kernel with Rust units has less randomness early in the startup than the C kernel beside it,
  and those two values differ from C's by this cause, not by a fault of the translation. Since then Arbace puts drawn bytes there: the kernel with 1,643 units has them, and boots. The code that stirs them is still missing in its Rust units.

## The widest kernel, reported

**Not held by this repository's checks.** On 2026-12-27 a kernel with 1,643 C units in Rust, the rest C, was started in the emulator beside the kernel all in C, on the same machines with the same programs.

- **With a device tree:** 54 judged starts, 27 of each kernel, with six programs, on one processor and on two. All ended as they should, without an alarm of the kernel.
- **With UEFI firmware, ACPI tables and devices on PCI** (a disk, a network card, a USB controller with a keyboard and others): 15 judged starts with three of the programs, six of the Rust kernel and nine of C's. All ended so too.
- **That it boots doesn't mean that all its units have run.** Of the 200 units added last, 94 are reached by none of these boots beyond registering a driver or asking once for a device that isn't there, and 48 only by those with ACPI. This is by reading, not measured.
- That kernel was not compared with C call by call. An earlier one was, and a later one: the next two sections.

## Compared call by call, reported

**What this comparison doesn't see** (it holds for this section and the two after it, which were made with an older judge). It tells what a function was given, what it returned and what it stored, and what it wrote to a system register from a register. It says nothing of:

- the upkeep of the TLB and the caches (`tlbi`, `dc`, `ic`), and barriers (`dsb`, `dmb`, `isb`);
- the interrupt mask, set or cleared (`daifset`, `daifclr`), and `wfi`;
- what `hvc` is given;
- a store that stands on the other side of one of these.

If one of them is left out or different, the comparison still says "no difference". This is a limit of the comparison, not a fault found in the Rust. On x86-64 the limit is much the same (`plan/COMPARE.md`, "What the older comparison doesn't see"). A stricter judge compares these things; it has compared `m2n`, not the kernels of these three sections ("`m2n` compared by the stricter judge", below).

**Not held by this repository's checks.** On 2026-12-27 a kernel with 144 units in Rust and the C kernel were run on Arbace's own arm64 machine in software, and each call that both make was compared: what it was given, what it returned, what it stored (Arbace's `doc/asm/KERNEL-EMU-SURVEY.md`, §8).

- **With a small program, the whole boot:** 1,565,879 calls of 1,753 functions judged, 11 differences. Nine come from names of data that the comparison could not match, one is the kernel's own build number, one a pointer into a buffer on the stack. None was traced to a fault of a unit. In the order of the functions
  entered 2,700,074 events are the same and 4 places differ; the causes are such as a table sorted by addresses.
- **With the fourth program, only up to the place where the kernel prints its stacks:** 10,323,038 calls judged, 741 differences. 578 of them were the comparison's own mistake in naming bytes on the stack, corrected since; most of the others are names, texts of stacks and places in them.
  **What follows, some five million functions entered, is not compared.**
- A wrong result planted in one call was found by name, by an earlier state of the comparison.
- The two values of the plugin above were held to be equal in this comparison, so it says nothing of them.
- No build from here: the digests say which images were booted, but nobody can make them again with this repository alone.

## Compared call by call with 2,087 units, reported

**Not held by this repository's checks.** On 2026-12-28 the same was done with a kernel of which 2,087 of 2,105 C units are Rust, and the C kernel. **One wrong behaviour was found; it is in the order of a table, not in a function.** What the comparison doesn't see is said above ("What this comparison doesn't see").

- **The two images were made for this.** They are linked again so that every part has the same size and place in both. That Rust kernel is not the one that was started in the other emulator, but its units are the same. In it the entries of
  the linker's tables were put in C's order, so the rows below say nothing of that order. Both boot the small program to its end.
- **The one found: `earlycon=pl011,ADDRESS` takes another driver.** Two entries of the table of early consoles have the name `pl011`. The kernel takes the first, which is `arm,sbsa-uart` in C and `arm,pl011` in Rust. The second sets the line up anew: it writes 0x301 into the control
  register, which C's leaves alone. The cure is a step after rustc that puts the entries in C's order. The next kernel, with the same units, has it: started for 14 million instructions with the same words, it leaves the register alone as C's does,
  and nine of its tables were found in C's order entry by entry. The two images compared here don't have the step.
- **The whole boot with the small program:** 3,465,132 functions entered and bytes sent are the same, and 53 places differ. 2,948,888 calls of 4,328 functions were judged, with 170,998,157 bytes that they stored, and 165,892 are told as different:

| told as different | calls | in functions | how it was read |
|---|---|---|---|
| the results of `strcmp` and `strncmp`: how large they are, not their sign. It is the same assembly code in both, and the strings begin at other places in their words | 136,417 | 2 | the sign compared in all of them: the same |
| the sort of the jump table at the start: each kernel's table leads to its own code | 25,853 | 2 | the order that it leaves: by the addresses in both; six more entries lead to texts for debugging that rustc made twice |
| what is written into the code at jump labels, and where | 2,032 | 5 | one example of each kind |
| the sizes and names of functions, for the list of those that may not be probed | 786 | 3 | one example of each kind |
| registers and places in KVM's code that is written at the start | 343 | 12 | one example of each kind |
| the place from which memory was asked for, noted with it | 216 | 1 | one example |
| where the profiler found the processor in the code | 103 | 4 | one example of each kind |
| how far a BPF program's call is from the kernel's function | 88 | 1 | one example of each kind |
| the rest: names of data, arguments that neither kernel's code reads, the build's number, a random draw of another width in `mm/vmscan.c`, slips of the comparison's pairing, one-byte variables (below) | 54 | 39 | all |

- **With the fourth program, 900 million instructions, the order alone:** 14,905,603 are the same and 65 places differ. Each kind of them was read. Some are slips of the pairing; there every function entered around the place was listed in both kernels, and they do the same.
- **With the fourth program, 620 million instructions, judged:** 7,077,484 calls of 5,326 functions with 516,179,530 bytes stored, and 10,414 told as different, in 84 functions. `strcmp` and the sort of the jump table are no longer among them: the comparison has a rule for each since.
  6,495 are where the profiler found the processor; most others are the kinds of the table above. New are 177 of the table of instructions that may fault, 123 of an argument that neither kernel's code reads, 39 of the address to which a signal's handler returns, which lies elsewhere in the page of code that the kernel lends to
  programs (vDSO), 11 places in frames, and 22 calls that the end of the run cut off. One example or more of each kind was read. None is a fault of a unit.
- **What the comparison had passed over until this day:** a function called through a pointer, where the other kernel calls another one by the same pointer. The early console was hidden so. Now it is told.
- **Not compared:** the order of the tables, as said; the order of the texts for debugging; the fourth program after 900 million instructions; a second processor.

## Compared call by call, with 93 units by Arbace's own back end, reported

**Not held by this repository's checks.** On 2026-12-28 a kernel in Rust in which Arbace's own back end, and not rustc's, made the machine code of 93 C units was run on Arbace's arm64 machine beside the C kernel, with the small program, from the start to the
power-down (Arbace's `doc/asm/KERNEL-EMU-SURVEY.md`, §8). Two pairs were compared, `a64-relinked-19a` and, `a64-relinked-19b`, in which 45 of those units were made again by a newer state of Arbace and one was added, 94 in all. **No wrong behaviour was found.**

- **What was done to the images for this.** They are linked again so that every part has the same size and place in both. In both one function, `kprobe_add_ksym_blacklist`, returns at once, because the list it makes has more entries in Rust and moves every
  later allocation; **so that function is not judged**. In the older pair's Rust kernel the names in the kernel's own symbol table were put in the order of their addresses, which the linking of that pair had not done.
- **The order, with one processor:** 3,102,118 functions entered and bytes sent are the same, and 6 places differ: the order of two tables, the order in which places in the code are patched, one check of a size known when compiling, one function that is part of its caller in one kernel.
- **Judged, with one processor:** 2,994,737 calls of 4,369 functions, and 1,194 told as different, in 48 functions. In the 93 units: 1,455,752 calls of 1,250 functions in 83 of them, 9 told as different. The newer pair: 2,994,953 calls of 4,372 functions, and as many told as
  different in the same 48 functions; in its 94 units 1,469,130 calls of 1,305 functions in 84 of them, the same 9.
  **The first difference of each of the 48 functions was read; the others of a function are taken to have the same cause, which is not checked.** The causes: the order of the two tables; the kernels' own code, its places and registers; variables that the compiler
  takes apart or makes smaller; a hash by an address; a random draw of another width; an argument that neither kernel's code reads; the build's number.
- **With two processors, the older pair, by the order alone; nothing was judged:** the second processor's 1,393,059 events are the same with no difference, the first one's 1,848,543 with the 6 places above. The processors took 416 turns, in the same order.
  They run in turns there, never at once, so this says nothing of races or of memory order.
- **Not entered in this boot:** any function of ten of the units: `fs/eventfd`, `fs/select`, `kernel/futex/pi`, `kernel/futex/requeue`, `kernel/futex/syscalls`, `kernel/futex/waitwake`, `kernel/irq/handle`, `kernel/ptrace`, `security/apparmor/af_unix`, `security/apparmor/lsm`;
  or their functions are part of others, or have a name that several units use, and were not counted.

**The newer pair with the fourth program** (2026-12-28; both kernels of the newer pair, up to 1,500 million instructions of ours, which is 561 million of C's, where C's kernel ends by itself after 1,323 million). It reaches six of those ten units:

- **6,315,706 calls of 4,741 functions judged**, 310,428,813 bytes stored; 8 places differ by the order (7 of them the ones of the boot above, the eighth is the end of the run) and 6,085 are told as different. 3,280,490 of the calls are of 1,509 functions of the 94 units,
  with 68 told as different, in 22 functions: 9 are those of the boot above, 59 are new, and each of these was read. None is a fault of a unit.
- **The six units now with judged calls** (functions that are that unit's alone): `kernel/futex/waitwake` 511 calls of 11 functions, `kernel/futex/syscalls` 499 of 8, `kernel/futex/pi` 230 of 7, `kernel/ptrace` 85 of 1 (`ptrace_may_access`), `kernel/futex/requeue` 25 of 2, `fs/select` 5 of 5.
  With the boot above, 90 of the 94 units have judged calls. **Four have none:** `fs/eventfd`, `kernel/irq/handle`, `security/apparmor/af_unix`, `security/apparmor/lsm`.
- **The 59, by cause:** 34 in four functions on the way back to a program that takes a signal: the return address they leave is that kernel's own `__kernel_rt_sigreturn`, at 0x900 of C's vDSO and 0x8cc of ours. 16 in `futex_top_waiter`: the waiter it finds lies in the waiting task's
  frame, 0x60 or 0x40 bytes lower in ours; all of its 65 judged calls find nothing in both, or a waiter on the same task's stack. 9 in one clone: its new stack lies where the judge had seen a stack pointer before in C's run and not in ours, so it counts what is left there as the stack's in one alone; why the
  stack was new in ours is not established.
- **In functions outside the 94**, new against the boot above: places in the code where the clock's tick found the processor, or where an access to a program's memory failed (14 times, each time an instruction of the same function, or of one that is part of it in the other kernel); and the
  order of two entries of one unit in a table (`arm_arch_timer`, `irq-gic`): gcc puts the later first, ours the earlier. Nothing in this boot depends on that order; whether anything can was not asked.
- **Weaker than it looks:** a call that waits sees what all others store meanwhile, and one with more than 32,768 stores is not compared by them: so for most calls of `futex_wait` only the arguments and the result are compared. C's kernel was ended by hand once it was past the place where ours
  met its limit, so the rest of the program is not judged.

**What these numbers do not cover.** First, what the comparison doesn't see at all: the list above, "What this comparison doesn't see". Second, what it passes over. This was counted for the boot with the small program, not for the fourth: the newer pair was judged once more on 2026-12-28 by a comparison that counts what it passes over: the 9 in the 94 units are the same, and 1,190 are told over the whole kernel (four fewer in all: some variables of one kernel
alone now count as the part of C's variable that they are). The counts are the whole kernel's, of 2,994,953 calls judged:

| what was held for the same, or not looked at | how many |
|---|---|
| pointers to the same string, where no name says that it is the same thing | 1,149,357 |
| pointers to an empty string, or to the same first 16 bytes | 978 and 134 |
| pointers that are the same number and lead to another place in each kernel (`__func__` and `__pi___start_rodata` 16, `set_reset_devices` and `init_setup` 8) | 24 |
| pointers into the caller's frame: that they lead there is compared, not where | 263,760 |
| calls whose stores were not judged, for there are more than 32,768 | 2,703 |
| calls that end without coming back, or that never return: their stores | 174 and 1,561 |
| calls of a copy that a compiler made of a function, whose arguments can stand elsewhere | 4,827 |
| arguments that neither kernel's code reads | 393 |
| bytes of saved registers, in C's and in ours | 730,912 and 452,816 |
| bytes put into the kernel's own code, where each has other instructions | 130,788 |
| bytes left at places without a name; bytes that are a place in the code to return to | 10,024 and 6,019 |
| bytes that both put back, each at another place: heads of a table's lists that an object's address chooses | 198 |
| a lock taken and given back in ours alone, by a check of a size that C knew when compiling | 1 byte |
| functions not entered in both | 34,574 |

What the kernels wrote elsewhere than to the memory, to devices and registers, is the same: 47,287 times in each, by place, width and value. The two ended alike. No access in either boot was at an address that a processor refuses for its alignment,
as far as Arbace's machine knows these rules: from the manual, not established on a processor.

48 of the units were compared as Arbace's own code for the first time (the numbers are the newer pair's):

| unit | functions judged | calls | bytes stored | told as different |
|---|---|---|---|---|
| `arch/arm64/kernel/cpufeature` | 51 | 452,416 | 1,690 | 2 |
| `arch/arm64/kernel/ptrace` | 4 | 649 | 93,576 | 0 |
| `arch/arm64/mm/mmu` | 15 | 1,189 | 17,299 | 0 |
| `drivers/base/core` | 38 | 2,782 | 481,282 | 0 |
| `drivers/base/power/main` | 3 | 416 | 15,089 | 0 |
| `fs/binfmt_elf` | 1 | 1 | 40 | 0 |
| `fs/dcache` | 21 | 5,727 | 373,343 | 0 |
| `fs/eventpoll` | 1 | 1 | 0 | 0 |
| `fs/inode` | 22 | 2,228 | 1,592,622 | 0 |
| `fs/namei` | 26 | 3,668 | 718,600 | 0 |
| `fs/namespace` | 24 | 3,676 | 532,263 | 1 |
| `fs/open` | 13 | 42 | 118,338 | 0 |
| `io_uring/io_uring` | 1 | 1 | 3,185 | 0 |
| `kernel/bpf/btf` | 35 | 260,811 | 47,550 | 0 |
| `kernel/cgroup/cgroup` | 18 | 2,323 | 85,507 | 0 |
| `kernel/cpu` | 21 | 1,464 | 26,608 | 0 |
| `kernel/fork` | 22 | 3,601 | 30,071,784 | 1 |
| `kernel/irq/irqdesc` | 11 | 584 | 112,826 | 0 |
| `kernel/irq/manage` | 7 | 42 | 6,245 | 0 |
| `kernel/kthread` | 24 | 1,130 | 176,207 | 0 |
| `kernel/printk/printk` | 30 | 3,294 | 129,248 | 0 |
| `kernel/rcu/tree` | 34 | 282,672 | 1,510,372 | 0 |
| `kernel/sched/build_utility` | 80 | 12,078 | 839,880 | 0 |
| `kernel/sched/core` | 65 | 110,969 | 3,268,771 | 2 |
| `kernel/sched/fair` | 44 | 14,817 | 1,055,450 | 0 |
| `kernel/signal` | 13 | 2,895 | 651,656 | 0 |
| `kernel/smp` | 13 | 825 | 2,928 | 0 |
| `kernel/time/tick-sched` | 15 | 65 | 17,983 | 0 |
| `kernel/trace/ring_buffer` | 3 | 5 | 14,579 | 1 |
| `kernel/trace/trace` | 14 | 34 | 66,623 | 0 |
| `kernel/trace/trace_events` | 9 | 2,414 | 262,806 | 0 |
| `kernel/workqueue` | 28 | 772 | 160,691 | 0 |
| `mm/filemap` | 5 | 10 | 29,160 | 0 |
| `mm/memory` | 16 | 40 | 108,199 | 0 |
| `mm/mm_init` | 18 | 12,367 | 319,567 | 0 |
| `mm/mmap` | 17 | 34 | 2,227 | 0 |
| `mm/mprotect` | 1 | 1 | 8 | 0 |
| `mm/page_alloc` | 33 | 6,734 | 15,169,355 | 0 |
| `mm/percpu` | 7 | 490 | 64,099 | 0 |
| `mm/rmap` | 5 | 90 | 13,903 | 0 |
| `mm/shmem` | 30 | 460 | 344,746 | 0 |
| `mm/slub` | 31 | 42,475 | 15,123,275 | 0 |
| `mm/vma` | 7 | 11 | 2,439 | 0 |
| `mm/vmalloc` | 27 | 3,708 | 5,792,766 | 0 |
| `net/ipv6/addrconf` | 8 | 11 | 71,061 | 0 |
| `net/socket` | 8 | 72 | 179,198 | 0 |
| `net/unix/af_unix` | 2 | 2 | 0 | 0 |
| `security/apparmor/lsm` | 0 | 0 | 0 | 0 |

The C kernel enters 5,826 functions with one processor and 5,961 with two. These 135 are entered only with two; 90 of them are in 20 of the 93 units. 133 were compared by their order; two, `__delay_cycles` and `cpu_util.constprop.0`, are part of their caller in Rust:
`__bitmap_weighted_or`, `__const_udelay`, `__cpu_up`, `__cpuhp_invoke_callback_range`, `__delay`, `__delay_cycles`, `__flush_smp_call_function_queue`, `__free_slab`, `__sched_balance_update_blocked_averages`,
`__secondary_switched`, `__smp_call_function_single`, `__smp_call_single_queue`, `__tmigr_cpu_activate`, `__tmigr_set_cpu_available`, `__walk_groups_from`, `_nohz_idle_balance.isra.0`, `activate_task`, `affine_move_task`,
`arch_send_call_function_single_ipi`, `arch_smp_send_reschedule`, `arch_timer_evtstrm_available`, `arch_timer_read_cntvct_el0`, `arm64_nmi_cpu_stop`, `balance_push`, `bringup_cpu`, `call_function_single_prep_ipi`,
`can_migrate_task`, `check_local_cpu_capabilities`, `check_update_ftr_reg`, `choose_idle_cpu`, `clockevents_shutdown`, `cpu_psci_cpu_boot`, `cpu_psci_cpu_can_disable`, `cpu_psci_cpu_init`, `cpu_psci_cpu_prepare`,
`cpu_util.constprop.0`, `cpuinfo_store_cpu`, `cpumask_any_and_distribute`, `cpus_dont_share`, `cpus_share_cache`, `cpus_share_cache_shard`, `cpus_share_numa`, `cpus_share_smt`, `cpuset_cpus_allowed_fallback`,
`deactivate_task`, `detach_task`, `disable_delayed_work_sync`, `do_nothing`, `enable_delayed_work`, `enable_work`, `fetch_next_timer_interrupt_remote`, `force_qs_rnp`, `fork_idle`, `free_pcppages_bulk`, `free_slab`,
`generic_exec_single`, `generic_smp_call_function_single_interrupt`, `get_jiffies_update`, `get_nohz_timer_target`, `gic_starting_cpu`, `group_balance_cpu`, `hrtimer_force_reprogram`, `idle_thread_get`,
`irq_affinity_online_cpu`, `irq_can_set_affinity`, `irq_get_next_irq`, `irq_lock_sparse`, `irq_unlock_sparse`, `llist_reverse_order`, `lockup_detector_online_cpu`, `migrate_task_rq_fair`, `migration_cpu_stop`,
`move_queued_task`, `nohz_balance_exit_idle`, `nohz_csd_func`, `notify_cpu_starting`, `page_alloc_cpu_online`, `pcpu_cpu_distance`, `psci_0_2_cpu_on`, `psci_tos_resident_on`, `random_online_cpu`, `random_prepare_cpu`,
`rcu_exp_handler`, `rcu_preempt_deferred_qs_irqrestore`, `rcu_read_unlock_special`, `rcu_watching_snap_save`, `rcu_watching_snap_stopped_since`, `sched_balance_domains`, `sched_balance_find_dst_group`,
`sched_balance_find_src_group`, `sched_balance_rq`, `sched_balance_softirq`, `sched_balance_update_blocked_averages`, `sched_cpu_activate`, `sched_ttwu_pending`, `sched_use_asym_prio.isra.0`, `secondary_start_kernel`,
`select_fallback_rq`, `set_task_cpu`, `slub_cpu_setup`, `smp_call_function_single`, `smp_call_function_single_async`, `smpboot_create_threads`, `smpboot_unpark_threads`, `stop_one_cpu_nowait`, `task_h_load`,
`task_tick_stop`, `tick_broadcast_clear_oneshot`, `timer_base_is_idle`, `timer_expire_remote`, `timer_lock_remote_bases`, `timer_unlock_remote_bases`, `timerqueue_add`, `timerqueue_del`, `timers_prepare_cpu`,
`tmigr_active_up`, `tmigr_cpu_prepare`, `tmigr_handle_remote_up`, `tmigr_inactive_up`, `tmigr_new_timer_up`, `tmigr_requires_handle_remote_up`, `tmigr_set_cpu_available`, `tmigr_setup_groups`, `tmigr_update_events`,
`update_cpu_features`, `update_dl_rq_load_avg`, `update_other_load_avgs`, `update_rt_rq_load_avg`, `update_sd_lb_stats.constprop.0`, `verify_cpu_asid_bits`, `verify_local_cpu_caps`, `vmstat_cpu_online`,
`wait_for_completion_timeout`, `workqueue_online_cpu`, `workqueue_prepare_cpu`.

## `m2n` compared by the stricter judge

**Run beside this repository, not held by its checks; the numbers are in `results/compare/m2n-strict.tsv`.** On 2026-12-30 `m2n` and the C kernel were run on Arbace's arm64 machine, one processor, with the small program, from the start to the power-down. The judge compares what the older one does, and also
each instruction that steers the processor or orders the memory (`tlbi`, `dc`, `ic`, barriers, `daifset`, `hvc`, a write to a system register and others), whether interrupts are masked at the start and end of a judged call, the order of the stores between these instructions, code that the kernel writes into itself, and values stored on another task's stack (`plan/COMPARE.md`, "The stricter comparison"). The tool is in Arbace at a467cc83b6 (`a64m compare`).

**The two images were made for this; neither is one that was recorded or booted elsewhere.** They are linked again from the objects of `m2n` and of C's kernel, by LLVM's linker, so that everything lies alike. Four things were made equal, so nothing is said of them: the order of the table of alternatives, which is C's in both; `kprobe_add_ksym_blacklist`, which returns at once in both;
the random numbers of gcc's plugin and the pool that interrupts stir; and gcc's cure for a fault of the Cortex-A53 (843419), which neither has. The list of the functions' types is the one made for the kernel with 2,087 units.

| | |
|---|---|
| functions entered and bytes sent, in order | 2,639,673 the same, **15 differences** |
| calls judged by what they were given, gave back and stored | 2,934,117 of 4,285 functions, **3,741 differences** |
| instructions that steer the processor or order the memory | C 613,485, ours 613,483; 613,478 the same, **9 differ** |
| the same, in the run that judged the calls, which passes some over | 610,538 the same, the same 9 differ |
| other writes to devices and registers | 735, the same |
| points at which the memories were held together | 611,273 |
| stores told as moved | **10**, none across a barrier |
| times the kernel wrote its own code outside the judged calls | C 499, ours 497; **84 the same** |
| words stored on another task's stack | 74,340, of which 74,339 the same values |

The run was made again with the tool's last state. Its report doesn't repeat some of the numbers here, which are an earlier run's: above, the two totals 613,485 and 613,483, the 610,538 and the 735; below, the functions never entered, the 863 stretches, the 198 times and the 959 calls. The causes of the differences were read in the earlier runs, too, but for the code written and the other stacks.

**The differences, by cause:**

- **In the order, 15.** Three are places in the code. One is a line for debugging in `tcp_output` that ours has more. One is `reverse_nodes`, which calls itself in ours where gcc made a loop. One is a check of a size in `load_elf_binary` that gcc knew when compiling.
  The other 12 are functions entered through a pointer: 11 in C's kernel alone, 8 of which are no functions of their own in ours, and one in ours alone, a hash that gcc has inline. For the 11 it was read, not shown, that LLVM knew the pointer.
- **In the instructions, 9.** Four are cache cleans while the kernel patches its own code: the same 2,584 places, but where nothing is stored between two neighbours they count as one, and gcc's plugin for randomness adds a store in C. Three are places in a hash table chosen by an address (`init_user_ns`, `init_net`). Two are the lock inside the check of a size in `load_elf_binary`.
- **Stores told as moved, 10.** Five come while the memory of the startup is freed: a variable lies in the page beside in ours. Four are in `process_one_work`, where the address of the work chooses the place in a hash table; the stores before the barrier were read in both and are the same, in the same order. One is at a cache clean; **its cause was concluded from the order of the cleans, not traced by itself.**
- **In the calls, 3,741.** 3,123 are instructions that the kernel patches as it runs, which name each image's own registers and places. 399 are the same address under the name of another neighbour, nearly all in `pcpu_alloc_noprof`. 116 are where the clock's tick met the kernel. 44 are distances of branches in BPF code made as the kernel runs. The other 59: 14 places in the code
  seen from a caller, 11 hashes of a namespace, 6 the build's number, 6 the line for debugging in `tcp_output`, 6 eight zero bytes before C's built-in archive, 4 an allocation paired with the next one, 3 an argument that is never read, 3 the table of the processor's features, which is the same when paired by name, 3 addresses of empty classes of locks, 3 single addresses.
- **In the code written.** 36 pieces in C's and 253 in ours stand in another function of the other kernel, with the same bytes. 379 and 160 have none like them there. Of these 143 on each side are pairs, with another register or another distance of a jump; 200 and 2 lie in the filling that was added to make the images alike. 36 and 15 are left: 16 of the 36 were counted out against both images' tables,
  **the other 20 and our 15 look alike by their names and were not followed one by one.**
- **On other stacks, 1 word:** a zero that `devtmpfs_setup` stores into a variable of `devtmpfs_init`'s, which lies in the other half of a word in ours.

**What is still not seen:**

- **Functions that this boot never enters.** Of the functions that hold an instruction which steers the processor, it never enters 1,209 of C's 1,504 and 1,351 of our 1,653. With those that only order the memory: C 6,174, of which 883 are entered; ours 7,069, of which 959 are.
- **863 stretches after which the two memories stayed unlike.** A moved store could hide there.
- **198 times a word held another value for a while.** All are before a point in `__set_fixmap`, where the entry of a page table leads to another page of code in each image. They are counted; the tool doesn't name them one by one.
- **The order in which the kernel writes its own code**, where on another task's stack a word is stored, and a value that is overwritten before the next point. Bytes stored on other stacks are counted, too, once for each judged call they were made in: 3,687,117 in C's and 5,059,756 in ours.
- **959 calls with more than 32,768 stores.** Their stores aren't compared as theirs. Where a call leaves the memory different, only the first place is told.
- **What is passed over:** six functions named in the run (`next_slab_obj`, `strspn` and four for traces), and calls of helpers that a compiler makes or leaves out by what it knows.
- **Everything beside this boot:** a larger program, a second processor, a memory that lets a store be late, a real processor, and `m2h`, the hardened kernel, which was not compared.

## Linked here

`bin/arm64-kernel [-c] KIT LIST OUT [NVHE.o]` links Alpine's arm64 kernel by Arbace's own linker, from the units in Rust that LIST names and gcc's objects for all others.

- **The kit** is what the C build left, without a compiler or a build tree: gcc 15.2.0's 2,164 objects in the order of the link, the linker's scripts, the types (BTF), and the build's last steps as scripts. It is the kernel's
  (GPL-2.0) and not in this repository; what goes into one is said by its own `COMMANDS`.
- **The control**, `-c`: gcc's objects alone, with the C build's build id, must give the C kernel's Image and System.map byte for byte. They do (2026-12-29; sha256 of the Image `984c798f...`, 28,559,872 bytes).
- **Whose tools.** Arbace's: the linker, the assembler of the table of names, objcopy for the linked files. Compiled from the kernel's own tree: `kallsyms`, `sorttable`, `resolve_btfids`, `relacheck`. LLVM's objcopy and objdump
  handle objects before the link; this host's `nm`, `readelf` and `ar` read and pack. `bin/lib/arm64-tools` puts them behind the names a build calls.
- **What runs before or beside the kernel** (the relocation code, the EFI stub, the vDSO) goes through the build's own steps first. The place of the signal return in the vDSO stands as a number in `arch/arm64/kernel/signal`; the link is
  refused when the two don't fit.
- **What is held against C:** the length of every table between the linker script's marks (94), the order of the initcalls, the entries of `.BTF_ids`. Known to differ: `__dyndbg`, one entry longer (a call in `net/ipv4/tcp_output` that
  gcc leaves out), and the hypervisor's own code. Any other table ends the run with 1.
- **The same by both linkers.** `ref/arm64/linkers.tsv` has twenty comparisons of nine kernels, linked by GNU ld 2.45.1 and by Arbace's linker (2026-12-29, on another host, an arm64 Linux; both used the same other tools): the C kernel, three with 2,096 or
  2,120 of the 2,122 C units that have code in Rust (54 of them with a part in C), `m1`, `m2`, `m2n`, `m2h` and its first link, `m2h-first` there (each with one function in C, in `arch/arm64/kvm/nested.c`). Image and System.map are the same bytes in all twenty. The whole `vmlinux` is, too, in the fifteen where both linkers got
  the very same files; among them are the `vmlinux` of `m2n` and of `m2h`, the two recorded kernels, as this host made them. In the other five, `.symtab` or `.symtab` and `.strtab` of 48 sections differ, by two notes: the object of the vDSO had another file name there, which stands
  as a symbol (`m1`, `m2`), and the object of the panic functions came from another assembler, with one local mark `$d` more (all five). Given these files as they were here, GNU ld makes this host's `vmlinux` byte for byte. `bin/judge-arm64 --records` holds the
  table to itself and to `kernels.tsv`; it links nothing.
- **The processor's fault 843419** (Cortex-A53): the linker mends its sequences as GNU ld does, and names those that ld leaves (`OUT/a53.txt`); in the C kernel there is none. Its pieces of code for them are ld's in number, name and place: none in C's kernel, 8 in `m1`, 4 in `m2h` and 3 in its first link, 6 in the other five; and ld leaves the same five sequences in `m1`.
- **`NAME.isra.0`** is a static function whose arguments or result LLVM left otherwise than C's prototype has them: a probe or a BPF program would read other registers there than it means. gcc names its own of that kind so, and
  so do the x86-64 kernels here. `bin/lib/args64.py` reads them from LLVM's last IR, compiling each text once more, and takes nothing where that object isn't the one in the kernel; `results/k4/arm64.args.tsv` has each with its
  reason: 704 in 368 of 2,223 units of the kernel and its modules, 654 of them in the kernel. 132 more are given nothing by a call for an argument that they don't read, and keep their names, as on x86-64. A structure of more than
  16 bytes goes by its place in C, too, on arm64, and is no difference. Not renamed: the 43 units that run before or beside the kernel, and the hypervisor's own, where no probe comes.
- **Read apart:** a second program that reads the registers in the machine code instead of the IR found 155 functions in the kernel; 106 are among those. The other 49 were looked at one by one and are not changed: the prototype stands and the function
  doesn't read an argument or its callers don't read the result; the C name stands on a naked helper that hands the registers on; or a large result goes by x8, as C's does.
- **The names change no code.** The kernel with them against the one without (`bin/lib/samecode.py`): the same sections and 252,333 symbols, 654 names more with `.isra.0`; the table of names is 3,168 bytes longer, so what stands behind it in `.rodata`,
  up to the start of the init text, moved by 3,168 to 4,096 bytes. Every word that differs elsewhere is an address, a distance or the build id.
- **Unmade:** no hardening.

## A variable that a debugger reads wrongly

**A visible difference, and it stays.** Where a static variable is only ever given one value besides 0, rustc keeps one byte that says whether it was given it, and puts the value back in where it is read. `dq_hash_bits` is 9 in C's memory
and 1 in Rust's; the functions that read it that were looked at compute with 9 in both. Other variables are taken apart into their fields, or lose fields that nobody reads. The kernel itself sees no difference. **A debugger, or a tool that reads a crash dump
by the sizes and places of C's variables, reads a wrong number there.**

Counted in the two images above by their symbols:

- **48 variables of 4 or 8 bytes are one byte.** 44 have a name of their own: `ac_only`, `ac_sleep_before_get_state_ms`, `audit_default`, `battery_ac_is_broken`, `battery_bix_broken_package`, `battery_notification_delay_ms`, `blank_timer_expired`,
  `buffers_allocated`, `check_sta_before_sun`, `cn_already_initialized`, `console_locked`, `console_may_schedule`, `console_msg_format`, `cpu0_initialized`, `cpu_base_assigned`, `cpus_stopped`, `dev_boot_phase`, `disable_higher_order_debug`,
  `dq_hash_bits`, `dq_hash_mask`, `family_registered`, `finished_booting`, `first_madt`, `firsttime`, `fw_devlink_sync_state`, `hvc_kicked`, `ignore_poke`, `inited`, `ksm_advisor`, `md_unloading`, `memblock_can_resize`, `memblock_debug`,
  `nocompress`, `pause_on_oops_flag`, `pci_acs_enable`, `pmu_bus_running`, `proc_initialized`, `pstore_new_entry`, `static_init_done`, `strict_iomem_checks`, `taint_buf_size`, `tick_broadcast_forced`, `update_topology`, `vmstat_late_init_done`.
  Four share theirs with others: two called `done`, one `once`, one `warned`.
- **Some 24 more stand in parts**, such as `cdev`, `ksm_scan` and `failfs_root_path`. This count goes by names and sizes, and some of the 24 may be other variables of the same name.
- **None of them can be reached by its address from outside:** none is exported to modules, none is global in C, none is a module's parameter, and none is among the 299 variables that the kernel's own type information (BTF) names.
