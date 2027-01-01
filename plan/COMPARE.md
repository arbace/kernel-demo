# The second judge: what each function did

**What "0 differences" doesn't cover** in a record of before 2026-12-28, when Arbace learned to look for it: a pointer to the wrong thing with the same first 16 bytes, a value written to a port or a model register, a store that is put back later or lies in a call that never returns, and a wrong place on a stack
pass without a line; what the judge names as passed over or not judged was in most cases not read ("Asked of the runs already made", at the end).

**What the older comparison doesn't see** (found by reading, 2026-12-30): instructions that steer the processor and store nothing. The judge that made most records here was told of memory, results, ports, devices and model registers, and of nothing else. So an `invlpg` or `invpcid` that is left out or has another address, another value
written to CR0, CR3 or CR4, another `lgdt`, `lidt` or `xsetbv` passes without a line. The interrupt flag isn't compared either: a `cli` or `sti` left out or added passes. Nor is the order in which stores were made. **This holds for every record in `results/compare/` whose name doesn't end in `-strict`, and for each "the same", "no difference" and "0 differences" by calls
on these pages, where the stricter comparison isn't named.** The test on random inputs (`plan/KHARNESS.md`) does tell of these instructions and of the flag, but for `invpcid`, in the functions that it runs.

**A stricter comparison has run since, on three kernels:** `c-one` and `b4-773` on x86-64 and `m2n` on arm64. What it found, and what it doesn't see either, is the next section.

## The stricter comparison (2026-12-30)

It compares what the older one does, and four things more:

- **Each instruction that steers the processor** (a control instruction, such as `invlpg`, a write to CR3, or `cli` and `sti`, which turn interrupts off and on) or orders the memory (a fence, an instruction with a lock): which one, where, with which value, and in which order.
- **The processor's switches**, among them whether interrupts are on, at the start and at the end of each judged call.
- **The order of the stores.** At each of these instructions, and at each write to a device, the two memories are held together. A store that one kernel makes before such a point and the other behind it is told as moved.
- **Code that the kernel writes into itself**, and values that one task stores on another task's stack.

Faults were planted in small programs, one kind each, and the judge finds them. The tool is in Arbace at a467cc83b6 (`x86m compare`, `a64m compare`; its doc/asm/KERNEL-EMU-SURVEY.md, section 8). The comparisons were run beside this repository, not by `bin/compare`; each record names the command, the commit of the tool that ran, and the digests of both images.
The two x86-64 pairs are those of the older records, unit for unit with the same numbers of calls. arm64's is in `plan/ARM64.md`, "`m2n` compared by the stricter judge".

| | `c-one`, the minimal kernel | `b4-773`, with a disk |
|---|---|---|
| the boot | to the panic without a disk; it takes no interrupts | with interrupts, to the halt |
| functions entered and bytes sent, in order | 553,422, the same | 725,400, the same |
| calls judged | 303,733 of 1,476 functions, 0 differences | 545,907 of 2,995 functions, 0 differences |
| instructions that steer the processor or order the memory | 90,470, the same | 117,272, the same |
| writes to ports, devices and model registers | 381, the same | 997, the same |
| points at which the memories were held together | 90,851 | 118,269 |
| stores told as moved | **3** (below) | **31** (below) |
| points behind which the memories stayed unlike | 98 | 491 |
| times the kernel wrote its own code outside the judged calls, in C's and ours | 229 and 252, of which 208 the same | 307 and 375, of which 265 the same |
| words stored on another task's stack | 97, the same values | 37,469, of which 37,412 the same values |
| record | `results/compare/c-one-strict.tsv` | `results/compare/b4-773-strict.tsv` |

**The 31 stores told as moved in `b4-773`.** None is an instruction moved over a barrier:

- 19 are places in a hash table. A worker of the kernel puts a piece of work into it (`process_one_work`), and the work's address, another one in each image, chooses the place. An earlier run had 19 such rows, and there the places were computed for both images; these 19 were recognized by their form.
- 1 is the pattern with which the kernel fills memory that it frees after the startup. Another variable lies there in each image.
- 11 are a serial interrupt that is waiting and is taken one instruction earlier or later. After `sti` the processor finishes one more instruction before it takes an interrupt. In C's that is a jump, in ours it is the one that lowers a count (`__preempt_count`). So the interrupt runs with the count at 1 in C's and at 0 in ours, and soon after both have the same again. 7 of the 11 were followed point by point, the other 4 have the same functions, value and distance.

The 3 in `c-one` are of the first two kinds: 2 places in a hash table and 1 fill of freed memory.

**Code written, and other stacks.** Of the code that has no equal at the same place, `c-one` has 20 pieces in C's and 37 in ours that the other kernel has in another function, and 1 and 7 that it hasn't at all; `b4-773` has 29 and 65, and 13 and 45. By reading the list: limits of addresses set at more or fewer places, for the compilers put functions into their callers differently;
calls and jumps of the performance counters and of sha256; and an address loaded once more in `__d_alloc`. The 57 words on other stacks in `b4-773` that differ are one flag, which C stores as 4 bytes and ours as 1.

**What is counted and not explained:**

- **The points behind which the memories stayed unlike**, 98 and 491. The judge looks eight points ahead; when the two memories aren't alike again by then, it counts the point and goes on. An earlier run had 143 and 302, and each of those was put to a cause, half or more to the kernel patching its own code. This run holds the memories together at more points, and nobody has looked at its unlike ones one by one.
- **A word that held another value for a while** before a point, 40 times and 33 times.
- **Bytes stored on another stack**, 3,344 in C's and 4,068 in ours in `c-one`, 2,761,507 and 3,175,775 in `b4-773`: a store counts once for each judged call that it was made in. And bytes stored where the address led nowhere any more when the call was over: 1,706 and 1,348, 132,472 and 1,809.

