# kernel-demo

**Linux 7.3.11 in Alpine Linux's configuration, its C files translated to Rust by a program, booted, and held against the same kernel in C.**

The translator reads one C file after another and prints Rust that is meant to do the same. It is written in Arbace, a language and platform (https://github.com/arbace/arbace). This repository has the plans, the tests and the records of what
each kernel did. **The Rust itself isn't here, and no kernel:** both are made from Linux, which is under the GPL ("What is not shown", below).

The demo asks one question: does the Rust do what the C does? The Rust is `unsafe` and close to the C, not nicer or safer than it.

<!-- numbers:kernels -->
| kernel | its C files in Rust | its boots that say what C's say | its Rust functions that these boots run | what in it is not Rust |
|---|---|---|---|---|
| **Alpine's, x86-64** (`alp-12`) | **2,229 of 2,229** | 6 of 6 | 17,285 of 49,311 | its 55 assembler files; the setup code, the unpacker with EFI's stub, the real-mode trampoline and the vDSO, which are C by gcc, and assembler |
| the same, **hardened** as Alpine's C is (`alp-12h`) | **2,229 of 2,229** | 6 of 6 | 17,289 of 49,337 | the same |
| the 25 **modules** that these boots load, on `alp-12` | **123 of 123** | 5 of 5 | not counted | the glue that the kernel's build writes for each module, in C |
| **Alpine's, arm64**, in an emulator (`m2n`) | **2,121 of 2,122** that have code | 10 of 10 | not counted | `lib/crc/crc64-neon.c`, in C; one function of `arch/arm64/kvm/nested.c`, in C; its assembler files |
| the same, **hardened** as its C is (`m2h`) | **2,121 of 2,122** that have code | 10 of 10 | not counted | the same |
| 38 **modules** for arm64, on C's kernel and on `m2n` | **169 of 169** | 5 of 5 | not counted | the glue, as above; 1 assembler file |
| a **minimal** one, x86-64 (`b-one`) | **541 of 541** | 2 of 2 | 2,396 of 12,714 | one variable, the first processor's interrupt stack, in C (`plan/LADDER.md`); its 27 assembler files; the setup code, the unpacker, the real-mode trampoline and the vDSO, which are C by gcc, and assembler |
<!-- /numbers -->

"Boots that say what C's say": what the kernel and its programs print on the console is what C's print, but for recorded kinds of lines. "C files" are those linked into the kernel's image, or into the modules (16 of arm64's hold no code and aren't counted); the assembler that stands inside a C file is
carried over as it is. "Hardened": compiled with the protections that Alpine's kernel has in C, such as a guard on the stack. The plain ones are without them:
a function that writes past its own stack isn't noticed there.

The names in brackets are those of the records. `alp-` is a kernel in Alpine's configuration, and the number says which one we made; `b-` and `b4-` are smaller kernels, `m` is one for arm64; an `h` at the end means hardened. The numbers here are written by `bin/numbers` from the records in `ref/` and `results/`; `plan/STATUS.md` has them all, and each file by name.

## How it is checked

A *judge* here is a program that holds a record to C's and says pass or fail. Its *controls* are wrong cases that it must refuse.

<!-- numbers:checks -->
- **The console.** Every line that a kernel prints and that its programs print is held to C's, byte for byte: in the six boots of `alp-12` 2,532 of 2,574 lines are the same; the other 42 are of recorded kinds, such as an address, a size or a time, and each number in them is checked against its source. `bin/judge-boot`
- **Call by call.** Both kernels run on a machine in software, and what each function gets, returns and stores is compared: 545,907 calls of 2,995 functions, compared and equal, in `b4-773`, a smaller kernel with all its 773 C files in Rust. 1,179 kinds of things were only told, not judged, and 619 of these are not explained. A stricter run of the same two kernels also compares the instructions that steer the processor or order the memory, such as `invlpg`, a write to CR3 or a lock: 117,272, all the same. It holds the order of the stores at 118,269 points; 31 stores are told as moved, each put to a cause. `plan/COMPARE.md`
- **Function by function.** C's function and ours get the same inputs, drawn at random, and what they return, store and call is compared. Of Alpine's kernel `alp-11` 16,204 functions that its boots don't run agree; `alp-12` is a later print of the Rust and has not been tested so. Of the minimal kernel 16,233 of 16,533 agree, 294 could not be judged, and 6 differ by what the test itself sets up; 16,258 of them were tested on an earlier print of the Rust. `plan/KHARNESS.md`
- **Devices and processors.** `alp-8` on emulated PCs with disks, cards and USB, 26 starts, and `alp-10` with two and with four processors, 6 starts, say what C's say. `plan/Q35.md`, `plan/SMP.md`
- **The data.** Each named variable of C's files, 39,779 in `alp-11h` and 36,195 in `m2n`, is held to the Rust's: its size, its bytes at the start, where its pointers lead. None has another value, but 2 on arm64 with random numbers that each compile draws anew. Where rustc's optimizer took one apart, 190 and 153 times, the object before that step is compared. What has no name isn't compared. `plan/data.tsv`
- **The tables.** The kernel patches its own code by tables that its build makes. Each row of four of them is held to the instruction it names, and those instructions to the rows: 263,378 rows of `alp-12h`, 0 wrong. `bin/lib/image_rows.py`
- **The hardening.** `alp-12h` has the stack protector and the cleared registers in all 2,229 files. On the kernel in C a stack smashed in a module, of C or of Rust, stops the kernel by name, 2 of 2, and without the module's hardening it is not noticed as such; `alp-12h` did the same (`plan/ALP.md`). `m2h`, on arm64, also signs its return addresses: there a frame written over its end stops the kernel by name, and a changed return address ends the task, as in C's. `plan/HARDENING.md`
- **The judges themselves.** Each must refuse what is wrong. Of the faults planted in the minimal kernel's Rust to try the tests on random inputs, 174 were found and 17 missed; 34 lay where no input came. `results/kh/mutants.tsv`
<!-- /numbers -->

What each check found, and what it can't see: `plan/STATUS.md`, "What each check found".

## What is not shown

<!-- numbers:limits -->
- **Most of the Rust doesn't run in the boots that judge it.** The six boots of `alp-12` run 17,285 of its 49,311 functions, 35 %. A passed boot says nothing of the others.
- **Many functions have never run at all.** Of the 32,103 that the boots of `alp-11` leave out, 15,805 ran in other starts, most with programs of ours on an older kernel with the same machine code there. 15,347 have run in no start: for 14,702 of them there is the test on random inputs alone, for 645 no verdict, each with its reason (`plan/KHARNESS.md`). The other 951 are the translator's own. Nobody has counted this for `alp-12`, a later print of the Rust.
- **Alpine's kernel is compared call by call only at the start of its boot**, and an older one: `alp-8`, 21,995 calls of 284 functions, with 6,781 differences. Each is put to a cause, none of them wrong code so far; not every cause is proven. `plan/ALP.md`
- **13 files of `alp-12` make a check of a size fewer than the C**, as the kernel runs. `results/k4/alp-12.less.tsv` names them.
<!-- /numbers -->
- **The comparison call by call has gaps, the stricter one too.** The stricter one was run on two smaller x86-64 kernels and on `m2n`, not on Alpine's x86-64 kernel, each over one boot on one processor. It says nothing of a function that this boot never enters: in `b4-773` that is
  1,053 of our 1,479 functions that hold an instruction which steers the processor. Behind some points the two memories stayed unlike, and a store in the wrong order could hide there. `plan/COMPARE.md`
- **Where C reaches outside an array and goes on, our kernel ends the task.** Rust checks each index. gcc's code doesn't, and uses whatever happens to lie beside the array. Some such places are known. By our reading each takes broken or very unusual input, so an ordinary machine reaches none of them, and no boot of ours has met one. `plan/KHARNESS.md`
- **No real hardware.** Every boot is in a virtual machine or an emulator, the x86-64 ones all on one host; no real arm64 processor has run arm64's Rust.
- **Less is known of the arm64 kernels than of the x86-64 ones.** Nobody has counted which of their functions run. One comparison call by call is recorded, of `m2n` over one boot with a small program: 3,741 differences in 2,934,117 calls, put to causes by their kind. No test on random inputs is recorded. For these two kernels four rules of the judge were widened after a boot was seen, each with its reason. `plan/ARM64.md`
- **`m2h` isn't hardened in everything.** Its return addresses are signed, its stack has the guard, and registers are cleared at a return as in C's build, but for x16 and x17, left on purpose, and one function, `__request_module`: it leaves x7, and its entry has no guard. The 38 modules in Rust
  that it loads aren't hardened. Two judges that share no code read the whole kernel and say the same. The second, of which only the record is here, read 47,139 functions, and left unjudged 19,565 words that belong to no named function and 394 that it can't decode. `plan/HARDENING.md`
- **Nor is `alp-12h`.** Ten functions of Rust's own library, which stop the kernel with a message, have neither protection. In `alp-11h` it was eight, and the entry of `__request_module`, which has its guard now. `plan/HARDENING.md`
- **Five things in Alpine's kernel were not as in C.** In `alp-8`, `alp-9` and `alp-10` one record of a trace point has four bytes with a clock's value where C has 0: that is the translation's doing. And one start of `alp-8` with two processors stood still. It did not happen again in 116 more starts of that kernel, and
  nobody knows whose fault it was (`plan/DEEP.md`). And `alp-12` keeps one record of a debug message that this configuration never prints; gcc drops it (`plan/ALP.md`). And in `alp-8` to `alp-12` six functions that write a trace point's record for perf give another address as its caller. And at the very end of a program's memory `alp-12` is stricter than C's kernel. Both are in `plan/DEEP.md`.
- **Not safer, not faster.** No claim is made of either. Races are tried by a few starts, not excluded.
- **Not quite the kernel that Alpine ships.** One option is off, in the C kernel here too: gcc's `latent_entropy` plugin. So the randomness early in the startup is weaker (`plan/ALP.md`, ALP-D2). Alpine's other modules, hundreds of them, aren't translated.
- **The Rust itself isn't here, nor is any kernel.** They are works made from Linux, which is under the GPL, version 2; this repository holds no source, no translation and no build of it. What is here are their records: transcripts, counts, digests.
  The translator is published with Arbace; which commit, and what else a kernel needs, says `plan/RUN.md`.

The full list: `plan/STATUS.md`, "What is not proven, in full".

## Try it

**With bash and Python 3, no network and no kernel build:** clone this repository, and `bin/demo check` (or `make check`) runs every judge over the records again, with the controls that each must refuse, and holds the tables of these pages to the records. It takes a few minutes.

**The C kernel, built and booted from the pins:** on Alpine Linux edge, amd64, with `/dev/kvm`, `bin/demo all` fetches Linux by its digest, builds the minimal kernel, boots it and judges the boot, in about ten minutes and the time of the downloads. It needs an Arbace checkout, TamaGo's Go,
exact versions of the compilers and about 3 GB of disk. **On a new machine it may stop, because Alpine keeps only the newest packages:** `plan/RUN.md` has the steps, where they can stop, and the other commands.

## How a kernel is made

Arbace reads a C file and prints Rust; rustc compiles it; the kernel's own build links it in the place of gcc's object, with GNU's tools; a small monitor of this repository boots it on `/dev/kvm`. The arm64 kernel is linked by Arbace's own linker and booted in QEMU. What Arbace has of its own for each step is in `plan/STATUS.md`, "The road from C to a booted kernel".

## The rules

- **The kernel is fetched, never edited.** It is pinned (`pin/linux.edn`). A planted fault is made in a copy.
- **Nothing of the kernel is committed.** Linux is under the GPL, version 2. No source, no configuration made from it, no object or image and no
  translation is in this repository: they stay in a store outside it (`bin/lib/store.bash`). What is here is our own text, digests, sizes, names of
  files and functions, and what kernels printed while booting (`LICENSE.md`).
- **Only general work goes into Arbace.** What serves this kernel alone stays here.
- **Every difference has a recorded class with its reason**, or it is a failure.

## When it is complete

The demo has an end: this list. A row is done when what its second column names stands in a record here.

| | done when | state on 2027-01-01 |
|---|---|---|
| Alpine's x86-64 kernel, every C file of vmlinux in Rust | all files whole, the kernel boots and is judged; each size check fewer than gcc's named | done (`alp-12`): no C is left in them; the few that make a check fewer are named (`results/k4/alp-12.less.tsv`) |
| that kernel proven, as far as tests go | its boots, programs of ours, the harness: no difference that is the translation's; each function entered, held or named with a reason | done for `alp-11`: each of the 32,103 functions that its boots leave out is in a table, 645 of them without a verdict, by name and with a reason (`plan/KHARNESS.md`). `alp-12`, a later print, has had its six boots only. Four small differences are the translation's: one seen up to `alp-10`, one in six functions of perf's records and one at the very end of a program's memory (`plan/DEEP.md`), and one record of a debug message that `alp-12` keeps and gcc drops (`plan/ALP.md`) |
| the modules that its boots load | all in Rust, judged with one processor and two | done: all 25 in Rust with nothing of gcc's in them but what the kernel's build writes for each, judged on `alp-11` and `alp-12` and, hardened, on `alp-11h` (`plan/MODULES-ALP.md`) |
| one shared crate for the kernel's headers | the minimal kernel boots over it, the same machine code, and it is the way taken from now on; then Alpine's | done for both: the minimal kernel and Alpine's (`alp-12`) boot over it, and each file's machine code is the same as without it (`plan/CRATE.md`) |
| more than one processor | boots of C and of Rust with two and with four, judged | done, on x86-64 |
| the same on arm64 | every C file in one kernel, whole or named; it boots and is compared | done, in an emulator: every C file with code but one is in one kernel, plain (`m2n`) and hardened (`m2h`), the one and one function more named. Both boot as C's does. A round of about a hundred machines beside C's kernel was made with `m2`, `m2n`'s code under other names, and with a first link of `m2h` that differs in one file (`plan/ARM64.md`) |
| hardening | each protection that Alpine's options give to C is there in Rust, or named with why it can't be | done in one kernel for each machine, `alp-12h` and arm64's `m2h`, with every Rust file hardened; what is named or still owed for it stands in `plan/HARDENING.md` |

**Not part of it:** Alpine's other modules, hundreds of them; less `unsafe` in the Rust; the assembler files as Rust; real hardware; a faster kernel (`plan/SPEED.md`).

What has begun here and goes on elsewhere: the Lisp machine, where Arbace is the only program on a kernel (https://github.com/arbace/lisp-machine).

## Where things are

- `plan/STATUS.md`: the numbers in full, every kernel, every file, every milestone, and the words used on these pages. `plan/RUN.md`: how to run it. `plan/DECISIONS.md`: the decisions.
- `plan/`: a page a subject. The references: `K0`, `B2`, `B3`, `B4`, `B4C`, `INPUT`, `ALP`, `PROGRAMS`, `WIDE`, `Q35`, `ROAD`, `BULK`. The translation: `K1`, `PRINT`, `K3`, `LADDER`, `UNITS`, `BOARD`. The judges: `COMPARE`, `KHARNESS`. The stack: `STACK`. The hardening: `HARDENING`. The speed: `SPEED`.
  Arbace's side: `KN` (machine code without rustc), `TOOLS`, `MACHINE`, `ARM64`.
- `ref/`, `results/`: the records. `was/7.3.8/`: those of the kernel version used until 2026-12-25.
- `pin/`: what is fixed by version and digest. `test/`: the judges' classes. `init/`: the programs that the kernels run. `vmm/`: the monitor. `rust/`: what a Rust unit is linked with. `bin/`: every command.

## License

The demo's own content is Copyright (c) the Arbace authors, under the Eclipse Public License 1.0. `LICENSE.md` holds its text and says what here comes from the kernel, what was written against it, and what the records hold.