**What is still not seen:**

- **Functions that the boot never enters.** Of the functions that hold a control instruction (model registers among them), `c-one`'s boot never enters 671 of C's 871 and 1,053 of our 1,271: the entry of system calls, the NMI, the performance counters, most of the APIC's. `b4-773`'s never enters 921 of C's 1,315 and 1,053 of our 1,479. In all, 7,483 and 9,455 functions are entered in neither kernel.
- **What lies behind the points above.** While the memories are unlike, a moved store could pass unseen.
- **Where on another task's stack a word is stored:** only its value is compared.
- **The order in which the kernel writes its own code**, among these writes and against the barriers.
- **A value that is overwritten before the next point.**
- **Calls with very many stores.** The stores of 92 calls in `c-one` and 412 in `b4-773`, with more than 32,768 each, aren't compared as those calls' own; 94 and 537 calls return in neither kernel.
- **What is passed over.** The walks of tables that have another length in each image, such as `apply_alternatives`: 2,086 calls in C's and 2,831 in ours in `c-one`, 3,229 and 4,146 in `b4-773`. Control instructions during such walks were counted and not compared, in C's and ours: in `c-one` 2,190 and 2,934 in `apply_alternatives`, 416 and 444 in `arch_static_call_transform`, 1,148 and 1,168 in `kernel_text_address`; in `b4-773` 3,369 and 4,281, 3,224 and 3,460, 1,434 and 2,043.
- **What is only told.** `c-one` has 422 kinds of rows that are told and not judged, `b4-773` 1,191; 232 and 631 of them have no reason in `plan/compare-told.tsv`.
- **A second processor.** There is one, and it keeps every store in order. A missing barrier is seen as a missing instruction, never by its effect. A flush that is missing is seen in the same way, for the machine forgets all its translations at every flush.
- **A real processor.** Both kernels run on a machine in software.
- **Alpine's own x86-64 configuration.** The stricter comparison has not been run on it: no pair of images linked for it is kept, and nobody has measured how long it takes there.

`bin/judge-boot` reads what a kernel prints. `bin/compare` runs the C kernel and the one with Rust on Arbace's x86-64 machine and compares what they do: the functions
entered and the bytes sent, in order, and for each function of the units with C's calling convention its arguments, its result and every byte it stored. How two builds
are held to be the same though every address differs is said in Arbace's doc/asm/KERNEL-EMU-SURVEY.md, section 7. The two judges stand beside each other: neither replaces the other.

## Its record

`OUT.tsv`, kept for named kernels in `results/compare/` (`was/7.3.8/results/compare/` for that version): a line `# run: ` with a JSON object (the reference, the version, the
two kernels' digests, Arbace's commit, the whole run's numbers), then a line a unit with the digest of its Rust text. The verdicts:

| verdict | meaning |
|---|---|
| same | entered in both kernels, no difference in what is compared (above) |
| differs | a function of it was given, returned or stored something else |
| not entered | in the image as Rust, and this boot says nothing of it |
| not compared | the boot enters it (`ref/reach.tsv`), but before the kernel stands where it is linked, where nothing is watched: `map_kernel` |
| no function | nothing with a signature: a table, or all of it part of its callers |
| no Rust seen | its functions are gcc's by their sizes: its Rust was given, but not linked |

Name the image's build record (`BUILD=results/k4/build-NAME.edn`): the Rust in a work directory may be a later print than the one that was linked. The run is then refused when a text's
digest is not the record's, and `rust_held_to_build` is true. A function that two units define counts for neither. The verdict on the order is the run's, not a unit's.

## The C kernel linked again

`bin/lib/relink.bash` links it from the reference's own objects, filled up to the other image's sizes. `bin/compare --control REF` shows that without filling the link is the reference: 21 sections with
contents at K0, 42 at `alp`, all the same. What a configuration adds:

- **IBT** (`alp`): the kernel links `vmlinux.o`, over which objtool has gone as a whole, not `vmlinux.a`. So a unit's kernel must keep its own `vmlinux.o`.
- **The table of types (BTF)** (`alp`): the other image's, with the numbers that `.BTF_ids` holds of it. No address is in either.
- **The table of symbols** (B3, B4, `alp`): the other image's names in the other's order, since a program of B3 reads them all, each at its own address in this link (`bin/lib/syms_like.py`). A name that only the
  Rust image has, or that stands in another order there (Rust orders a unit's functions in its own way), gets the address of the one before it, and an address in such a function goes by a wrong name; both are counted.
  Until 2026-12-26 the addresses were the other image's too, and a kernel that asks for the name of an address got a wrong one: `alp` does that for its system calls, and the comparison went apart there.
  B3 with twelve units in Rust (a rehearsal of the ladder): 1 of `strlen`'s results then, the length of such a name; now 23,122 calls of 22 functions, no difference, 28 of 23,131 names in another order.
  For `alp` that was not enough: one of 9,325 names in another order is `__x64_sys_read`'s, and 117 of the 470 places of the system calls' table went by a wrong name, so the C kernel gave no number to those calls' trace
  events and the walk came apart. A kernel that asks for them (`CONFIG_FTRACE_SYSCALLS`) gets the table sorted by its own addresses (`by-address`, 2026-12-27); the others keep the other's order.
- **Tables of addresses** (`alp`): the trace events, the system calls' data and the functions no probe may stand in are put into the other image's order by the name at each address (`bin/lib/table_order.py`): the same names in
  both, or the comparison is refused; at alp-4 1,632 of 1,669, 429 of 443 and 120 of 210 stood elsewhere.
- **Units in Rust held by their trees of calls** (`UNITS=`, 2026-12-27): as with Arbace's own compiler (below), since gcc and LLVM make different functions part of others; the thunks of calls by a register and of returns are left out.
  `UNITS=DIR` takes a tree with the objects the image was linked from, and `bin/ladder laid NAME DIR` makes one for a batch from its build record, by links to the cache; the two lists of units, a line a
  function, are made there from the objects' tables of symbols (`bin/lib/units_of.py`). A unit with a part of it in C is two source files in one object, each with a group of its own in the image: until
  2026-12-27 only one was found. `UNITS=C,OWN` gives the two lists themselves. A function without a unit (Rust's own library's) is told, and the machine holds its calls one for one. The reference's own objects
  given as DIR are refused. b-one (541 units) compared so, 2026-12-27 12:35 UTC: 298,678 calls of 1,492 functions judged, 0 differences; one place in the order was told that is none: `kernel_init` stands
  where the mark `__cpuidle_text_end` stands, and the machine said the mark's name for the function's in one image. Cured in Arbace; b-one anew, the same day, has none.
  `results/compare/b-one.tsv` is the plain run.
- **What is only told** (2026-12-28, not ruled by the user): the machine counts what it lets pass without a judgement, a row for each kind and name, and `bin/compare` ends with status 3 when one of them isn't in `plan/compare-told.tsv`
  (how = `told`, name = `KIND|NAME`, with the reason). The record then holds `told` and `told_unknown`. Records made before have neither; their "0 differences" doesn't say what was let pass.
  A record holds, too, the writes to ports, devices and model registers that are the same and that differ (`writes_same`, `writes_differences`), and how many of the judge's calls in each kernel were passed over or
  not reached. Where the two kernels are lost on the way the comparison ends with status 4 and makes no record: it judged few calls then, and finds little.
  **What a pointer into a caller's frame means is told, always** (2026-12-29, not ruled by the user). Each compiler lays its frames out otherwise, and nothing in the memory says which variable is meant. The records made before told too few of
  these rows, for two rules of the judge let such pointers pass without a word: that two calls name the same pair of places, and that two arguments lie as far from each other in both. A second reader's planted programs showed the first
  wrong, and a rule of the same day that judged by what stands there; all are out. The judge now says of each what the calls did with the place: `same bytes in a frame`, `filled in a frame` (what a call stored there was
  read afterwards), `unread in a frame`, `another place of a frame`, `other bytes in a frame`, or `into a frame` where nothing is known. Such a row has a line in the table only where other bytes were read and the reason was found.
  **c-one**, the 541 units over the crate: compared and equal, 413 rows told and not judged; 190 have a reason in the table, the other 223 are pointers into a caller's frame.
  **b4-773**, the 773 units of the kernel with a disk: compared and equal, 1,179 rows told and not judged; 560 have a reason in the table, 616 are pointers into a caller's frame, and 3 are neither (which of several `___done`, bytes that a
  stack's frames left, two constants written into the code of one image alone).
  A wrong variable behind such a pointer would be seen only by what comes of it: other bytes read, stored or given back in a call that is judged.
  `SIZES=`, the crate's text, says how large the structures are, so that a neighbour's bytes don't count as a thing's own; a batch over the crate gives it itself. b4-773's units have no crate, and 23 of its rows with a reason come from that.
- **Parts of a caller** (`PARTS=DIR`, 2026-12-29): the plain comparison passes a function over that is part of its caller in one image, and without the units it can't say whether a compiler could have done that. With the tree that
  `bin/ladder laid` makes it asks: a function of another unit is a difference, but for those of `plan/compare-ways.tsv`, `memcmp` and `strlen`, which are told by name (`chosen`). For c-one that is `kmalloc`'s two functions from
  seven callers, where gcc knew the size and the Rust doesn't, the hash of a key of a known length, and four of `memcmp` and `strlen`; nothing else. A batch's own comparison asks it of the trial's tree;
  by hand it is the tree of `laid`, which takes the objects of a batch with the crate from the crate that its record names.
- **Interrupts.** Where the reference has them (B2 and what follows), the 32 bytes of `irq_randomness` that each interrupt mixes the clock, its number and the address it came at into are kept as the C kernel has them, in both (`--hold`; the record's `held`):
  the address is each image's own, and every random number after the first interrupt would differ. What stands behind them, the count and the timer, is compared.
- A section of C that is larger than the other image's: `TREE=` names the tree that image was built in, and it is linked again, too, filled up to C's size, after the same link without filling was found
  to be the image, section by section; the record's `filled` tells the bytes. Another tree is refused. The tables of exceptions and alternatives can't be filled up, but what stands behind them begins at a page:
  where one image needs more pages for them, `.rodata`, `.data` (before the unwinder's tables, where a kernel has them) or `.exit.text` of the other is filled up by the difference, in C's always, in Rust's with `TREE`. Without `TREE` such a section stays smaller, and where that moves what follows by a page, two boots can't be held against each other.
- **Not equal, and said**: what a kernel does with its code's size, a loop over the code and the size printed, is held against each image's own
  size and passed over (Arbace's survey); with that B3 with the twelve units is the same altogether.

`alp` is Alpine's own configuration (`plan/ALP.md`). Both kernels run at the same time, seven minutes to the halt, on a processor without AVX, AES and SHA, which Arbace's machine has no meaning for under a kernel; their
events are 1.8 GB each, in files in `$TMPDIR`. **What stands there**: C against C alone (Arbace's doc/asm/KERNEL-EMU-SURVEY.md, section 7), the whole boot for two images that are alike, its first thousand million
instructions for one with everything 64 bytes further. With ten units in Rust
(`results/compare/alp-1.tsv`, whose `limit` says so): the first thousand million instructions of 2,541, the same, 30,180,578 functions entered and bytes sent in order, 164,316 calls of 36 functions judged, no difference; what comes after them is not compared.
With the judge it takes a ticket of 8 GiB.

## Which boot sees a unit

`ref/reach.tsv` (`bin/reach`), from the C kernels alone, all three judged against their references on the way. Of K0's 541 C units, in the image of each reference:

| boot | units of K0's it has | their functions | entered | of these global | units with one entered |
|---|---|---|---|---|---|
| K0 | 541 | 12,110 | 2,618 | 1,361 | 331 |
| B2 | 539 | 12,550 | 4,311 | 2,283 | 389 |
| B3 | 538 | 10,978 | 3,626 | 2,345 | 405 |

Together the three enter 4,683 functions, in 408 of the 525 units that have any; 77 of these units no function of K0's boot touches. In 117 units none of the three enters a function
(below); the functions that no boot enters are the harness's (`bin/run-kh`). The column `most` names the boot that enters most of a unit (K0 where two are level), `any` counts what some boot enters.

- The global functions are the sure ones: they have C's calling convention in Rust too. A static one is judged when Rust keeps it as a function with that convention.
- B2 and B3 are other configurations: of the 537 units K0 and B2 share 35 read the same text, with B3 9 do. For the others the Rust must be printed for that reference first.
- K0's count was held to `ref/executed.tsv` (KVM, by watched blocks): 2,618 against 2,650. In 22 units the number entered differs: 19 have more under KVM, most of them on the path of a device's
  interrupt (`kernel/irq/`, `kernel/time/`, the i8259), 3 have more here. The machine's K0 takes one interrupt in all, the local APIC's timer: it counts no time for what a real processor waits on.

### The boots behind them (2026-12-26)

Nine more boots stand in the table's last columns, each number the functions entered; `all` counts what any of the twelve enters. They are run in `bin/kdvmm`, which stops once at each function's
entry (`bin/lib/entries.py`), so they need `/dev/kvm`; each is judged against its record on the way, but `alpine`, `input` and `clock`, which must halt. `most` still names one of the three that `bin/compare` runs.

| boot | kernel | what it is | entered, of K0's units | units with one entered |
|---|---|---|---|---|
| `options` | K0 | K3's second command line, with typed input | 2,953 | 341 |
| `b4` | B4 | B4's own program, with a disk | 3,092 | 386 |
| `alpine` | B4 | Alpine's busybox and OpenRC, `bin/boot-alpine` | 3,536 | 394 |
| `calls` | B4 | `init/reach.c`, written for this: 22 units by a call each, then more of the largest | 3,732 | 417 |
| `line` | B4 | B4's program again, with `hostname=kd sev=debug nolapic` | 3,063 | 386 |
| `oom` | B4 | `init/reach-oom.c`: a process that the kernel kills for its memory | 3,071 | 385 |
| `wide` | B4 | `init/wide/`, for this and for Alpine's kernel (`plan/WIDE.md`), added after the others | 5,470 | 425 |
| `b4c` | B4c | B4c's program, sockets that talk to themselves | 3,145 | 382 |
| `input` | B3 | a keyboard and a mouse, `bin/ref-input` | 3,104 | 387 |
| `clock` | B4 | B4's program with `no-kvmclock tsc_early_khz=2500000` and `-rtc` | 3,083 | 391 |

The twelve others enter 5,905 functions, in 465 of the 525 units; 60 are left of the 117. With `wide`, 7,126 in 466. `plan/unreached-117.tsv` says of each what enters it, or what would: 44 a caller of our own, 13 another CPU, 2 a table or an entry that kdvmm lacks, 1 words on the command line. Those rows are read, not run.

- `calls`, `line`, `oom` and `remount` (file systems mounted again read-only and back, added on 2026-12-27, not counted in the table) are `bin/boot-reach`'s, their records in `ref/reach/`, two boots each; `--controls` changes one value and takes out one line, and the judge refuses both. The programs print nothing that
  changes by run: they ask, and print yes or no.
- They are boots of the C kernel. For a unit in Rust they are a judge only once its Rust is printed for B4's configuration.
- Entered is little: of the 57 units' 709 functions 166 are entered, and in 26 of the units one alone.
- Under KVM the number of a boot changes by some functions from run to run (Alpine's 3,524 and 3,516): an interrupt comes at another place. The judge's lines do not change.
- The kernel's own search for the serial port's interrupt finds none in kdvmm and leaves the port without, so `calls` does that last and says the result through the kernel's log.
- `clock` has no record: of four boots one said `tsc: Fast TSC calibration failed` and three did not, and a judge that counts lines would refuse it now and then. `sysrq l` is of kernels for several processors alone.

### What would enter more of them

The ten units of the first 39 with the most functions not entered, on B4's kernel (2026-12-26). The numbers are measured, the way to the rest is read from who names the functions.

| unit | entered | the rest is reached by |
|---|---|---|
| `arch/x86/events/intel/ds.c` | 2 of 62 | an Intel processor with precise sampling: Arbace's machine with another CPU, not KVM on this host |
| `kernel/dma/mapping.c` | 2 of 41 | a device that asks for DMA addresses: 6 more by two bits of the disk (below); the rest by drivers this kernel lacks: harness |
| `drivers/base/devres.c` | 11 of 49 | `calls` takes the disk's driver away and gives it back (5 more than before); groups, copies and actions: harness |
| `lib/scatterlist.c` | 2 of 29 | requests of several pieces: 2 more by the same two bits; copying and walking: harness |
| `lib/iomap.c` | 1 of 26 | drivers with other widths and byte orders: harness |
| `kernel/dma/direct.c` | 1 of 21 | 6 more by the same two bits; the rest harness |
| `lib/devres.c` | 3 of 18 | the driver taken away: 1 more than before; ports and write-combining: harness |
| `fs/splice.c` | 21 of 32 | `calls`: splice, tee, vmsplice, sendfile and copy_file_range (from 6); the rest are rare ends of the same calls |
| `lib/siphash.c` | 1 of 12 | B4c's sockets, a kernel of their own: 5; else harness, where known answers exist |
| `arch/x86/kernel/apic/apic_noop.c` | 2 of 13 | a kernel for several processors that runs without its APIC: harness |

`kernel/events/ring_buffer.c` (10 of 19) is next: what is left is the trace buffer of Intel's and AMD's own tracing hardware.

### Devices that kdvmm lacks

What each would open, and its size as the monitor's author estimates it. Nothing here is built by this list; the i8042 (`plan/INPUT.md`) and the CMOS clock are built.

| device | opens | size |
|---|---|---|
| i8042, keyboard and plain mouse | 11 of the 12 input units, most by one function | built |
| the mouse as one maker's model, by an option | the bodies of `alps`, `byd`, `cypress_ps2`, `focaltech`, `logips2pp`, `trackpoint`, of which only the question "is it you" is entered | 20 to 60 lines a protocol |
| two bits of the disk: addresses through DMA (33), several pieces a request (2, and its number) | no unit of the 78, but 14 functions of `mapping`, `direct` and `scatterlist` and 2 of `sg_pool`. **Tried** on a copy of the monitor: B4's `calls` and Alpine boot and halt, their transcripts not judged | about 5 lines, behind an option |
| a CMOS clock at 0x70, with a time that is given | `lib/bcd.c`, `rtc/lib.c` and `rtc-mc146818-lib.c`, by `clock` above | built: `bin/kdvmm -rtc` |
| a table that names the I/O APIC | `apic_common.c` | about 80 lines, or with ACPI |
| the PVH entry | `pvh/enlighten.c` | about 100 lines |

The two bits are the most for the least; then the mouse's models, one at a time; the last two open one unit each for some 180 lines together.

## Arbace's own compiler against gcc

A kernel whose C is compiled by Arbace's own compiler has nearly every function of the source as a function; gcc has a third as many. The order of the functions entered says
nothing then. `NATIVE=ARCHIVE bin/compare k0 VMLINUX OUT.txt RUST...` holds the two runs together by their trees of calls (Arbace's `x86m compare --units`; its doc/asm/KERNEL-EMU-SURVEY.md says how).
ARCHIVE is the `vmlinux.a` that VMLINUX was linked from, `TREE=DIR:REFERENCE` its tree, RUST the Rust of a kernel with the same units (b-one's): only its functions' types are asked. `bin/lib/units_of.py` says of
which unit a function is; `plan/compare-ways.tsv` names the 22 functions that the source calls or not by whether the compiler knows a number, and why.

**What it never sees**: a function that the boot doesn't enter; what a function reads; what stays in a frame; a call within a unit made too often or left out, when what it calls enters no other unit and
stores nothing outside; what is passed over, which the answer lists. Three numbers of its answer are not one another's: the events of gcc's run that stand for one of ours, in order; the calls judged by arguments,
result and stores; and the calls that ours alone has, which are counted by name and no more.

| K0 against | native-5 | native-6 | native-7 |
|---|---|---|---|
| events of gcc's run that stand for one of ours, in order | 811,240 of 876,375 | 827,913 of 893,047 | 730,855 of 870,469 |
| differences in order | 0 | 0 | 0 |
| calls judged by arguments, result and stores | 346,769 of 1,582 functions | 349,029 of 1,582 functions | 345,577 of 1,581 functions |
| differences there | 27 | 7 | 4 |
| calls of ours alone, counted by name | 4,034,071 of 3,050 functions | 3,916,813 of 2,854 functions | 1,008,288 of 1,001 functions |

(`results/compare/native-5.tsv`, `native-6.tsv`, `native-7.tsv`.) The differences: in native-5 objtool saw no static call at all, so the kernel patched none of its own (23 of the 27; the log doesn't show it, and
native-6 cures it); in native-6 three are one counter of that patching, which has 91 places in ours and 208 in gcc's; and in both, four functions show one store of the breakpoint's self-test
into the stack it interrupted, eight bytes further, for the processor aligns that stack and the frames have other sizes.
In `native-7` our compiler makes static functions part of their callers, too, other ones than gcc: a call that either alone has is counted then. Its 4 are the breakpoint's again. The counter of the patching is no longer told where each
image raised it by the same number for each of its own places (Arbace's `places.s`); native-6 was not run again with that. The control, `native-7-sort-mutant`
(one branch of `__sort_r` turned): the two part inside `__sort_r`, after 337 events the same.

**Faults** (`results/compare/native-5-faults.tsv`): sixteen places drawn from a seed, in functions that both runs enter, one instruction of one of our objects changed, the kernel linked again and booted. Two
stand on a way that isn't taken, two write what is overwritten unread. The other twelve are all found by the comparison; the boot's log shows four of them. With nothing changed the same way gives the
same log and the same answer. Of the six faults that `plan/LADDER.md` picked because a boot misses them, the comparison found one: twelve of twelve is no measure for faults that hide.

## Tried

- The four units of `results/k3/build-four.edn` at K0 and, their texts being the same there, at B2; the 23 of 7.3.8's r15 (whose build record holds no digests of the Rust; the one text newer than the image, lib__cmdline's, compiles to the image's code): no difference (`results/compare/`, `was/7.3.8/results/compare/r15.tsv`).
- The 23 of 7.3.11 at K0 (`results/compare/r15.tsv`, `results/k3/build-r15.edn`): the same, 793,606 functions entered and bytes sent in order, 64,587 calls of 164 functions judged, no difference. 20 of the 23 units are
  entered; `hexdump` is not, `ctype` has no function, `map_kernel` runs before anything is watched. The walk over the table of alternatives, whose entries stand in another order: the same
  2,086 calls, but 3 that a jump's length explains (Arbace's survey). Not judged: the stores of 16 calls with more than 32,768 each; 382 functions of the units that this boot doesn't enter.
- The 23 with lib-1's 34 in one kernel at K0 (`results/compare/k3-lib-1.tsv`, ladder's build): the same, 788,045 functions entered and bytes sent in order, 86,405 calls of 238 functions judged, no difference. The first runs
  showed 22 and 42; each was the comparison's: a printed size, the table's order, places of calls in functions that stand in another order, and a copy of a function that gcc made judged by the function's signature.
- The 28 of `results/k3/build-a-fs.edn` at K0 (`results/compare/a-fs.tsv`): the same, 785,375 functions entered and bytes sent in order, 72,795 calls of 257 functions judged, no difference. Two rules were needed: a constant that
  the kernel writes into its code at the start stands at other places in each build, and at another number of them; and gcc leaves out a variable that nothing reads once the constant is in the code (7 bytes left in it by the Rust, not judged).
- a-arch's 33 units at K0 (`results/compare/a-arch.tsv`): the same, 701,067 functions entered and bytes sent in order, 76,732 calls of 326 functions judged, no difference. b-1's 138 (`results/compare/b-1.tsv`): the same, 775,186
  in order, 74,287 calls of 363 functions; 69 units are judged, 52 this boot doesn't enter, 12 have no function with a signature, 4 have none that is known to be Rust, 1 runs before anything is watched. Five rules were needed. The calls
  of one caller through one static call are judged together, for gcc and LLVM share such calls differently. A function inlined in a function that is itself inlined is not a call too few. Two calls of a function are paired by what they
  were given, when one build makes one more or in another order. A page without a name is known by its number, not by its bytes. The order of calls inside the sort of a table is not compared, only the order it leaves.
- b-2's 141 units at K0 (`results/compare/b-2.tsv`): the same, 702,372 functions entered and bytes sent in order, 244,479 calls of 501 functions judged, no difference. base-180's 180 (`results/compare/base-180.tsv`, ladder's
  build, its `.data` and `.init.data` filled up): the same, 693,591 in order, 100,264 calls of 519 functions, no difference; 1,951 of its functions this boot doesn't enter. b-all's 382 (`results/compare/b-all.tsv`, `.data` filled up): the same,
  620,098 in order, 276,347 calls of 908 functions, no difference; 222 units judged the same, 137 not entered. b-3's 117 were not compared: `.data` was smaller there, by enough
  to move the pages behind it, and its tree was gone before `TREE` was there.
- The memory allocators and the scheduler at K0, 33 units each: a-mm (`results/compare/a-mm.tsv`; memblock, percpu, vmalloc, page_alloc and slub among them) the same, 747,373 functions entered and bytes sent in order, 87,631 calls of 348 functions
  judged, no difference; a-sched (`results/compare/a-sched.tsv`; workqueue and the four of kernel/sched) the same, 777,068 in order, 76,957 calls of 393 functions, no difference. `.data` was filled up in both. Not judged there: what 31 and 41 calls stored
  that store more than 32,768 times (console_init and setup_arch, in a-sched 13 of schedule's 70 calls too), in a-sched one slot of the table of waiters that __wake_up_bit is given (a hash of an address), and the functions that this boot doesn't enter.
- **b-one, all 541 units of K0** (`results/compare/b-one.tsv`, `.data` filled up): the same, 553,081 functions entered and bytes sent in order, 303,517 calls of 1,491 functions judged, no difference; 319 units judged the same, 184 not
  entered, 36 with no function that could be judged, 2 not compared. New there: an argument that the Rust doesn't read, and that a caller in its unit therefore leaves unset, is not compared: 138 arguments of 83 functions,
  told by LLVM's last IR (`bin/lib/llvm_args.py`, the batch's `NAME.args.tsv`; `bin/compare` says the number). An argument that the Rust ignores and C uses would show only in what the function returns and stores. Compared with
  them, a kernel of the same texts had 17 differences, in three arguments of two functions.
- b-4's 73 units at K0 (`results/compare/b-4.tsv`): the same, 780,355 functions entered and bytes sent in order, 73,999 calls of 365 functions judged, no difference. b-5's 72 (`results/compare/b-5.tsv`, `.data` and `.init.data`
  filled up): the same, 778,034 in order, 74,349 calls of 371 functions, no difference. New there: LLVM makes a variable of its own of a field of a structure, and such a part is held against the field; an entry of a table of pages
  or an interrupt's gate counts by the symbol it leads to; a static call can be a jump on a condition in one build and a call in the other.
- What judged each function of a compared kernel, its boot, the generated harness on the same text, or neither: `bin/lib/held_by.py`. For the 23 at K0, 546 functions with a signature: 155 by both, 9 by the boot alone, 360 by the harness alone, 22 by neither (`results/compare/r15.held.tsv`). `init/main.c` was drawn 60 cases a function, the others 300. The harness has no table for
  `setup.c` and `gdt_idt.c`, which K0's boot judges in part. Held means on the blocks its drawn inputs reached, not on all; and 1,498 helpers without a signature and 517 names of two units are in neither number.
- B3 with the same four, a rehearsal, for three of their texts are others there: no difference in what the functions did. The order differs twice, both times by C's code being 768 bytes larger,
  which can't be filled up: a size printed, and the unwinder's table. Status 1, and `OUT.txt` says why.
- Faults planted in copies of lib__string (a length one too great; bytes left behind a string's end, at K0 and at B2) and lib__cmdline: named by function and argument or place. The first two leave the transcript as it was but for the clock.
- A fault on a path the boot does not take is not found. No judge of a boot can.

## Asked of the runs already made (2026-12-28)

A reader found 18 kinds of a real fault that the comparison took for the same (a pair of small programs for each; none was found in a kernel). Some leave a trace in a run's own output. Here is what the kept outputs say, read from the logs alone; nothing was run again.
The numbers in the heads are the reader's. "Path" compares the functions entered in their order, "trees" the calls between units.

| run, its log | same end, and no line "compared up to the limit" (2, 9) | forced ticks | jump-label and static calls (3) | passed over inside a table's walk (4) | folded functions (11, 12) | a variable of one image alone (14) | a question the other never asks (15) |
|---|---|---|---|---|---|---|---|
| `b4-368`, path; the log of the record | yes: both halt with interrupts off; no such line | 15 and 15 | static calls: 1,612 places and 1,675, not 0; jump labels: not answerable from the log | 18,877 judged calls in the walk over the alternatives, not judged there; the sort of the static calls' table, not compared | all 885 pairs are named; 22 beside the allocator's two entries are of two units, read below | 10, all ours alone | `strlen` from `insert_header`, 6, ours; `strncmp` from `unknown_bootoption`, 9, C's; read below |
| `b4-552`, path; a run of the same image by an earlier judge, for the record's own log is not kept | yes, the same; no such line | 15 and 15 | 1,612 and 1,689, not 0; jump labels: not answerable | 56,369 judged calls there; the same sort | all 1,206 pairs are named; 28 beside the allocator's are of two units | 12, all ours alone | the same two |
| `b-one` (K0), path; the log of the record | yes: both at the line asked for; no such line | 0 and 0 | 208 and 222, not 0; jump labels: not answerable | 45,635 judged calls there; the same sort | all 1,138 pairs are named; one beside the allocator's is of two units, 3 have a name that can't be read | 11, all ours alone | none |
| `alp-8`, trees; the log of the record, which says NOT the same | both at the limit of 300 million instructions; trees have no such line. After difference 796 the two don't come together again, and **what follows was not compared** | 0 and 0; the ticks 11,272,000 and 11,272,500 | static calls 21,296 and 22,108; no line for jump labels | six kinds of walk, named, 7 in all. How much was in them: not answerable, for the 1,555,188 held events that found no partner are also those behind the end | 414 and 429 functions, 40 of each named, without their callers: not answerable | 3, by name | not answerable: only the allocator and one hash are counted by name |
| `a64-relinked-19a`, trees | yes: both power off | 0 and 0 | jump labels **389 and 385**, not 0; no line for static calls | no walk is named; 41 held events of 1,703,619 found no partner | 400 and 4,253 functions, 40 of each named: not answerable | 3, by name | helpers by name and number only: `strcmp` 477 and 0, `memcmp` 10 and 42,972, `strlen` 87 and 2,899; whether one was never asked: not answerable |
| `a64-relinked-19b`, trees | yes, the same | 0 and 0 | **389 and 385**, not 0 | none named; 41 of 1,703,806 | 392 and 4,353, 40 named: not answerable | the same 3 | the same numbers |

- **Folded functions of two units (12)**, looked up in the units' objects and in the images of `b4-773`, whose units are the same print, which goes beyond the logs. Where C enters `__kmalloc_cache_noprof` for a size known when compiling, ours enters `__kmalloc_noprof`; where a caller stands on one side only, the other image has it as a part of its own caller. This was read for
  `set_inverse_trans_unicode` and `disk_seqf_start`, for the others it is taken from the names. The rest are string helpers, `seq_write` for `__seq_puts`, the walk over memory's nodes, a hash, and one more: `iput` from `vfs_unlink` (`b4-552`), which looks like a call left out and isn't one: ours makes it in `d_delete_notify`, a function there.
- **The variables of one image (14)**: in the three path runs C's image has none of them, nor a name that begins so (by the symbols of the references `k0` and `b4`): gcc left them out. So no second name stands beside them; what ours writes there is seen by nobody but ours.
- **The questions (15)**: `insert_header` measures a name before it asks whether the tree is empty. C's 9 `strncmp` from `unknown_bootoption` are made in ours, too, in `strstarts`, which is a function there and was passed over with what it calls.
- **The two odd lines of the arm64 pair**, read in the runs of `a64-relinked-19b` by the one who made them. The four calls more are no jump labels: C calls `kprobe_add_ksym_blacklist` with the address of four functions whose first instruction is a key's place in C's image and isn't in ours, so the comparison took the
  argument for a place and passed the four over, seen in C alone. That was a fault of the comparison (the reader's 10), cured in Arbace: 385 and 385, and the four are compared and are the same. Of C's 477 `strcmp`, 473 are one comparison with a constant of 15 bytes in `find_syscall_meta`, which LLVM makes in place,
  1 is of two constants, and 3 lie where the two builds ask in another order: ours makes as many there. The 41 held events without a partner lie within the six differences by the path; no walk is behind them.
- **Nothing in any output** says anything of 1, 5, 6, 7, 8, 16 and 18: that takes a run by a judge that counts them.

## What the comparison of 773 units only tells, by cause (2026-12-28)

B4's kernel with all 773 units in Rust, the whole boot (the rows are those of the comparison before it, one for one): no difference in 725,400 events in order, 545,907 calls and 997 writes to ports, devices and model registers, and
903 rows that are only told. `bin/lib/told_check.py OUT.txt C-IMAGE IMAGE plan/compare-told.tsv` sorts them and holds what the table claims against both images' symbols and code, for each row, not for an
example. **179 rows are explained and in the table; 724 are not in it.** None of this is ruled by the user. How often a row comes is not held: a known row hides one more of its name.
(2026-12-29: the record is a newer one now, by a judge that tells more: 1,179 rows, 560 with a reason, 619 without; see "What a pointer into a caller's frame means" above. What follows is the reading of the 903.)

| rows | times | kind | an example: the C kernel's name, the Rust's | why, and what was checked on all rows | in the table |
|---|---|---|---|---|---|
| 658 | 79,611 | a pointer into the callers' frames | `nbcon_enter_unsafe`, argument 1, 8,601 times: no symbol in either, a local of a caller's | each compiler lays a frame out by itself. By the signatures 503 rows are arguments that are pointers, 150 a word that was left, 1 a result, and 4 are no pointers to a local but numbers that lie in a stack's area (`__get_vm_area_node`, `__vunmap_range_noflush`, `flush_tlb_kernel_range`, `lookup_address_in_pgd_attr`). **Which local is meant is not judged**: another one of the caller's would not be seen | no: a rule |
| 73 | 109,443 | the same string | none, `.Lc2r_str_95`, 5,344 times | string literals: gcc's have no symbol, c2r's have a number. All 2,732 of c2r's and all 457 `__func__` lie in `.rodata`; no string without a name stands in `.data` or `.init.data` of one image alone | yes |
| 36 | 7,563 | a name for several things, any of them | `dev_attr_type` at 4 places, `dev_attr_type` at 4 | statics of several units. Their 31 names stand as often in both images, in the same units, one by one in the order of the addresses; the variables' contents are the same when an address is read by its name. **Which of them a pointer led to is not judged** | no: a rule |
| 27 | 537 | a call that comes back in neither run | `do_exit`, `do_exit`, 86 times | a thread's end, a thread asleep at the halt, the halt. The numbers of the calls inside each other agree; what comes once came once. Its own stores are not compared | yes |
| 26 | 7,933 | a name, though other bytes stand there | `ret_from_fork_asm`, `ret_from_fork_asm`, 7,344 times | the name stands once in each image (9 rows), or only one of the three `landlock_hooks` is long enough (17): the name decides, the bytes are addresses of each image's own | yes |
| 20 | | a compiler's copy | `iput.part.0`, `iput` | gcc's endings `.part`, `.isra`, `.constprop`, each found in one image alone; one is of a function with a variable number of arguments, which stays C. What the copy itself was given and stored is not compared | yes |
| 13 | 36 | a variable that one image alone has | none, `msg_buckets` | written when the kernel starts and read by no instruction of the kernel with Rust: gcc left it out | yes |
| 11 | 3,170 | a question more to a helper | `strlen` from `parse_args`, 2,583 times | `strlen`, `memcmp`, `strncmp` store nothing and call nothing in either image | yes |
| 9 | 720 | a number raised in another order | `cpu_tlbstate+0x38`, `cpu_tlbstate+0x38` | the count of the TLB's flushes, by its place and the functions; the images have another number of static calls to patch (1,612 and 1,730). Read, not checked: the output has no values | no |
| 5 | 85 | a thread whose stack was given up | `do_exit`, `do_exit`, 17 times | 17 of each of the five calls in the chain | yes |
| 4 | 58 | an empty string of c2r's | none, `.Lc2r_str_15` | c2r has an empty literal of each name | yes |
| 1 | 953 | an empty string, without a name in both | none, none | **not explained**: any zero byte without a name would pass | no |
| 1 | 1,306 | folded, "no --units" | | the record's run has no lists of units. By hand with them (`--path --units`) the row is gone, and 197 places are told instead, all read, none the Rust's (plan/LADDER.md) | no: a rule |
| 1 | 57,041 | the walk of the alternatives' table | `__alt_instructions`, `__alt_instructions` | 1,615 entries and 2,019, of the same features in both, 34 of them another number of times. **That each place was patched rightly is not judged** | no |
| 18 | | what the machine says in words of its own | | 17 below; and the functions that were never entered in both | no |

Of the last kind, by cause:

- *Places in the code* (5 rows: where a function was called, or is called; a distance to it; what sets its other arguments; what is part of its caller in one image): each image's code lies elsewhere. The judge took
  each by the function's name; the output names none of them, so nothing here could be checked.
- *Static calls and the TLB's count* (5 rows): the images have another number of places to patch.
- *Not explained*, 6 rows: 16,699 bytes left at places without a name; 631 bytes where the other run has what a stack's frames left; 140 bytes in another slot of a table; 804 bytes written into the units' own code; 2 constants
  written into the code of the second image alone; the stores of 412 calls with more than 32,768. The output doesn't name the places; the judge would have to.
- The 51 arguments that neither image's code reads can change nothing, if the judge reads the code rightly; not checked here.
- *Never entered in both* says less than it seems: of its 9,455 functions 87 are entered by the kernel with Rust when it boots under KVM (`results/k4/b4-773.entered.tsv`). 36 of them have no function in the C kernel (33 are
  c2r's own `c2r_ra_*`, the allocators' shims), so nothing stands for them there; 51 are in both, and that boot is another machine's (timers, page faults that wait). Those 36 are judged only by what their callers store and call.

What a rule could judge, the largest first:

1. *Frames*, 658 rows: while a caller's frame stands, the places in it must go together one to one, and stay together. Then another local than C's is seen as soon as either of the two is used twice. The four numbers can be held by
   how far they are from the stack's own beginning.
2. *Several things of a name*, 36 rows: hold the place by its unit, or by its rank among those of its name where both images have as many.
3. *Folded*, 1 row: with `--path --units` leave out what `plan/compare-ways.tsv` names and the helpers that only read, and take a caller that is itself a part of another as one with it.
4. *The alternatives*, 1 row: what stands at each patched place after the walk, against the entry's own replacement, in each image by itself.
5. *Places without a name*, 2 rows: the nearest name before it and the distance, told, so that they can be read.
