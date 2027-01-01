# Status

The numbers in full, how each is proven and what is not; then which files of the kernel boot in Rust, in which kernel, by which record; then the milestones. The four tables marked below are written by
`bin/numbers` from `ref/` and `results/`; `bin/numbers --check` fails when they are out of date.

Terms used on every page:

- **Arbace** is a language in the family of Lisp, derived from Clojure. It reads programs of other languages into its own data,
  nested lists called *forms*, and prints them back or compiles them. **c2r** is its translator from C forms to Rust.
- A **unit** is one C file of the kernel as the compiler sees it, all its headers included.
- A **reference** is a kernel in plain C, built by a fixed gcc and booted once; what it printed is recorded in `ref/`.
- A **record** is a file in `ref/` or `results/`, written by a script, never by hand. The numbers of the tables on this page are taken from records by a script. On the other pages a number without a record is marked as reported, or the page says how it was measured.
- A function is **entered** when a boot runs it at least once. That is no proof that it is right.
- A **ticket** is one run's turn under Arbace's `bin/heavy-lock`, which lets heavy runs have their memory one after another.
- **Drawn inputs** are made at random by a program, each by its type (`plan/KHARNESS.md`). A function is **held** when C's and ours did the same on all of them that could be judged.

## The numbers in full

This table is written by `bin/numbers` from the records. `README.md` has the few of them that a first reader needs, written the same way.

<!-- numbers:totals -->
| | | record |
|---|---|---|
| C units in Rust in one kernel that boots, the minimal kernel | **541 of 541**; 13,134 functions (1,847,606 bytes) are rustc's, 0 compiled from C beside them | `results/k4/b-one.*`, `results/k4/build-b-one.edn` |
| C units in Rust in one kernel that boots, the reference `b4` (a disk) | **773 of 773**; 15,908 functions (3,581,579 bytes) are rustc's, 0 compiled from C beside them | `results/k4/b4-773.*`, `results/k4/build-b4-773.edn` |
| C units in Rust in one kernel that boots, the reference `alp` (Alpine's whole configuration, OpenRC to the halt) | **2229 of 2229**; 13 of them in part, 0 functions of theirs left to C, a run-time size check fewer or weaker than gcc's in 13; 16 make a check of a copy more than gcc's; 51,847 functions (13,338,300 bytes) are rustc's, 0 compiled from C beside them | `results/k4/alp-12.*`, `results/k4/build-alp-12.edn` |
| Rust functions that the first boot enters in the kernel `alp-12` | 7,554 of the 49,311 that the count can put to a unit | `results/k4/alp-12.entered.tsv` |
| C against Rust, call by call, in the kernel `b4-773` | 545,907 calls of 2,995 functions judged, **0 differences**; the order of 725,400 events: **0 differences, without the bytes of `.orc_lookup`, which each kernel fills by its own layout, the entries of `next_slab_obj,cpuid_read_generic,rhashtable_jhash2` passed over; 997 writes to ports, devices and model registers: 0 differences; 1,179 kinds of things are only told, not judged, 619 of them not explained; control instructions (`invlpg`, a write to CR3 and the like) and the interrupt flag are not compared by this judge** | `results/compare/b4-773.tsv` |
| C against Rust by the stricter judge, in the kernel `b4-773`, one boot | 545,907 calls of 2,995 functions judged, **0 differences**; control instructions and what orders the memory: 117,272 the same, **0 differences**; the order of the stores held at 118,269 points: **31 told as moved**; behind 491 points the two memories stayed unlike, and a moved store could hide there | `results/compare/b4-773-strict.tsv`, `plan/COMPARE.md` |
| C against Rust by the stricter judge, in the kernel `c-one`, one boot | 303,733 calls of 1,476 functions judged, **0 differences**; control instructions and what orders the memory: 90,470 the same, **0 differences**; the order of the stores held at 90,851 points: **3 told as moved**; behind 98 points the two memories stayed unlike, and a moved store could hide there | `results/compare/c-one-strict.tsv`, `plan/COMPARE.md` |
| C against Rust by the stricter judge, in the kernel `m2n` (arm64), one boot | 2,934,117 calls of 4,285 functions judged, **3,741 differences**; control instructions and what orders the memory: 610,538 the same, **9 differences**; the order of the stores held at 611,273 points: **10 told as moved**; behind 863 points the two memories stayed unlike, and a moved store could hide there | `results/compare/m2n-strict.tsv`, `plan/ARM64.md` |
| C against Rust, function by function, on drawn inputs | 525 units, 16,533 functions: 16,233 held, 294 not judged, **6 differ**; **468 of the units, with 16,258 of the functions, judged on the previous kernel**: they have another Rust text since | `results/kh/units.tsv` |
| the same, over all Rust functions of the kernel with every C file of its own in Rust | 12,500 functions: the boot enters 2,368, the harness holds 10,523 (**7,359 with every block entered**, 560 with less than half), both 2,169, neither 1,778; **counted on the previous kernel**, of which 468 units have another text since | `results/kh/table.tsv`, `neither.tsv`, `thin.tsv` |
| the same, its controls: faults planted in the Rust | 174 found, 17 missed, 34 never run by a drawn input, 31 change nothing a caller sees, 44 are no Rust | `results/kh/mutants.tsv` |
| the same in Alpine's kernel (`alp-11`), the functions that no boot of its own enters | 32,103 functions: held 14,384, held and entered by a program 1,502, held on lent memory alone 318, entered by a program 10,202, entered by a start of an older kernel with the same object code 4,101, c2r's own 951, **neither 645** (void 403, in gcc's object only in their callers 209, assembler text in the C file 21, differing, read by hand 6, a clean-up that the translator made 4, lacks a size check 1, gcc's object has the function 1) | `results/kh/alp/ends.tsv`, `functions.tsv`, `code.tsv` |
| C units compiled by Arbace's own back end in one kernel that boots | 773 units, 40,946 functions, 6,315,146 bytes | `results/k3/b4-own.*`, `results/k3/build-b4-own.edn` |
| gcc's code against that of Arbace's own back end, call by call, in the kernel `native-7` | 345,577 calls of 1,581 functions judged, **4 differences**; the order of 730,855 events: **0 differences** | `results/compare/native-7.tsv` |
| Alpine's kernel in C: units of which one of the six boots enters a function | 1,787 of 2,180 | `ref/reach-alp.tsv` |
<!-- /numbers -->

Each file by name, with the kernels that boot with it, is in the last table of this page. No file of the minimal kernel is in part any more; in Alpine's kernel some are, each function named in `results/k4/alp-*.left.tsv`.

**Alpine's kernel here differs from the one Alpine ships in one option that changes what its code does.** gcc's `latent_entropy` plugin is off, in the C reference and in the kernels with Rust. In Alpine's own
kernel it puts random numbers into two starting values at build time, and code into the functions of the startup that stirs them. Ours have neither, so **their randomness early in the startup is weaker**
(`plan/ALP.md`, ALP-D2). On arm64 the C kernel was built with the plugin, the Rust units without it (`plan/ARM64.md`).

## The road from C to a booted kernel

What makes the kernels with Rust in them today, and what Arbace has of its own for the same step. "Tried apart" means: judged
by itself, with the results on the page named, but not what built the kernels of the table above.

| step | in the kernels above | Arbace's own |
|---|---|---|
| preprocess a C file | gcc 15.2.0 for the first units, **Arbace** for the later batches (`plan/LADDER.md`) | the same tokens as gcc's in 539 of 539 units (`results/k4/pp-units.tsv`) |
| read it, find its types | **Arbace** | |
| translate it to Rust | **Arbace** (c2r) | |
| compile the Rust | rustc 1.99.1 | not Rust, but from the C forms straight to machine code: see the next row |
| compile what stays C (inline assembler, the other units) | gcc | **a kernel of its own**: all 552 C units of 64-bit code of the minimal kernel compiled by Arbace, booted and judged; 20 units of 16-bit code, which run before the kernel proper, are still gcc's in it (`plan/KN.md`). In a later one, `native-7`, Arbace compiled these as well, and it booted through QEMU's BIOS |
| assemble the kernel's `.S` files | GNU as | tried apart: `plan/TOOLS.md` |
| objtool, the kernel's own pass over the objects | the kernel's | tried apart: `plan/TOOLS.md` |
| link, make the bzImage | GNU ld, ar, objcopy, nm | tried apart: `plan/TOOLS.md` |
| drive the build | make and shell | tried apart: Arbace reads the kernel's makefiles itself, from the configuration file alone; the shell is still needed. The minimal kernel so built, with gcc for the C, is the usual one byte for byte. Alpine's was built around C objects that gcc had made before, and its outer files are not all the same bytes (`plan/TOOLS.md`) |
| boot it | a small monitor of this repository on `/dev/kvm` (`vmm/`, Go) | tried apart: Arbace's own x86-64 machine in software (`plan/MACHINE.md`) |

Beneath every row stay the host's own Linux and Go's toolchain, which built Arbace's executable.

## What each check found

**1. The boot prints what the C kernel's boot prints.** `bin/judge-boot` compares the serial console byte for byte. A line may
differ only if it belongs to a recorded class (`test/classes-*.edn`), and then its number is checked against its own source:
an address against the build's symbol table, a size against the image, a time against the clock. Six configurations have a
reference, from a kernel with no program at all to Alpine Linux's own configuration. In the table under "The references", below, two boots of the *C* kernel are
compared, which shows what the judge lets pass.
The controls are cases that the judge must refuse: a kernel of another configuration, a kernel with one planted fault, a transcript
with a changed line, value or size. A judge that passes one of them fails itself. The C kernels were built a second time at another path, and gave the same bytes, for
`k0` to `b4c` (`ref/*/build-b.edn`); for `alp` this is not done.

Kernels with Rust in them are judged against their reference in the same way, those of the minimal kernel at two command lines. A Rust kernel with a planted fault is refused
(`results/k3/`, the names with `mutant`).

**2. Call by call, what the Rust functions get, return and store is compared with C's.** `bin/compare` runs the C kernel and the
kernel with Rust on Arbace's x86-64 machine and compares, call by call, the arguments, the result and the bytes stored, and the order of all events
(`plan/COMPARE.md`, `results/compare/`). It sees more than the console, but only of functions that the boot enters. The older judge, which made most of these records, doesn't see control instructions, such as `invlpg` or a write to CR3, nor the interrupt flag: one left out
or different passes without a word, in every number by calls on this page that doesn't name the stricter judge (`plan/COMPARE.md`, "What the older comparison doesn't see").
The kernel `base-65` was first reported as different: one byte in one call, and the order of events in 12 places. The byte and five of the places were read in both images; then the comparison got new
rules, each with a planted fault that it must still find. With them it says "the same", at the seven other places too, which nobody has read (`plan/LADDER.md`, "The base").

- The minimal kernel with all 541 units, `b-one`: **no difference** (`results/compare/b-one.tsv`). 138 arguments of 83 functions are left out, because the Rust does not read them.
  Since 2026-12-29 its units are compiled over one crate of their headers, `c-one`, with the same machine code; the comparison has no difference there either (303,733 calls), but it now also
  says what it does not judge: compared and equal, 413 rows told and not judged: 190 were read, and the other 223 are pointers to a variable of a caller's, where the comparison can't say which variable is meant (`results/compare/c-one.tsv`, `plan/COMPARE.md`).
- **The stricter judge** also compares each control instruction, whether interrupts are on at a call's start and end, and the order of the stores. It has compared three kernels, `c-one`, `b4-773` and arm64's `m2n`, each over one boot with one processor. Its numbers are in the first table of this page.
  In `m2n` some calls, some of these instructions and some stores are told as different or moved, in `c-one` and `b4-773` some stores; the causes are in `plan/COMPARE.md` and `plan/ARM64.md`. **It doesn't see** what the boots never enter, which is most functions with a control instruction, nor a store moved where the two memories stayed unlike.
- Alpine's kernel with 124 units, `alp-4`: **not the same, and only the first stretch of its boot is compared.** There 18,100 calls of 32 functions have no difference, and the order of events differs in 38 places,
  whose causes were read. 61 units are not compared, 45 not entered (`results/compare/alp-4.tsv`, `plan/ALP.md`). Of `alp-8` with its 2,227 units an eighth is compared over the first stretch, **with 6,781 differences**: each is put to a cause, none to wrong code so far, and not every cause is proven (`results/compare/alp-8.tsv`, `plan/ALP.md`).
- The minimal kernel compiled by Arbace's own compiler, no Rust in it, against gcc's: 345,577 calls judged, **4 differences**. All four are one store, explained and not put down to wrong code: its place on the stack depends on the
  size of a function's frame there (`results/compare/native-7.tsv`, `plan/COMPARE.md`).

A comparison can miss a fault. Of eight faults planted in one kernel the boot shows two. Of the six others the comparison finds one, and of the five that then remain the test of point 3 finds three (`results/faults.tsv`). The eight were
picked, not drawn, so this is no rate. A fault in `mount`'s way to make a file system read-only was found by nothing, because no boot goes there; `init/reach-remount.c` was written for it, and its boot finds it.

**3. Function by function, on drawn inputs, C and Rust agree but in six functions, whose causes are known.** `bin/run-kh` generates a test for each function whose arguments it
can make, and calls gcc's object and the Rust with the same inputs (`plan/KHARNESS.md`, `results/kh/units.tsv`). Faults planted in the
Rust are its controls. This reaches functions that no boot enters. The six differ by what the test itself sets up, such as an address on each side's own stack; none is put down to the translation (`plan/KHARNESS.md`, "What differs, by name").
In 294 functions nothing could be judged, because the C ended on no drawn input.
Alpine's kernel `alp-11` is judged the same way, in 32,103 functions that none of its own six boots enters: 15,886 are held (1,502 of them entered by a program too), 318 are held only on memory lent wherever
the call reached, 10,202 are entered by a program alone and 4,101 by a start of an older kernel, all of these with the same object code there and here, 951 are c2r's own runtime, and 645 have none of these, each with its reason (`plan/KHARNESS.md`,
"Every function of Alpine's kernel, and its end"). 8,014 of the verdicts "held" (those on lent memory with them) were reached in an older kernel in which the function's object code is the same. No difference was put down to the translation.

**The variables** of `alp-11h` and `m2n` are compared too, each named one of gcc's objects with the Rust's of the same name: size, first bytes, pointers (`bin/lib/data.py`, `plan/data.tsv`; `plan/LADDER.md`, "The variables"). None has another value but two on arm64, random numbers that each compile draws anew.
Where LLVM took a variable apart or put it into the code, 190 and 153 times, it is compared in the object made without LLVM's passes. What has no name in either object isn't compared.

**4. Alpine's own kernel configuration, but for the option named above, boots in C**, runs Alpine's busybox and OpenRC, and halts; five more boots drive it with
programs of ours (`plan/ALP.md`, `plan/PROGRAMS.md`).
**With all its 2,229 units in Rust**, `alp-11`, the same six boots pass too, and those units have no part in C: no function, no variable, no `asm` statement. The boots enter 17,419 of the 49,615 Rust functions that have a symbol; 390 of the 2,176 units with such a function are entered by none of the six (`plan/ALP.md`, "alp-11"). With programs of ours beside them 19,504 of 49,544 were entered, a count of which no table is here. `alp-12`, the same files printed anew over one crate for their headers, passes the six boots too, and they enter 17,285 of its 49,311 functions (`plan/ALP.md`, "alp-12"). `alp-10`, before `alp-11`, still had 31 variables and 16 `asm` statements in C.
An older kernel, `alp-8` with 2,227 units, ran on QEMU's machines too (`plan/Q35.md`): with them and programs of ours 21,822 of its functions are entered, and 264 units stay unentered.

## What is not proven, in full

- **Alpine's kernel is not all Rust**: in `alp-12` nothing of vmlinux's 2,229 C units is C, but its 55 assembler files are assembler, and the setup code, the unpacker with EFI's stub, the real-mode trampoline and the vDSO are C by gcc and assembler. Its Rust isn't hardened as the C is; `alp-12h`, the same texts compiled with the C's stack protector and cleared registers, passes the same boots (`plan/HARDENING.md`). Of its modules, 25 are in Rust, all 123 units of them, with nothing of gcc's in them; each module's `.mod.c`, which modpost writes, is C (`plan/MODULES-ALP.md`); the hundreds of others aren't translated. **No kernel here is all Rust**: the minimal one has every C unit whole and still its assembler files, its 16-bit startup, its unpacker and its vDSO (`plan/LADDER.md`, "b-one, all 541 whole").
- **A passed boot says nothing of a function it does not enter.** Many translated functions are entered by none; for some of them there is the
  test of point 3, for some nothing. `plan/STATUS.md` has a column for each.
- **More than one processor: a few starts.** `alp-10` with two and with four processors says what C says, with one program made to race (`plan/SMP.md`); on QEMU's machines `alp-6` and `alp-8` ran with two (`plan/Q35.md`), and on arm64 some boots have two. All other judged boots have one. No start proves that a race can't happen, and nothing is said of memory order.
- **Control instructions** (`invlpg`, `invpcid`, writes to CR0, CR3 and CR4, `lgdt`, `lidt`, `xsetbv`), **the interrupt flag and the order of the stores are compared in three kernels only**, `c-one`, `b4-773` and `m2n`, over one boot of each, with one processor that keeps every store in order. Most functions that hold such an instruction are never entered there. Alpine's own x86-64 configuration has not been compared so (`plan/COMPARE.md`).
- **Four differences are the translation's, and one stand is not explained** (`plan/DEEP.md`; `plan/ALP.md`, "alp-12"). `alp-12` keeps one record of a debug message that gcc drops. In six functions perf's record names another address as the trace point's caller. At the very end of a program's memory ours is stricter. Four bytes of one trace point's record are 0 in C and a clock's value in `alp-8`, `alp-9` and `alp-10`. And one start of `alp-8` with two processors stood still in the part `hotplug`; it did not come again in 116 more starts of that kernel.
- **Where C reaches outside an array and goes on, our kernel ends the task**, for Rust checks each index. Some such places are known. By our reading each takes broken or very unusual input, so an ordinary machine reaches none of them, and no boot of ours has met one (`plan/KHARNESS.md`).
- **Hardened in three kernels only.** The Rust objects lack some protections that Alpine's gcc options give to C (`plan/ROAD.md`, "Hardening in Rust"); `alp-11h` and `alp-12h` alone have the stack protector and the cleared registers on x86-64, `m2h` alone these and signed return addresses on arm64 (`plan/HARDENING.md`). The early randomness is weaker, as said above.
- **Point 3 is partly older than the translator.** Where a unit has been translated again since, its row in `plan/STATUS.md` says "of another print", or "judged on the previous kernel" where the kernel with every C file in Rust was made anew since.
- **More stack.** In the minimal kernel two of our functions take over 1,024 bytes of stack, one of them, `do_sys_poll`, 2,224 where C takes 1,000; no C function there takes over 1,024 (`plan/STACK.md`).
- **No hardware but the monitor's:** a serial line, a virtio disk, a keyboard and a mouse, a clock, ACPI's tables. No PCI, no network card. QEMU's machines, which have both, are emulated too (`plan/Q35.md`).
- **The kernel's tarball is pinned by its SHA-256** (`pin/linux.edn`); its signature is not checked.
- **arm64** boots with Rust in an emulator only: no real arm64 processor has run it. The whole kernel, `m2n`, is judged by ten boots; its wider sessions are told without their transcripts, which of its functions run is not counted, and it has none of the protections that C's build has (`plan/ARM64.md`). `m2h`, the same units with them, is judged by ten boots too, after three rules of the judge were widened for it, and by a short session; the whole round was its first link's, which differs in one unit. It isn't as C's in everything: x16 and x17 aren't cleared, on purpose; `__request_module` leaves x7, and its entry has no guard; the 38 modules in Rust that it loads aren't hardened. Two judges that share no code read the whole of it and say the same (`plan/HARDENING.md`); the second isn't in this repository, only its counts (`ref/arm64/second-judge.tsv`). It read 47,139 functions, and left unjudged 19,565 words that belong to no named function (entry code, alternatives) and 394 that it can't decode. `bin/arm64-kernel` links such a kernel and `bin/arm64-round` boots it, from objects and programs that aren't all here. `m2n` was compared with C call by call over one boot with a small program, by the stricter judge (`results/compare/m2n-strict.tsv`): 3,741 differences in 2,934,117 calls, put to causes by their kind. An earlier one with 2,087 units was compared so by the older judge, reported only: one wrong behaviour, in which driver `earlycon=pl011` takes. So was one in which Arbace's own back end made the code of 94 units, over one boot with a small program and part of a second with a larger one: none there, and four of the 94 have no compared call.
- **A debugger can read a wrong number.** At least 48 static variables of the kernel for arm64 are one byte in Rust where C has four or eight; the kernel's own code allows for it, a tool that goes by C's sizes doesn't (`plan/ARM64.md`, "A variable that a debugger reads wrongly").
- **Arbace's own tools** have rebuilt the minimal kernel's image byte for byte around gcc's compiler; `bin/demo check` does not hold that yet (`plan/TOOLS.md`).

## The references: the C kernels that the others are compared with

Two boots of each C kernel, compared by `bin/judge-boot`. "In classes": lines that differ or may differ, each of a recorded kind and with its number checked against
its own source. "Controls": cases that the judge must refuse, or accept, and did.

<!-- numbers:references -->
| reference | what it adds | C units | lines | byte for byte | in classes | controls |
|---|---|---|---|---|---|---|
| `k0` | the minimal kernel, no program | 541 | 129 | 122 | 7 | 22 of 22 |
| `b2` | a first program | 600 | 189 | 174 | 15 | 18 of 18 |
| `b3` | the rest of a small kernel | 703 | 244 | 230 | 14 | 22 of 22 |
| `b4` | a disk | 773 | 130 | 124 | 6 | 9 of 9 |
| `b4c` | sockets, no card | 1,005 | 189 | 183 | 6 | 12 of 12 |
| `alp` | Alpine's whole configuration, OpenRC to the halt | 2,229 | 288 | 281 | 7 | 23 of 23 |
<!-- /numbers -->

"C units" counts the position-independent ones too (two of the minimal kernel's 541). `alp` was not yet built a second time at another path, so nothing is said of that build's reproducibility. It is Alpine's configuration with one option turned off, the compiler plugin `latent_entropy`; so its randomness early in the startup is weaker than in the kernel Alpine ships (`plan/ALP.md`, ALP-D2).

## The kernels with units in Rust

A kernel stands here only if every boot recorded of it passes the judge when the table is written. The rest of each kernel is gcc's C.
"rustc's, gcc's": the units' functions found in the image, by the compiler their bytes came from; gcc's are those that hold inline assembler, or that the translator refuses.

<!-- numbers:kernels -->
| kernel | reference | units in Rust | of the reference's | functions of rustc's, of gcc's beside them | boots passed | record |
|---|---|---|---|---|---|---|
| `b-one` | k0 | 541 | 541 | 13,134, 0 | 2 | `results/k4/build-b-one.edn` |
| `c-one` | k0 | 541 | 541 | 12,806, 0 | 2 | `results/k4/build-c-one.edn` |
| `b-all` | k0 | 382 | 541 | 7,732, 33 | 2 | `results/k4/build-b-all.edn` |
| `base-180` | k0 | 180 | 541 | 3,921, 33 | 2 | `results/k4/build-base-180.edn` |
| `b-2` | k0 | 141 | 541 | 3,935, 30 | 2 | `results/k3/build-b-2.edn` |
| `b-1` | k0 | 138 | 541 | 3,129, 30 | 2 | `results/k3/build-b-1.edn` |
| `b-3` | k0 | 117 | 541 | 3,304, 30 | 2 | `results/k3/build-b-3.edn` |
| `b-4` | k0 | 73 | 541 | 2,669, 30 | 2 | `results/k3/build-b-4.edn` |
| `b-5` | k0 | 72 | 541 | 2,802, 30 | 2 | `results/k3/build-b-5.edn` |
| `base-65` | k0 | 65 | 541 | 2,192, 30 | 2 | `results/k4/build-base-65.edn` |
| `k3-lib-1` | k0 | 57 | 541 | 1,205, 10 | 2 | `results/k4/build-k3-lib-1.edn` |
| `lib-1-37` | k0 | 37 | 541 | 478, 0 | 2 | `results/k4/build-lib-1-37.edn` |
| `lib-1` | k0 | 34 | 541 | 315, 0 | 2 | `results/k4/build-lib-1.edn` |
| `a-arch` | k0 | 33 | 541 | 2,028, 33 | 2 | `results/k3/build-a-arch.edn` |
| `a-mm` | k0 | 33 | 541 | 2,162, 40 | 2 | `results/k3/build-a-mm.edn` |
| `a-sched` | k0 | 33 | 541 | 2,507, 43 | 2 | `results/k3/build-a-sched.edn` |
| `a-fs` | k0 | 28 | 541 | 1,714, 30 | 2 | `results/k3/build-a-fs.edn` |
| `r15` | k0 | 23 | 541 | 890, 10 | 2 | `results/k3/build-r15.edn` |
| `r16` | k0 | 23 | 541 | 890, 8 | 2 | `results/k3/build-r16.edn` |
| `lib-1c` | k0 | 7 | 541 | 16, 0 | 2 | `results/k4/build-lib-1c.edn` |
| `four` | k0 | 4 | 541 | 38, 1 | 2 | `results/k3/build-four.edn` |
| `four` | k0 | 4 | 541 | 38, 1 | 2 | `results/k4/build-four.edn` |
| `first3` | k0 | 3 | 541 | 12, 0 | 2 | `results/k4/build-first3.edn` |
| `lib-1a` | k0 | 3 | 541 | 6, 0 | 2 | `results/k4/build-lib-1a.edn` |
| `b4-773` | b4 | 773 | 773 | 15,908, 0 | 1 | `results/k4/build-b4-773.edn` |
| `b4-552` | b4 | 552 | 773 | 12,342, 0 | 1 | `results/k4/build-b4-552.edn` |
| `b4-368` | b4 | 368 | 773 | 8,268, 0 | 1 | `results/k4/build-b4-368.edn` |
| `b4-323` | b4 | 323 | 773 | 6,049, 0 | 1 | `results/k4/build-b4-323.edn` |
| `b4-181` | b4 | 181 | 773 | 2,535, 0 | 1 | `results/k4/build-b4-181.edn` |
| `b4-21` | b4 | 21 | 773 | 1,063, 0 | 1 | `results/k4/build-b4-21.edn` |
| `b4-three` | b4 | 19 | 773 | 842, 6 | 1 | `results/k4/build-b4-three.edn` |
| `alp-10` | alp | 2229 | 2229 | 52,151, 16 | 1 | `results/k4/build-alp-10.edn` |
| `alp-11` | alp | 2229 | 2229 | 52,151, 0 | 1 | `results/k4/build-alp-11.edn` |
| `alp-11h` | alp | 2229 | 2229 | 52,151, 0 | 1 | `results/k4/build-alp-11h.edn` |
| `alp-12` | alp | 2229 | 2229 | 51,847, 0 | 1 | `results/k4/build-alp-12.edn` |
| `alp-12h` | alp | 2229 | 2229 | 51,873, 0 | 1 | `results/k4/build-alp-12h.edn` |
| `alp-9` | alp | 2229 | 2229 | 52,135, 32 | 1 | `results/k4/build-alp-9.edn` |
| `alp-9b` | alp | 2229 | 2229 | 52,136, 32 | 1 | `results/k4/build-alp-9b.edn` |
| `alp-8` | alp | 2227 | 2229 | 52,648, 42 | 1 | `results/k4/build-alp-8.edn` |
| `alp-7` | alp | 1334 | 2229 | 28,221, 11 | 1 | `results/k4/build-alp-7.edn` |
| `alp-6` | alp | 1138 | 2229 | 22,840, 9 | 1 | `results/k4/build-alp-6.edn` |
| `alp-5` | alp | 621 | 2229 | 13,415, 103 | 1 | `results/k4/build-alp-5.edn` |
| `alp-4` | alp | 124 | 2229 | 4,514, 110 | 1 | `results/k4/build-alp-4.edn` |
| `alp-3` | alp | 120 | 2229 | 3,801, 108 | 1 | `results/k4/build-alp-3.edn` |
| `alp-2` | alp | 110 | 2229 | 3,673, 49 | 1 | `results/k4/build-alp-2.edn` |
| `alp-1` | alp | 10 | 2229 | 80, 0 | 1 | `results/k4/build-alp-1.edn` |
| `alp-two` | alp | 2 | 2229 | 364, 29 | 1 | `results/k4/build-alp-two.edn` |
| `alp-rcu-tree` | alp | 1 | 2229 | 162, 0 | 1 | `results/k4/build-alp-rcu-tree.edn` |
| `alp-sched-core` | alp | 1 | 2229 | 536, 1 | 1 | `results/k4/build-alp-sched-core.edn` |
| `alp-slub` | alp | 1 | 2229 | 206, 2 | 1 | `results/k4/build-alp-slub.edn` |
| `b4-native-1` | b4 | 0; 772 by Arbace's own back end | 773 | 25,700 of ours | 1 | `results/k3/build-b4-native-1.edn` |
| `b4-own` | b4 | 0; 773 by Arbace's own back end | 773 | 40,946 of ours | 1 | `results/k3/build-b4-own.edn` |
| `native-1` | k0 | 0; 5 by Arbace's own back end | 541 | 64 of ours | 2 | `results/k3/build-native-1.edn` |
| `native-2` | k0 | 0; 13 by Arbace's own back end | 541 | 306 of ours | 2 | `results/k3/build-native-2.edn` |
| `native-3` | k0 | 0; 13 by Arbace's own back end | 541 | 306 of ours | 2 | `results/k3/build-native-3.edn` |
| `native-4` | k0 | 0; 482 by Arbace's own back end | 541 | 29,871 of ours | 2 | `results/k3/build-native-4.edn` |
| `native-5` | k0 | 0; 540 by Arbace's own back end | 541 | 41,019 of ours | 2 | `results/k3/build-native-5.edn` |
| `native-6` | k0 | 0; 540 by Arbace's own back end | 541 | 40,101 of ours | 2 | `results/k3/build-native-6.edn` |
| `native-7` | k0 | 0; 540 by Arbace's own back end | 541 | 17,517 of ours | 2 | `results/k3/build-native-7.edn` |
<!-- /numbers -->

A kernel with a planted fault in one Rust unit is refused by the judge (`results/k3/mutant-string.txt`), and so is one with a fault in our own machine code
(`results/k3/native-sort-mutant.txt`).

## The units

- A name that begins with `@out/` is a C file that the kernel's build writes itself. A unit with 0 functions holds data alone.
- **entered**: of the unit's Rust functions that the count can name, those that the kernel's first recorded boot ran at least once. `-`: not counted.
- **call by call**: `bin/compare`'s word on this very Rust, over one boot (`plan/COMPARE.md`). "Same" says nothing of control instructions and of the interrupt flag, which the older judge doesn't see and the stricter one compares for a kernel as a whole, not for a unit. "not entered" is no verdict: the boot ran none of the functions that can be compared.
- **on drawn inputs**: `bin/run-kh`'s count for C against Rust without a boot (`plan/KHARNESS.md`). "of another print", "judged on the previous kernel" (the widest one was made anew): the unit was translated again since, and the count is of
  the other text. Then follows, where there is one, the count for this text (`results/compare/r15.held.tsv`).

<!-- numbers:units -->
| C unit | kernels with it in Rust | functions of rustc's, of gcc's | entered | call by call | on drawn inputs |
|---|---|---|---|---|---|
| `@out/arch/x86/entry/vdso/vdso32/vdso32-image.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 1 of 1 | - | - |
| `@out/arch/x86/entry/vdso/vdso64/vdso64-image.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 1, 0 | 1 of 1 | no Rust seen, 1 call | 1 of 1 held |
| `@out/arch/x86/kernel/cpu/capflags.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1`, `alp-4`, `alp-3`, `alp-2` | 0, 0 | - | no function | - |
| `@out/crypto/asymmetric_keys/pkcs7.asn1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `@out/crypto/asymmetric_keys/x509.asn1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `@out/crypto/asymmetric_keys/x509_akid.asn1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `@out/crypto/rsaprivkey.asn1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `@out/crypto/rsapubkey.asn1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `@out/drivers/tty/vt/consolemap_deftbl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `@out/drivers/tty/vt/defkeymap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `@out/fs/unicode/utf8data.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `arch/x86/boot/startup/gdt_idt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 2, 0 | - | same, 1 call | 2 of 2 held |
| `arch/x86/boot/startup/map_kernel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 2, 0 | - | not compared | 3 of 3 held; of this one 1 of 1 with a signature |
| `arch/x86/boot/startup/sev-startup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b` | 19, 4 | - | - | - |
| `arch/x86/boot/startup/sme.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | - | - | - |
| `arch/x86/coco/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 4 of 8 | - | - |
| `arch/x86/coco/sev/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 41, 3 | 6 of 41 | - | - |
| `arch/x86/coco/sev/noinstr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 1 | 0 of 5 | - | - |
| `arch/x86/coco/sev/svsm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `arch/x86/coco/sev/vc-handle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 21, 3 | 0 of 21 | - | - |
| `arch/x86/coco/tdx/debug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | not entered | - |
| `arch/x86/coco/tdx/tdx-shared.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `arch/x86/coco/tdx/tdx.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 27, 0 | 1 of 27 | - | - |
| `arch/x86/entry/common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `alp-4`, `alp-3`, `alp-2` | 1, 0 | 0 of 1 | not entered | - |
| `arch/x86/entry/entry_fred.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 11, 0 | 2 of 11 | - | - |
| `arch/x86/entry/syscall_32.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `arch/x86/entry/syscall_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2`, `b4-21`, `b4-three` | 4, 0 | 4 of 4 | same, 133 calls | 4 of 4 held, judged on the previous kernel |
| `arch/x86/entry/vdso/extable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `arch/x86/entry/vdso/vdso32-setup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | not compared | - |
| `arch/x86/entry/vdso/vma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 10, 0 | 4 of 10 | not compared | 12 of 12 held, judged on the previous kernel |
| `arch/x86/entry/vsyscall/vsyscall_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 19, 0 | 3 of 18 | same, 82 calls | - |
| `arch/x86/events/amd/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one` | 51, 0 | 13 of 46 | same, 23 calls | 58 of 58 held, judged on the previous kernel |
| `arch/x86/events/amd/ibs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-2` | 36, 0 | 2 of 36 | same, 1 call | 69 of 70 held, judged on the previous kernel |
| `arch/x86/events/amd/lbr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 9, 0 | 1 of 9 | same, 1 call | 16 of 16 held, judged on the previous kernel |
| `arch/x86/events/amd/uncore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 45, 0 | 1 of 45 | not compared | - |
| `arch/x86/events/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 105, 0 | 21 of 77 | same, 18 calls | 106 of 106 held, judged on the previous kernel |
| `arch/x86/events/intel/bts.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 16, 0 | 1 of 16 | same, 1 call | 17 of 22 held, judged on the previous kernel |
| `arch/x86/events/intel/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 143, 0 | 3 of 138 | same, 1 call | 213 of 213 held, judged on the previous kernel |
| `arch/x86/events/intel/ds.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 57, 0 | 2 of 57 | not entered | 95 of 102 held, judged on the previous kernel |
| `arch/x86/events/intel/knc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 13, 0 | 0 of 13 | not entered | 14 of 14 held, judged on the previous kernel |
| `arch/x86/events/intel/lbr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one` | 39, 0 | 2 of 39 | not entered | 66 of 67 held, judged on the previous kernel |
| `arch/x86/events/intel/p4.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 14, 0 | 0 of 14 | not entered | 24 of 24 held, judged on the previous kernel |
| `arch/x86/events/intel/p6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `alp-4`, `alp-3`, `alp-2`, `b-4` | 13, 0 | 0 of 13 | not entered | 13 of 13 held, judged on the previous kernel |
| `arch/x86/events/intel/pt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 43, 0 | 1 of 43 | same, 1 call | 69 of 69 held, judged on the previous kernel |
| `arch/x86/events/intel/uncore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 56, 0 | 1 of 56 | - | - |
| `arch/x86/events/intel/uncore_discovery.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 31, 0 | 0 of 31 | - | - |
| `arch/x86/events/intel/uncore_nhmex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 50, 0 | 0 of 50 | - | - |
| `arch/x86/events/intel/uncore_snb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 66, 0 | 0 of 66 | - | - |
| `arch/x86/events/intel/uncore_snbep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 223, 0 | 0 of 223 | - | - |
| `arch/x86/events/msr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-5` | 13, 0 | 6 of 13 | same, 8 calls | 14 of 14 held, judged on the previous kernel |
| `arch/x86/events/probe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 2 of 2 | not compared | 2 of 2 held, judged on the previous kernel |
| `arch/x86/events/utils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one` | 5, 0 | 0 of 5 | not entered | 5 of 5 held, judged on the previous kernel |
| `arch/x86/events/zhaoxin/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 15, 0 | 0 of 15 | not entered | 19 of 20 held, judged on the previous kernel |
| `arch/x86/hyperv/hv_apic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 0 of 16 | - | - |
| `arch/x86/hyperv/hv_init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 22, 0 | 1 of 21 | - | - |
| `arch/x86/hyperv/hv_spinlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `arch/x86/hyperv/irqdomain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 12, 0 | 0 of 12 | - | - |
| `arch/x86/hyperv/ivm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 23, 5 | 1 of 23 | - | - |
| `arch/x86/hyperv/mmu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 42, 0 | 0 of 37 | not entered | - |
| `arch/x86/hyperv/nested.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 3, 0 | 0 of 3 | not entered | - |
| `arch/x86/ia32/audit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `arch/x86/kernel/acpi/apei.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `arch/x86/kernel/acpi/boot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 62, 0 | 8 of 62 | - | - |
| `arch/x86/kernel/acpi/cppc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 8, 0 | 0 of 8 | - | - |
| `arch/x86/kernel/acpi/cstate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `arch/x86/kernel/acpi/madt_wakeup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 0 of 11 | - | - |
| `arch/x86/kernel/acpi/sleep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | not entered | - |
| `arch/x86/kernel/alternative.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 42, 0 | 26 of 42 | same, 2,882 calls | 48 of 48 held, judged on the previous kernel |
| `arch/x86/kernel/amd_nb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 6 of 13 | - | - |
| `arch/x86/kernel/amd_node.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 2 of 16 | - | - |
| `arch/x86/kernel/apic/apic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `a-arch` | 78, 0 | 22 of 78 | same, 265 calls | 92 of 92 held, judged on the previous kernel |
| `arch/x86/kernel/apic/apic_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 0 of 4 | not entered | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/apic/apic_flat_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 6, 0 | 5 of 6 | same, 101 calls | 3 of 3 held, judged on the previous kernel |
| `arch/x86/kernel/apic/apic_noop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 13, 0 | 0 of 13 | not entered | 13 of 13 held, judged on the previous kernel |
| `arch/x86/kernel/apic/hw_nmi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 5, 0 | 2 of 5 | same, 3 calls | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/apic/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 19, 0 | 3 of 4 | same, 2 calls | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/apic/io_apic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 79, 0 | 7 of 79 | same, 9 calls | 106 of 115 held, judged on the previous kernel |
| `arch/x86/kernel/apic/ipi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 19, 0 | 4 of 19 | not compared | 12 of 12 held, judged on the previous kernel |
| `arch/x86/kernel/apic/msi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 2 of 13 | - | - |
| `arch/x86/kernel/apic/probe_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 2, 0 | 1 of 2 | same, 1 call | 2 of 2 held, judged on the previous kernel |
| `arch/x86/kernel/apic/vector.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 46, 0 | 5 of 46 | same, 5 calls | 48 of 48 held, judged on the previous kernel |
| `arch/x86/kernel/apic/x2apic_cluster.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 15, 0 | 1 of 15 | same, 1 call | 11 of 12 held, judged on the previous kernel |
| `arch/x86/kernel/apic/x2apic_phys.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 17, 0 | 1 of 17 | same, 1 call | 14 of 14 held, judged on the previous kernel |
| `arch/x86/kernel/audit_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 1 of 3 | - | - |
| `arch/x86/kernel/bootflag.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 3, 0 | 1 of 3 | same, 1 call | 4 of 4 held |
| `arch/x86/kernel/callthunks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 4 of 8 | - | - |
| `arch/x86/kernel/cet.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `arch/x86/kernel/cpu/amd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one` | 16, 0 | 6 of 16 | same, 7 calls | 36 of 36 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/amd_cache_disable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 2 of 10 | - | - |
| `arch/x86/kernel/cpu/aperfmperf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 19, 0 | 4 of 19 | same, 75 calls | 7 of 7 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/bugs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `base-180`, `b-1` | 110, 0 | 53 of 110 | same, 4 calls | 105 of 105 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/bus_lock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 6 of 16 | - | - |
| `arch/x86/kernel/cpu/cacheinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 20, 0 | 9 of 20 | same, 5 calls | 34 of 34 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/centaur.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 3 of 3 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `base-180`, `a-arch` | 49, 0 | 27 of 49 | same, 477 calls | 67 of 71 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/cpuid-deps.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 4 of 4 | same, 7 calls | 6 of 6 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/cpuid_0x2_table.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `arch/x86/kernel/cpu/cpuid_parser.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 2 of 4 | same, 2 calls | 12 of 12 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/debugfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | - | - |
| `arch/x86/kernel/cpu/feat_ctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 3 of 3 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/hygon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 4, 0 | 0 of 4 | not entered | 6 of 6 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/hypervisor.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 2 of 3 | same, 1 call | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/intel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 7, 0 | 1 of 7 | same, 2 calls | 17 of 17 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/intel_epb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `arch/x86/kernel/cpu/match.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 1 of 2 | same, 19 calls | 2 of 2 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/mce/amd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 29, 0 | 2 of 29 | same, 1 call | - |
| `arch/x86/kernel/cpu/mce/apei.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `arch/x86/kernel/cpu/mce/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 86, 0 | 17 of 85 | - | - |
| `arch/x86/kernel/cpu/mce/genpool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 2 of 5 | - | - |
| `arch/x86/kernel/cpu/mce/intel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 2 of 17 | - | - |
| `arch/x86/kernel/cpu/mce/severity.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `arch/x86/kernel/cpu/mce/threshold.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 1 of 12 | - | - |
| `arch/x86/kernel/cpu/microcode/amd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-5` | 22, 0 | 1 of 22 | same, 1 call | 44 of 44 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/microcode/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 12, 0 | 4 of 12 | same, 3 calls | 15 of 15 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/microcode/intel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-4` | 18, 0 | 1 of 18 | same, 1 call | 40 of 42 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/mshyperv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-4` | 38, 0 | 1 of 37 | same, 1 call | 7 of 9 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/mtrr/cleanup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 21, 0 | 2 of 21 | - | - |
| `arch/x86/kernel/cpu/mtrr/generic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 5 of 28 | - | - |
| `arch/x86/kernel/cpu/mtrr/if.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `arch/x86/kernel/cpu/mtrr/mtrr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 2 of 13 | - | - |
| `arch/x86/kernel/cpu/perfctr-watchdog.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 4, 0 | 4 of 4 | not entered | 6 of 6 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/powerflags.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `arch/x86/kernel/cpu/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 4, 0 | 4 of 4 | not entered | - |
| `arch/x86/kernel/cpu/rdrand.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 1 of 1 | same, 1 call | 1 of 1 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/scattered.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 1, 0 | 1 of 1 | same, 2 calls | 1 of 1 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/topology.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 15, 0 | 6 of 15 | same, 6 calls | 18 of 18 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/topology_amd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 2 of 2 | same, 2 calls | 9 of 9 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/topology_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 7, 0 | 4 of 7 | same, 2 calls | 10 of 10 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/topology_ext.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 2, 0 | 2 of 2 | not entered | 3 of 3 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/tsx.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 1 of 3 | same, 1 call | 8 of 8 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/umwait.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-4` | 9, 0 | 1 of 9 | same, 1 call | 12 of 12 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/vmware.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 25, 0 | 2 of 25 | same, 3 calls | 23 of 23 held, judged on the previous kernel |
| `arch/x86/kernel/cpu/zhaoxin.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 3 of 3 held, judged on the previous kernel |
| `arch/x86/kernel/crash.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 0 of 12 | - | - |
| `arch/x86/kernel/crash_dump_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `arch/x86/kernel/dumpstack.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 19, 0 | 1 of 19 | not entered | 18 of 18 held, judged on the previous kernel |
| `arch/x86/kernel/dumpstack_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 3, 0 | 2 of 3 | not entered | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/e820.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 37, 0 | 25 of 37 | same, 7,736 calls | 43 of 43 held, judged on the previous kernel; of this one 26 of 26 with a signature |
| `arch/x86/kernel/early-quirks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 30, 0 | 3 of 30 | - | - |
| `arch/x86/kernel/ebda.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 1, 0 | 1 of 1 | same, 1 call | 1 of 1 held, judged on the previous kernel |
| `arch/x86/kernel/espfix_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 2, 0 | 2 of 2 | same, 2 calls | - |
| `arch/x86/kernel/fpu/bugs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `arch/x86/kernel/fpu/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 56, 0 | 16 of 49 | same, 433 calls | 22 of 26 held, judged on the previous kernel |
| `arch/x86/kernel/fpu/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 4 of 4 | not compared | 8 of 8 held, judged on the previous kernel |
| `arch/x86/kernel/fpu/regset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3` | 12, 0 | 0 of 12 | not entered | 8 of 8 held, judged on the previous kernel |
| `arch/x86/kernel/fpu/signal.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3` | 4, 0 | 4 of 4 | same, 1 call | 8 of 13 held, judged on the previous kernel |
| `arch/x86/kernel/fpu/xstate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4` | 43, 0 | 17 of 43 | same, 5 calls | 48 of 52 held, judged on the previous kernel |
| `arch/x86/kernel/fred.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `arch/x86/kernel/ftrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | no function | - |
| `arch/x86/kernel/head64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 9, 0 | 9 of 9 | same, 10 calls | 8 of 10 held, judged on the previous kernel; of this one 4 of 6 with a signature |
| `arch/x86/kernel/hpet.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 37, 0 | 3 of 37 | same, 3 calls | 35 of 35 held, judged on the previous kernel |
| `arch/x86/kernel/hw_breakpoint.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 12, 0 | 2 of 12 | same, 105 calls | 16 of 17 held, judged on the previous kernel |
| `arch/x86/kernel/i8237.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | - | - |
| `arch/x86/kernel/i8253.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 1, 0 | 1 of 1 | same, 1 call | 2 of 2 held, judged on the previous kernel |
| `arch/x86/kernel/i8259.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 21, 0 | 7 of 21 | same, 184 calls | 24 of 24 held, judged on the previous kernel |
| `arch/x86/kernel/idt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-5` | 11, 0 | 10 of 11 | same, 7 calls | 11 of 11 held, judged on the previous kernel |
| `arch/x86/kernel/io_delay.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 1 of 4 | same, 1 call | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/ioport.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 8, 0 | 0 of 8 | not entered | 7 of 7 held, judged on the previous kernel |
| `arch/x86/kernel/irq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 180, 0 | 4 of 146 | not compared | 10 of 10 held, judged on the previous kernel |
| `arch/x86/kernel/irq_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 1, 0 | 1 of 1 | same, 1 call | 2 of 2 held |
| `arch/x86/kernel/irq_work.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 4, 0 | 3 of 4 | same, 54 calls | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/irqinit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 3, 0 | 3 of 3 | differs in `alp-8`, 3 calls | 3 of 3 held, judged on the previous kernel |
| `arch/x86/kernel/itmt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `arch/x86/kernel/jump_label.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 5 of 6 | - | - |
| `arch/x86/kernel/kdebugfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 1, 0 | 1 of 1 | no Rust seen, 1 call | 1 of 1 held, judged on the previous kernel |
| `arch/x86/kernel/kprobes/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 27, 0 | 3 of 27 | - | - |
| `arch/x86/kernel/kprobes/opt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 0 of 10 | - | - |
| `arch/x86/kernel/ksysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 9, 0 | 2 of 9 | same, 1 call | - |
| `arch/x86/kernel/kvm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-5` | 53, 0 | 23 of 53 | same, 250 calls | 44 of 44 held, judged on the previous kernel |
| `arch/x86/kernel/kvmclock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 21, 0 | 12 of 21 | differs in `alp-8`, 517 calls | 21 of 21 held, judged on the previous kernel |
| `arch/x86/kernel/ldt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 18, 0 | 5 of 18 | same, 452 calls | - |
| `arch/x86/kernel/machine_kexec_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | - | - |
| `arch/x86/kernel/mmconf-fam10h_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `arch/x86/kernel/module.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 2 of 3 | - | - |
| `arch/x86/kernel/mpparse.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-5` | 29, 0 | 7 of 29 | same, 5 calls | 30 of 31 held, judged on the previous kernel |
| `arch/x86/kernel/nmi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 25, 0 | 5 of 24 | not compared | 13 of 13 held, judged on the previous kernel |
| `arch/x86/kernel/paravirt-spinlocks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 16, 0 | 2 of 14 | differs in `alp-8`, 2 calls | - |
| `arch/x86/kernel/paravirt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-4` | 41, 0 | 31 of 41 | same, 65 calls | 1 of 1 held, judged on the previous kernel |
| `arch/x86/kernel/pci-dma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 7, 0 | 2 of 7 | same, 2 calls | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/perf_regs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 4, 0 | 0 of 4 | not entered | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/platform-quirks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 2, 0 | 1 of 2 | same, 1 call | 2 of 2 held, judged on the previous kernel |
| `arch/x86/kernel/probe_roms.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-4` | 7, 0 | 2 of 7 | same, 1 call | 9 of 9 held, judged on the previous kernel |
| `arch/x86/kernel/process.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 39, 0 | 16 of 36 | same, 775 calls | 43 of 44 held, judged on the previous kernel |
| `arch/x86/kernel/process_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2`, `b4-21`, `b4-three` | 18, 0 | 7 of 18 | same, 760 calls | 24 of 24 held, judged on the previous kernel |
| `arch/x86/kernel/ptrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-4` | 24, 0 | 1 of 24 | same, 1 call | 28 of 29 held, judged on the previous kernel |
| `arch/x86/kernel/pvclock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `alp-4`, `alp-3`, `b-3`, `alp-2` | 10, 0 | 7 of 10 | differs in `alp-8`, 522 calls | 10 of 10 held, judged on the previous kernel |
| `arch/x86/kernel/quirks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-4` | 15, 0 | 1 of 15 | same, 1 call | 17 of 17 held, judged on the previous kernel |
| `arch/x86/kernel/reboot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-5` | 23, 0 | 1 of 23 | same, 2 calls | 23 of 23 held, judged on the previous kernel |
| `arch/x86/kernel/resource.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 3 of 3 held |
| `arch/x86/kernel/rethook.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 4, 0 | 0 of 4 | - | - |
| `arch/x86/kernel/rtc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 7, 0 | 4 of 7 | same, 2 calls | 7 of 7 held, judged on the previous kernel |
| `arch/x86/kernel/setup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 22, 0 | 19 of 22 | same, 5 calls | 24 of 24 held, judged on the previous kernel |
| `arch/x86/kernel/setup_percpu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 4, 0 | 2 of 4 | - | - |
| `arch/x86/kernel/signal.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 7, 0 | 4 of 7 | same, 1 call | 14 of 14 held, judged on the previous kernel |
| `arch/x86/kernel/signal_32.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 0 of 5 | - | - |
| `arch/x86/kernel/signal_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 5, 0 | 3 of 3 | not entered | 6 of 6 held, judged on the previous kernel |
| `arch/x86/kernel/smp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | - | - |
| `arch/x86/kernel/smpboot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 40, 0 | 16 of 40 | - | - |
| `arch/x86/kernel/stacktrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 5, 0 | 2 of 5 | not entered | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/static_call.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 5, 0 | 3 of 5 | same, 2,270 calls | 5 of 5 held, judged on the previous kernel |
| `arch/x86/kernel/step.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 6, 0 | 1 of 6 | same, 123 calls | 8 of 8 held, judged on the previous kernel |
| `arch/x86/kernel/sys_ia32.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 25, 0 | 0 of 25 | not entered | - |
| `arch/x86/kernel/sys_x86_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 5, 0 | 2 of 5 | same, 6 calls | 10 of 10 held, judged on the previous kernel |
| `arch/x86/kernel/time.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 7, 0 | 7 of 7 | same, 9 calls | 7 of 7 held, judged on the previous kernel |
| `arch/x86/kernel/tls.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | - | - |
| `arch/x86/kernel/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | no function | - |
| `arch/x86/kernel/trace_clock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 0 of 1 | no Rust seen | 1 of 1 held |
| `arch/x86/kernel/traps.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 39, 0 | 3 of 38 | same, 18 calls | 36 of 36 held, judged on the previous kernel |
| `arch/x86/kernel/tsc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 43, 0 | 15 of 42 | same, 1,739 calls | 49 of 49 held, judged on the previous kernel |
| `arch/x86/kernel/tsc_msr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `arch/x86/kernel/tsc_sync.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 10, 0 | 3 of 10 | same, 66 calls | 6 of 6 held, judged on the previous kernel |
| `arch/x86/kernel/umip.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 3, 0 | 0 of 3 | not entered | - |
| `arch/x86/kernel/unwind_guess.c` | `b-one`, `c-one`, `b-all`, `b-2` | 4, 0 | 0 of 4 | not entered | 4 of 4 held, judged on the previous kernel |
| `arch/x86/kernel/unwind_orc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 12, 0 | 8 of 12 | same, 1 call | - |
| `arch/x86/kernel/uprobes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 32, 0 | 1 of 28 | - | - |
| `arch/x86/kernel/vmcore_info_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `arch/x86/kernel/vsmp_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 4, 0 | 2 of 4 | no Rust seen, 1 call | 5 of 5 held |
| `arch/x86/kernel/x86_init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 19, 0 | 4 of 19 | same, 7 calls | 17 of 17 held, judged on the previous kernel |
| `arch/x86/lib/cache-smp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | not entered | - |
| `arch/x86/lib/cmdline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 2 of 2 | same, 9 calls | 5 of 5 held |
| `arch/x86/lib/copy_mc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 1 of 4 | same, 1 call | 3 of 3 held, judged on the previous kernel |
| `arch/x86/lib/cpu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 5, 0 | 2 of 5 | same, 4 calls | 7 of 7 held, judged on the previous kernel |
| `arch/x86/lib/csum-partial_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 4 of 4 held, judged on the previous kernel |
| `arch/x86/lib/csum-wrappers_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 0 of 3 | not entered | 3 of 3 held, judged on the previous kernel |
| `arch/x86/lib/delay.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 13, 0 | 3 of 13 | same, 55 calls | 13 of 13 held, judged on the previous kernel |
| `arch/x86/lib/inat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 6, 0 | 4 of 6 | same, 259 calls | 6 of 6 held |
| `arch/x86/lib/insn-eval.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 20, 0 | 1 of 20 | same, 16 calls | 33 of 33 held, judged on the previous kernel |
| `arch/x86/lib/insn.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 14, 0 | 9 of 14 | differs in `alp-8`, 1,908 calls | 17 of 17 held |
| `arch/x86/lib/iomem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 1 of 3 | not entered | 9 of 9 held |
| `arch/x86/lib/kaslr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 2 of 2 | not compared | - |
| `arch/x86/lib/misc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held |
| `arch/x86/lib/msr-reg-export.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `arch/x86/lib/msr-smp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 14, 0 | 0 of 14 | - | - |
| `arch/x86/lib/msr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 21, 0 | 0 of 18 | not entered | 7 of 7 held |
| `arch/x86/lib/pc-conf-reg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `arch/x86/lib/usercopy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `arch/x86/lib/usercopy_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 3, 0 | 0 of 3 | not entered | 4 of 4 held, judged on the previous kernel |
| `arch/x86/mm/amdtopology.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 2 of 2 | - | - |
| `arch/x86/mm/cpu_entry_area.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 8, 0 | 8 of 8 | same, 7 calls | 9 of 9 held, judged on the previous kernel |
| `arch/x86/mm/extable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 5, 0 | 1 of 5 | not entered | 16 of 16 held, judged on the previous kernel |
| `arch/x86/mm/fault.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b-2` | 32, 0 | 11 of 30 | same, 70 calls | 31 of 31 held, judged on the previous kernel |
| `arch/x86/mm/hugetlbpage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 1 of 3 | - | - |
| `arch/x86/mm/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 35, 0 | 23 of 34 | same, 37 calls | 29 of 29 held, judged on the previous kernel |
| `arch/x86/mm/init_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `a-arch` | 46, 0 | 25 of 46 | same, 10 calls | 52 of 54 held, judged on the previous kernel |
| `arch/x86/mm/ioremap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 39, 0 | 8 of 39 | same, 3 calls | 21 of 23 held, judged on the previous kernel |
| `arch/x86/mm/kaslr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 1 of 2 | same, 1 call | - |
| `arch/x86/mm/maccess.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 1, 0 | 1 of 1 | same, 98 calls | 1 of 1 held, judged on the previous kernel |
| `arch/x86/mm/mem_encrypt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 2 of 3 | - | - |
| `arch/x86/mm/mem_encrypt_amd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 23, 0 | 4 of 23 | same, 3 calls | - |
| `arch/x86/mm/mmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 9, 0 | 3 of 9 | same, 2 calls | 15 of 15 held, judged on the previous kernel |
| `arch/x86/mm/numa.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 16, 0 | 13 of 16 | same, 10 calls | - |
| `arch/x86/mm/pat/memtype.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 32, 0 | 6 of 32 | same, 3 calls | 33 of 33 held, judged on the previous kernel |
| `arch/x86/mm/pat/memtype_interval.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 1 of 5 | - | - |
| `arch/x86/mm/pat/set_memory.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `a-arch` | 66, 0 | 20 of 66 | same, 3,813 calls | 110 of 113 held, judged on the previous kernel |
| `arch/x86/mm/pgprot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 2, 0 | 1 of 2 | not entered | 2 of 2 held |
| `arch/x86/mm/pgtable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 35, 0 | 13 of 35 | same, 263 calls | 33 of 37 held, judged on the previous kernel |
| `arch/x86/mm/physaddr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 1, 0 | 1 of 1 | same, 7 calls | 1 of 1 held, judged on the previous kernel |
| `arch/x86/mm/pti.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 3 of 14 | - | - |
| `arch/x86/mm/srat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 3, 0 | 1 of 3 | same, 1 call | - |
| `arch/x86/mm/tlb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 32, 0 | 16 of 32 | same, 141,032 calls | 56 of 56 held, judged on the previous kernel |
| `arch/x86/net/bpf_jit_comp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 49, 0 | 8 of 49 | - | - |
| `arch/x86/pci/acpi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 12, 0 | 1 of 12 | - | - |
| `arch/x86/pci/amd_bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 5 of 5 | - | - |
| `arch/x86/pci/bus_numa.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `arch/x86/pci/common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 24, 0 | 2 of 24 | - | - |
| `arch/x86/pci/direct.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 9, 0 | 4 of 9 | not compared | - |
| `arch/x86/pci/early.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 3 of 7 | same, 149 calls | - |
| `arch/x86/pci/fixup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 40, 0 | 0 of 40 | - | - |
| `arch/x86/pci/i386.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 2 of 9 | - | - |
| `arch/x86/pci/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 1 of 1 | - | - |
| `arch/x86/pci/irq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 59, 0 | 0 of 59 | - | - |
| `arch/x86/pci/legacy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 2 of 3 | - | - |
| `arch/x86/pci/mmconfig-shared.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 26, 0 | 4 of 26 | - | - |
| `arch/x86/pci/mmconfig_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `arch/x86/pci/xen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 19, 0 | 0 of 19 | not entered | - |
| `arch/x86/platform/efi/efi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 23, 0 | 0 of 23 | not entered | - |
| `arch/x86/platform/efi/efi_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 15, 0 | 0 of 15 | - | - |
| `arch/x86/platform/efi/memmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `arch/x86/platform/efi/quirks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 3 of 16 | - | - |
| `arch/x86/platform/efi/runtime-map.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `arch/x86/platform/pvh/enlighten.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 2, 0 | 0 of 2 | not entered | 5 of 5 held |
| `arch/x86/power/cpu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 3 of 8 | - | - |
| `arch/x86/realmode/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 7, 0 | 6 of 7 | differs in `alp-8`, 3 calls | 5 of 7 held, judged on the previous kernel |
| `arch/x86/video/video-common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `arch/x86/virt/hw.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 4 of 17 | - | - |
| `arch/x86/virt/svm/cmdline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `arch/x86/xen/apic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 1 of 12 | - | - |
| `arch/x86/xen/efi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `arch/x86/xen/enlighten.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 22, 0 | 0 of 21 | - | - |
| `arch/x86/xen/enlighten_hvm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 19, 0 | 1 of 19 | - | - |
| `arch/x86/xen/enlighten_pv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 64, 0 | 1 of 64 | same, 1 call | - |
| `arch/x86/xen/enlighten_pvh.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `arch/x86/xen/grant-table.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 1 of 7 | - | - |
| `arch/x86/xen/irq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `arch/x86/xen/mmu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `arch/x86/xen/mmu_hvm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `arch/x86/xen/mmu_pv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 110, 0 | 0 of 110 | - | - |
| `arch/x86/xen/multicalls.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | - | - |
| `arch/x86/xen/p2m.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 19, 0 | 0 of 19 | not entered | - |
| `arch/x86/xen/platform-pci-unplug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | - | - |
| `arch/x86/xen/pmu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `arch/x86/xen/setup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 26, 0 | 0 of 26 | - | - |
| `arch/x86/xen/smp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 14, 0 | 0 of 14 | - | - |
| `arch/x86/xen/smp_hvm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `arch/x86/xen/smp_pv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 18, 0 | 0 of 18 | - | - |
| `arch/x86/xen/spinlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 8, 0 | 0 of 8 | not entered | - |
| `arch/x86/xen/suspend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | not entered | - |
| `arch/x86/xen/suspend_hvm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `arch/x86/xen/suspend_pv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `arch/x86/xen/time.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 27, 0 | 0 of 27 | - | - |
| `arch/x86/xen/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 199, 0 | 0 of 173 | - | - |
| `arch/x86/xen/vga.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `block/badblocks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 11, 0 | 0 of 11 | not entered | - |
| `block/bdev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368` | 48, 0 | 30 of 48 | same, 155 calls | - |
| `block/bfq-cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 31, 0 | 1 of 31 | not compared | - |
| `block/bfq-iosched.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 113, 0 | 2 of 113 | - | - |
| `block/bfq-wf2q.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 26, 0 | 0 of 26 | - | - |
| `block/bio-integrity-auto.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | - | - |
| `block/bio-integrity-fs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | - | - |
| `block/bio-integrity.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 1 of 17 | - | - |
| `block/bio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368` | 60, 0 | 18 of 60 | same, 1,049 calls | - |
| `block/blk-cgroup-rwstat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | not entered | - |
| `block/blk-cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 46, 0 | 14 of 46 | - | - |
| `block/blk-core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368` | 192, 0 | 20 of 167 | same, 650 calls | - |
| `block/blk-crypto-fallback.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 8 | - | - |
| `block/blk-crypto-profile.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 18, 0 | 0 of 18 | - | - |
| `block/blk-crypto-sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 2 of 12 | - | - |
| `block/blk-crypto.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 3 of 20 | - | - |
| `block/blk-flush.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 9, 0 | 1 of 9 | same, 4 calls | - |
| `block/blk-ia-ranges.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 9, 0 | 1 of 9 | same, 1 call | - |
| `block/blk-integrity.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 1 of 15 | not compared | - |
| `block/blk-ioc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 10, 0 | 1 of 10 | same, 1 call | - |
| `block/blk-iolatency.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 21, 0 | 1 of 21 | - | - |
| `block/blk-lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 7, 0 | 0 of 7 | not entered | - |
| `block/blk-map.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5` | 9, 0 | 3 of 9 | not entered | - |
| `block/blk-merge.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 28, 0 | 15 of 28 | same, 269 calls | - |
| `block/blk-mq-cpumap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 5, 0 | 4 of 5 | same, 8 calls | - |
| `block/blk-mq-debugfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 49, 0 | 5 of 49 | not compared | - |
| `block/blk-mq-dma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 8, 0 | 2 of 8 | not compared | - |
| `block/blk-mq-sched.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 20, 0 | 9 of 20 | same, 209 calls | - |
| `block/blk-mq-sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 15, 0 | 4 of 15 | same, 3 calls | - |
| `block/blk-mq-tag.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 22, 0 | 4 of 22 | same, 293 calls | - |
| `block/blk-mq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 132, 0 | 49 of 132 | same, 968 calls | - |
| `block/blk-pm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `block/blk-rq-qos.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 18, 0 | 0 of 18 | not entered | - |
| `block/blk-settings.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 18, 0 | 7 of 18 | same, 4 calls | - |
| `block/blk-stat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 14, 0 | 1 of 14 | not compared | - |
| `block/blk-sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 75, 0 | 3 of 75 | same, 53 calls | - |
| `block/blk-throttle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 39, 0 | 1 of 39 | - | - |
| `block/blk-timeout.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 4, 0 | 2 of 4 | same, 98 calls | - |
| `block/bsg-lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 0 of 11 | - | - |
| `block/bsg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | - | - |
| `block/disk-events.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 17, 0 | 5 of 17 | same, 14 calls | - |
| `block/early-lookup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 10, 0 | 0 of 10 | not entered | - |
| `block/elevator.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368` | 32, 0 | 14 of 32 | not compared | - |
| `block/fops.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 25, 0 | 10 of 25 | same, 16 calls | - |
| `block/genhd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368` | 54, 0 | 15 of 54 | same, 42 calls | - |
| `block/holder.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `block/ioctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 10, 0 | 1 of 10 | same, 1 call | - |
| `block/ioprio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 8, 0 | 0 of 8 | not entered | - |
| `block/kyber-iosched.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 72, 0 | 1 of 69 | same, 1 call | - |
| `block/mq-deadline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552` | 60, 0 | 11 of 60 | same, 751 calls | - |
| `block/partitions/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 16, 0 | 2 of 16 | not compared | - |
| `block/partitions/efi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 6, 0 | 2 of 6 | same, 1 call | - |
| `block/partitions/msdos.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 7, 0 | 1 of 7 | same, 1 call | - |
| `block/t10-pi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 8 | - | - |
| `certs/system_keyring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 4 of 11 | - | - |
| `crypto/acompress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 2 of 28 | - | - |
| `crypto/aead.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 18, 0 | 1 of 18 | - | - |
| `crypto/aes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 43, 0 | 1 of 43 | - | - |
| `crypto/ahash.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 43, 0 | 0 of 43 | not entered | - |
| `crypto/akcipher.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 4 of 15 | - | - |
| `crypto/algapi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 41, 0 | 15 of 41 | - | - |
| `crypto/algboss.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 4 of 6 | - | - |
| `crypto/api.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 22, 0 | 13 of 22 | - | - |
| `crypto/asymmetric_keys/asymmetric_type.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 22, 0 | 5 of 22 | - | - |
| `crypto/asymmetric_keys/pkcs7_parser.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 0 of 20 | - | - |
| `crypto/asymmetric_keys/pkcs7_trust.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | not entered | - |
| `crypto/asymmetric_keys/pkcs7_verify.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `crypto/asymmetric_keys/public_key.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 4 of 10 | - | - |
| `crypto/asymmetric_keys/restrict.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `crypto/asymmetric_keys/signature.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 1 of 3 | - | - |
| `crypto/asymmetric_keys/x509_cert_parser.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 17 of 20 | - | - |
| `crypto/asymmetric_keys/x509_loader.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | not compared | - |
| `crypto/asymmetric_keys/x509_public_key.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 4 of 5 | - | - |
| `crypto/bpf_crypto_skcipher.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `crypto/cbc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 1 of 5 | - | - |
| `crypto/cipher.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `crypto/cts.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 1 of 14 | - | - |
| `crypto/deflate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `crypto/dh.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | - | - |
| `crypto/dh_helper.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 4, 0 | 0 of 4 | not entered | - |
| `crypto/ecb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 9, 0 | 1 of 9 | - | - |
| `crypto/hmac.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 1 of 27 | - | - |
| `crypto/kdf_sp800108.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 1 of 5 | - | - |
| `crypto/kpp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `crypto/lskcipher.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 26, 0 | 0 of 26 | - | - |
| `crypto/lzo-rle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 6, 0 | 1 of 6 | - | - |
| `crypto/lzo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | - | - |
| `crypto/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | not compared | - |
| `crypto/rsa-pkcs1pad.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `crypto/rsa.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 5 of 9 | - | - |
| `crypto/rsa_helper.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 3 of 10 | - | - |
| `crypto/rsassa-pkcs1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3` | 9, 0 | 5 of 9 | not compared | - |
| `crypto/scatterwalk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 7, 0 | 0 of 7 | - | - |
| `crypto/scompress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 1 of 14 | not compared | - |
| `crypto/sha256.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 36, 0 | 2 of 36 | - | - |
| `crypto/sha512.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 36, 0 | 1 of 36 | not compared | - |
| `crypto/shash.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 30, 0 | 5 of 30 | - | - |
| `crypto/sig.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 14, 0 | 4 of 14 | - | - |
| `crypto/skcipher.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 35, 0 | 1 of 35 | - | - |
| `crypto/testmgr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `crypto/xts.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 1 of 13 | - | - |
| `drivers/acpi/acpi_apd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | not entered | - |
| `drivers/acpi/acpi_lpat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpi_lpit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpi_memhotplug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 7, 0 | 0 of 7 | not entered | - |
| `drivers/acpi/acpi_mrrm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 1 of 9 | - | - |
| `drivers/acpi/acpi_pcc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpi_platform.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpi_pnp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpi_processor.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 19, 0 | 0 of 19 | not entered | - |
| `drivers/acpi/acpica/dsargs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/dscontrol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/dsdebug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 1, 0 | 0 of 1 | not entered | - |
| `drivers/acpi/acpica/dsfield.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 6, 0 | 0 of 6 | not entered | - |
| `drivers/acpi/acpica/dsinit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/dsmethod.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/acpica/dsmthdat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/dsobject.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/acpi/acpica/dsopcode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/acpica/dspkginit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/dsutils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/acpica/dswexec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/dswload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/dswload2.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/dswscope.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/dswstate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 0 of 11 | not entered | - |
| `drivers/acpi/acpica/evevent.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/evglock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/evgpe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 0 of 13 | - | - |
| `drivers/acpi/acpica/evgpeblk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/evgpeinit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/evgpeutil.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/evhandler.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/evmisc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/acpi/acpica/evregion.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/acpica/evrgnini.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/acpica/evsci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/evxface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 0 of 13 | - | - |
| `drivers/acpi/acpica/evxfevnt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/evxfgpe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 20, 0 | 0 of 20 | - | - |
| `drivers/acpi/acpica/evxfregn.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/exconcat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | not entered | - |
| `drivers/acpi/acpica/exconfig.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/exconvrt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/excreate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 7, 0 | 0 of 7 | not entered | - |
| `drivers/acpi/acpica/exdebug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/exdump.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | no function | - |
| `drivers/acpi/acpica/exfield.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/exfldio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/exmisc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/acpi/acpica/exmutex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/exnames.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/exoparg1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/exoparg2.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/exoparg3.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/exoparg6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/exprep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/exregion.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | not entered | - |
| `drivers/acpi/acpica/exresnte.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/exresolv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/exresop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/exserial.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/exstore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/exstoren.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/exstorob.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/exsystem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | not entered | - |
| `drivers/acpi/acpica/extrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/exutils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/acpica/hwacpi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/hwesleep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/hwgpe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 15, 0 | 0 of 15 | - | - |
| `drivers/acpi/acpica/hwpci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/hwregs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/acpica/hwsleep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | not entered | - |
| `drivers/acpi/acpica/hwvalid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/hwxface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/hwxfsleep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/nsaccess.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 0 of 2 | not entered | - |
| `drivers/acpi/acpica/nsalloc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/acpica/nsarguments.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 3, 0 | 0 of 3 | not entered | - |
| `drivers/acpi/acpica/nsconvert.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/nsdump.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | no function | - |
| `drivers/acpi/acpica/nseval.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/nsinit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/nsload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/nsnames.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 8 | - | - |
| `drivers/acpi/acpica/nsobject.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/acpica/nsparse.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/nspredef.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/nsprepkg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 0 of 2 | not entered | - |
| `drivers/acpi/acpica/nsrepair.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/nsrepair2.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/acpica/nssearch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/nsutils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | - | - |
| `drivers/acpi/acpica/nswalk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/nsxfeval.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/acpi/acpica/nsxfname.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/nsxfobj.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | not entered | - |
| `drivers/acpi/acpica/psargs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/psloop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/psobject.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/psopcode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | - | - |
| `drivers/acpi/acpica/psopinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/psparse.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/psscope.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/pstree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | not entered | - |
| `drivers/acpi/acpica/psutils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/acpica/pswalk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 1, 0 | 0 of 1 | not entered | - |
| `drivers/acpi/acpica/psxface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/rsaddr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/rscalc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/rscreate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/rsdumpinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | no function | - |
| `drivers/acpi/acpica/rsinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | no function | - |
| `drivers/acpi/acpica/rsio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | - | - |
| `drivers/acpi/acpica/rsirq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | - | - |
| `drivers/acpi/acpica/rslist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/rsmemory.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | - | - |
| `drivers/acpi/acpica/rsmisc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 0 of 2 | not entered | - |
| `drivers/acpi/acpica/rsserial.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | - | - |
| `drivers/acpi/acpica/rsutils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 0 of 13 | - | - |
| `drivers/acpi/acpica/rsxface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 0 of 10 | not entered | - |
| `drivers/acpi/acpica/tbdata.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 22, 0 | 0 of 22 | - | - |
| `drivers/acpi/acpica/tbfadt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/tbfind.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/tbinstal.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/tbprint.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/acpica/tbutils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/tbxface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 2 of 9 | - | - |
| `drivers/acpi/acpica/tbxfload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | not entered | - |
| `drivers/acpi/acpica/tbxfroot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | - | - |
| `drivers/acpi/acpica/utaddress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/utalloc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/utascii.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/utbuffer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/utcksum.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/utcopy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/acpica/utdebug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 0, 0 | - | no function | - |
| `drivers/acpi/acpica/utdecode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/acpica/utdelete.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/uterror.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/uteval.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/acpica/utexcep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 1 of 2 | - | - |
| `drivers/acpi/acpica/utglobal.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | - | - |
| `drivers/acpi/acpica/uthex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/utids.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/acpi/acpica/utinit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/utlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/acpica/utmath.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 5, 0 | 0 of 5 | not entered | - |
| `drivers/acpi/acpica/utmisc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/acpica/utmutex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 2 of 4 | - | - |
| `drivers/acpi/acpica/utnonansi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/utobject.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | - | - |
| `drivers/acpi/acpica/utosi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | not entered | - |
| `drivers/acpi/acpica/utownerid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/utpredef.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/utresdecode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | no function | - |
| `drivers/acpi/acpica/utresrc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 7, 0 | 0 of 7 | not entered | - |
| `drivers/acpi/acpica/utstate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `drivers/acpi/acpica/utstring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/acpica/utstrsuppt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 8 | - | - |
| `drivers/acpi/acpica/utstrtoul64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | not entered | - |
| `drivers/acpi/acpica/utxface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 8 | - | - |
| `drivers/acpi/acpica/utxferror.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 1 of 7 | - | - |
| `drivers/acpi/acpica/utxfinit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/acpica/utxfmutex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/apei/apei-base.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 27, 0 | 0 of 27 | - | - |
| `drivers/acpi/apei/bert.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 1 of 3 | - | - |
| `drivers/acpi/apei/erst-dbg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 1 of 7 | not compared | - |
| `drivers/acpi/apei/erst.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 31, 0 | 1 of 31 | - | - |
| `drivers/acpi/apei/hest.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `drivers/acpi/bgrt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 1 of 7 | - | - |
| `drivers/acpi/bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 48, 0 | 6 of 48 | - | - |
| `drivers/acpi/container.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/cppc_acpi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 53, 0 | 0 of 53 | - | - |
| `drivers/acpi/debugfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 1, 0 | 0 of 1 | not entered | - |
| `drivers/acpi/device_pm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 49, 0 | 1 of 49 | - | - |
| `drivers/acpi/device_sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 26, 0 | 1 of 26 | not compared | - |
| `drivers/acpi/ec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 54, 0 | 0 of 54 | - | - |
| `drivers/acpi/ec_sys.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | - | - |
| `drivers/acpi/event.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 1 of 5 | - | - |
| `drivers/acpi/evged.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 1 of 6 | - | - |
| `drivers/acpi/glue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 2 of 10 | - | - |
| `drivers/acpi/ioapic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/acpi/mipi-disco-img.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/nhlt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | not entered | - |
| `drivers/acpi/numa/srat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 19, 0 | 1 of 19 | same, 1 call | - |
| `drivers/acpi/nvs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/osi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 0 of 15 | - | - |
| `drivers/acpi/osl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 66, 0 | 11 of 66 | - | - |
| `drivers/acpi/pci_irq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/pci_link.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 19, 0 | 0 of 19 | - | - |
| `drivers/acpi/pci_root.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 16, 0 | 0 of 16 | - | - |
| `drivers/acpi/pci_slot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | not entered | - |
| `drivers/acpi/platform_profile.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 20, 0 | 1 of 20 | - | - |
| `drivers/acpi/power.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 26, 0 | 0 of 26 | - | - |
| `drivers/acpi/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/acpi/processor_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `drivers/acpi/processor_driver.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 1 of 8 | - | - |
| `drivers/acpi/processor_idle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 20, 0 | 0 of 20 | - | - |
| `drivers/acpi/processor_pdc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/processor_perflib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 0 of 13 | not entered | - |
| `drivers/acpi/processor_thermal.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/processor_throttling.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 0 of 13 | - | - |
| `drivers/acpi/property.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 39, 0 | 1 of 39 | - | - |
| `drivers/acpi/reboot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/resource.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 18, 0 | 0 of 18 | - | - |
| `drivers/acpi/scan.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 77, 0 | 1 of 77 | - | - |
| `drivers/acpi/sleep.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 32, 0 | 0 of 32 | - | - |
| `drivers/acpi/spcr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | not entered | - |
| `drivers/acpi/sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 21, 0 | 0 of 21 | - | - |
| `drivers/acpi/tables.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 16, 0 | 2 of 16 | - | - |
| `drivers/acpi/thermal_lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/utils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 36, 0 | 0 of 36 | - | - |
| `drivers/acpi/viot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/wakeup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/acpi/x86/apple.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/x86/blacklist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | not entered | - |
| `drivers/acpi/x86/cmos_rtc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/acpi/x86/lpss.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `drivers/acpi/x86/s2idle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `drivers/acpi/x86/utils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/ata/ahci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 30, 0 | 1 of 30 | - | - |
| `drivers/ata/ata_piix.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 19, 0 | 1 of 19 | - | - |
| `drivers/ata/libahci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 63, 0 | 0 of 63 | - | - |
| `drivers/ata/libata-acpi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 20, 0 | 0 of 20 | not entered | - |
| `drivers/ata/libata-core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-2` | 302, 0 | 2 of 269 | not compared | - |
| `drivers/ata/libata-eh.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 46, 0 | 0 of 46 | - | - |
| `drivers/ata/libata-pata-timings.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/ata/libata-pmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 0 of 13 | - | - |
| `drivers/ata/libata-sata.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 38, 0 | 0 of 38 | - | - |
| `drivers/ata/libata-scsi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3` | 68, 0 | 0 of 68 | not entered | - |
| `drivers/ata/libata-sff.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 70, 0 | 1 of 70 | - | - |
| `drivers/ata/libata-trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | not entered | - |
| `drivers/ata/libata-transport.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 30, 0 | 1 of 30 | - | - |
| `drivers/base/attribute_container.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 16, 0 | 1 of 16 | not entered | 16 of 16 held, judged on the previous kernel |
| `drivers/base/auxiliary.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 1 of 16 | - | - |
| `drivers/base/auxiliary_sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/base/bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b-2` | 57, 0 | 26 of 57 | same, 657 calls | 65 of 65 held, judged on the previous kernel |
| `drivers/base/cacheinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 29, 0 | 8 of 29 | same, 60 calls | 43 of 43 held, judged on the previous kernel |
| `drivers/base/class.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 29, 0 | 9 of 29 | same, 482 calls | 29 of 29 held, judged on the previous kernel |
| `drivers/base/component.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 24, 0 | 1 of 24 | differs in `alp-8`, 1 call | 30 of 30 held, judged on the previous kernel |
| `drivers/base/container.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 1 of 3 | same, 1 call | 3 of 3 held, judged on the previous kernel |
| `drivers/base/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `a-arch`, `a-mm`, `a-sched`, `a-fs` | 168, 0 | 44 of 168 | same, 1,936 calls | 208 of 210 held, judged on the previous kernel |
| `drivers/base/cpu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 30, 0 | 9 of 29 | same, 12 calls | 22 of 22 held, judged on the previous kernel |
| `drivers/base/dd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-4` | 43, 0 | 17 of 43 | same, 74 calls | 50 of 53 held, judged on the previous kernel |
| `drivers/base/devres.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2`, `alp-4`, `alp-3` | 53, 0 | 8 of 53 | not compared | 60 of 60 held, judged on the previous kernel |
| `drivers/base/devtmpfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552` | 12, 0 | 9 of 12 | same, 98 calls | - |
| `drivers/base/driver.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 9, 0 | 6 of 9 | same, 44 calls | 9 of 9 held, judged on the previous kernel |
| `drivers/base/faux.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 8, 0 | 1 of 8 | differs in `alp-8`, 1 call | 8 of 8 held, judged on the previous kernel |
| `drivers/base/firmware.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 1 of 1 | same, 1 call | 1 of 1 held, judged on the previous kernel |
| `drivers/base/firmware_loader/builtin/main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `drivers/base/hypervisor.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 1 of 1 | - | - |
| `drivers/base/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-4` | 1, 0 | 1 of 1 | no Rust seen, 1 call | 1 of 1 held, judged on the previous kernel |
| `drivers/base/map.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 3 of 4 | same, 78 calls | 4 of 4 held, judged on the previous kernel |
| `drivers/base/memory.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 40, 0 | 5 of 40 | - | - |
| `drivers/base/module.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 2 of 2 | - | - |
| `drivers/base/node.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 5 of 23 | differs in `alp-8`, 5 calls | - |
| `drivers/base/physical_location.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 1 of 6 | - | - |
| `drivers/base/platform-msi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/base/platform.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-5` | 58, 0 | 19 of 58 | same, 44 calls | 55 of 55 held, judged on the previous kernel |
| `drivers/base/power/common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 1 of 13 | - | - |
| `drivers/base/power/generic_ops.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 20, 0 | 0 of 20 | - | - |
| `drivers/base/power/main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 50, 0 | 3 of 50 | - | - |
| `drivers/base/power/qos.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 26, 0 | 5 of 26 | - | - |
| `drivers/base/power/runtime.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 49, 0 | 19 of 49 | differs in `alp-8`, 28 calls | - |
| `drivers/base/power/sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 35, 0 | 3 of 35 | - | - |
| `drivers/base/power/wakeirq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 15, 0 | 3 of 15 | - | - |
| `drivers/base/power/wakeup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 43, 0 | 2 of 43 | not compared | - |
| `drivers/base/power/wakeup_stats.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 2 of 16 | - | - |
| `drivers/base/property.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-5` | 59, 0 | 3 of 59 | same, 137 calls | 61 of 61 held, judged on the previous kernel |
| `drivers/base/regmap/regcache-flat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/base/regmap/regcache-maple.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | not entered | - |
| `drivers/base/regmap/regcache-rbtree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/base/regmap/regcache.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/base/regmap/regmap-debugfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 1 of 13 | - | - |
| `drivers/base/regmap/regmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 204, 0 | 1 of 187 | - | - |
| `drivers/base/swnode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 38, 0 | 2 of 38 | same, 121 calls | 52 of 52 held, judged on the previous kernel |
| `drivers/base/syscore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 6, 0 | 2 of 6 | same, 6 calls | 3 of 3 held, judged on the previous kernel |
| `drivers/base/topology.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 26, 0 | 5 of 26 | same, 8 calls | 20 of 20 held, judged on the previous kernel |
| `drivers/base/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 7 | - | - |
| `drivers/base/transport_class.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 15, 0 | 1 of 15 | not compared | 15 of 15 held, judged on the previous kernel |
| `drivers/block/xen-blkfront.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 27, 0 | 1 of 27 | - | - |
| `drivers/char/mem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 23, 0 | 4 of 23 | same, 17 calls | 17 of 17 held, judged on the previous kernel |
| `drivers/char/misc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 9, 0 | 3 of 9 | same, 1 call | 7 of 7 held, judged on the previous kernel |
| `drivers/char/random.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b-3` | 52, 0 | 21 of 52 | same, 8,385 calls | 44 of 45 held, judged on the previous kernel |
| `drivers/char/virtio_console.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 44, 0 | 1 of 44 | - | - |
| `drivers/clocksource/acpi_pm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 1 of 12 | - | - |
| `drivers/clocksource/hyperv_timer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 0 of 24 | - | - |
| `drivers/clocksource/i8253.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 6, 0 | 5 of 6 | same, 3 calls | 6 of 6 held, judged on the previous kernel |
| `drivers/connector/cn_proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 5 of 11 | - | - |
| `drivers/connector/cn_queue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 6, 0 | 2 of 6 | not compared | - |
| `drivers/connector/connector.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 2 of 9 | - | - |
| `drivers/cpufreq/amd-pstate-trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 0 of 21 | - | - |
| `drivers/cpufreq/amd-pstate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 70, 0 | 1 of 65 | - | - |
| `drivers/cpufreq/cpufreq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 96, 0 | 6 of 96 | - | - |
| `drivers/cpufreq/cpufreq_governor_attr_set.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/cpufreq/cpufreq_performance.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 2 of 5 | same, 2 calls | - |
| `drivers/cpufreq/freq_table.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/cpufreq/intel_pstate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 85, 0 | 1 of 85 | - | - |
| `drivers/cpuidle/cpuidle-haltpoll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 1 of 5 | - | - |
| `drivers/cpuidle/cpuidle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 29, 0 | 5 of 29 | - | - |
| `drivers/cpuidle/driver.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 1 of 6 | - | - |
| `drivers/cpuidle/governor.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 2 of 4 | - | - |
| `drivers/cpuidle/governors/haltpoll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | - | - |
| `drivers/cpuidle/governors/ladder.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | differs in `alp-8`, 1 call | - |
| `drivers/cpuidle/governors/menu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 1 of 4 | - | - |
| `drivers/cpuidle/poll_state.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/cpuidle/sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 31, 0 | 1 of 31 | - | - |
| `drivers/dax/bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 54, 0 | 1 of 54 | - | - |
| `drivers/dax/super.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 35, 0 | 4 of 35 | - | - |
| `drivers/dma-buf/dma-buf-mapping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/dma-buf/dma-buf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 82, 0 | 2 of 74 | - | - |
| `drivers/dma-buf/dma-fence-array.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 14, 0 | 0 of 14 | - | - |
| `drivers/dma-buf/dma-fence-chain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | - | - |
| `drivers/dma-buf/dma-fence-unwrap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/dma-buf/dma-fence.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 63, 0 | 2 of 56 | not compared | - |
| `drivers/dma-buf/dma-resv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 17, 0 | 0 of 17 | - | - |
| `drivers/dma-buf/sync_file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/dma/acpi-dma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `drivers/dma/dmaengine.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 48, 0 | 4 of 48 | - | - |
| `drivers/firmware/dmi-id.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 1 of 7 | same, 1 call | - |
| `drivers/firmware/dmi-sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 28, 0 | 1 of 28 | - | - |
| `drivers/firmware/dmi_scan.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 42, 0 | 10 of 42 | - | - |
| `drivers/firmware/efi/cper-x86.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/firmware/efi/cper.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 0 of 13 | - | - |
| `drivers/firmware/efi/cper_cxl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/firmware/efi/earlycon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 2 of 8 | - | - |
| `drivers/firmware/efi/efi-bgrt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | not entered | - |
| `drivers/firmware/efi/efi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 30, 0 | 6 of 30 | - | - |
| `drivers/firmware/efi/esrt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 2 of 16 | - | - |
| `drivers/firmware/efi/memattr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/firmware/efi/memmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/firmware/efi/reboot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 1 of 3 | - | - |
| `drivers/firmware/efi/runtime-wrappers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/firmware/efi/sysfb_efi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 1 of 8 | - | - |
| `drivers/firmware/efi/tpm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/firmware/efi/unaccepted_memory.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 3 of 4 | same, 301 calls | - |
| `drivers/firmware/efi/vars.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | - | - |
| `drivers/firmware/memmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 2 of 9 | - | - |
| `drivers/firmware/sysfb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | - | - |
| `drivers/firmware/sysfb_simplefb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/hid/hid-core.c` | `b4-773`, `b4-552`, `b-one`, `c-one` | 67, 0 | 3 of 67 | same, 3 calls | 108 of 108 held, judged on the previous kernel |
| `drivers/hid/hid-generic.c` | `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 6, 0 | 1 of 6 | same, 1 call | 6 of 6 held, judged on the previous kernel |
| `drivers/hid/hid-input.c` | `b4-773`, `b-one`, `c-one` | 22, 0 | 0 of 22 | not entered | 37 of 37 held, judged on the previous kernel |
| `drivers/hid/hid-quirks.c` | `b4-773`, `b-one`, `c-one`, `b-5` | 4, 0 | 0 of 4 | not entered | 8 of 8 held, judged on the previous kernel |
| `drivers/hv/channel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 30, 0 | 0 of 30 | - | - |
| `drivers/hv/channel_mgmt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/hv/connection.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `drivers/hv/hv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | not entered | - |
| `drivers/hv/hv_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 0 of 15 | - | - |
| `drivers/hv/hv_trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 161, 0 | 0 of 139 | - | - |
| `drivers/hv/ring_buffer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/hv/vmbus_drv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 100, 0 | 2 of 100 | - | - |
| `drivers/i2c/i2c-boardinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/input/ff-core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-2` | 7, 0 | 0 of 7 | not entered | 10 of 10 held, judged on the previous kernel |
| `drivers/input/input-compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-3` | 4, 0 | 0 of 4 | not entered | 4 of 4 held, judged on the previous kernel |
| `drivers/input/input-mt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 10, 0 | 0 of 10 | not entered | 16 of 16 held, judged on the previous kernel |
| `drivers/input/input-poller.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-2` | 14, 0 | 0 of 14 | not entered | 16 of 16 held, judged on the previous kernel |
| `drivers/input/input.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one` | 95, 0 | 4 of 95 | same, 4 calls | 103 of 104 held, judged on the previous kernel |
| `drivers/input/keyboard/atkbd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 43, 0 | 1 of 43 | same, 1 call | 66 of 66 held, judged on the previous kernel |
| `drivers/input/misc/xen-kbdfront.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 1 of 8 | - | - |
| `drivers/input/mouse/alps.c` | `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 51, 0 | 0 of 51 | not entered | 88 of 88 held, judged on the previous kernel |
| `drivers/input/mouse/byd.c` | `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 7, 0 | 0 of 7 | not entered | 8 of 8 held, judged on the previous kernel |
| `drivers/input/mouse/cypress_ps2.c` | `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 10, 0 | 0 of 10 | not entered | 21 of 21 held, judged on the previous kernel |
| `drivers/input/mouse/focaltech.c` | `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 10, 0 | 0 of 10 | not entered | 18 of 18 held, judged on the previous kernel |
| `drivers/input/mouse/logips2pp.c` | `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 7, 0 | 0 of 7 | not entered | 11 of 11 held, judged on the previous kernel |
| `drivers/input/mouse/psmouse-base.c` | `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 47, 0 | 1 of 47 | same, 1 call | 55 of 55 held, judged on the previous kernel |
| `drivers/input/mouse/synaptics.c` | `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 26, 0 | 1 of 26 | same, 1 call | 56 of 56 held, judged on the previous kernel |
| `drivers/input/mouse/trackpoint.c` | `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 8, 0 | 0 of 8 | not entered | 17 of 17 held, judged on the previous kernel |
| `drivers/input/serio/hyperv-keyboard.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 1 of 9 | - | - |
| `drivers/input/serio/i8042.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 42, 0 | 6 of 42 | same, 3 calls | 48 of 48 held, judged on the previous kernel |
| `drivers/input/serio/libps2.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 13, 0 | 0 of 13 | not entered | 15 of 15 held, judged on the previous kernel |
| `drivers/input/serio/serio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 39, 0 | 5 of 39 | not compared | 53 of 53 held, judged on the previous kernel |
| `drivers/input/serio/serport.c` | `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 12, 0 | 1 of 12 | same, 1 call | 13 of 13 held, judged on the previous kernel |
| `drivers/input/touch-overlay.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 5, 0 | 0 of 5 | not entered | 9 of 9 held, judged on the previous kernel |
| `drivers/input/touchscreen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-2` | 3, 0 | 0 of 3 | not entered | 6 of 6 held, judged on the previous kernel |
| `drivers/input/vivaldi-fmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held |
| `drivers/iommu/dma-iommu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 50, 0 | 1 of 50 | - | - |
| `drivers/iommu/generic_pt/fmt/iommu_vtdss.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 18, 0 | 0 of 18 | - | - |
| `drivers/iommu/generic_pt/fmt/iommu_x86_64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 16, 0 | 0 of 16 | - | - |
| `drivers/iommu/hyperv/hv-irq-remap-x86.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/iommu/intel/cache.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | not entered | - |
| `drivers/iommu/intel/dmar.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 52, 0 | 3 of 52 | - | - |
| `drivers/iommu/intel/iommu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 88, 0 | 0 of 88 | - | - |
| `drivers/iommu/intel/irq_remapping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 28, 0 | 1 of 28 | - | - |
| `drivers/iommu/intel/nested.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `drivers/iommu/intel/pasid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 18, 0 | 0 of 18 | - | - |
| `drivers/iommu/intel/perfmon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 59, 0 | 0 of 59 | - | - |
| `drivers/iommu/intel/prq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/iommu/intel/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 41, 0 | 0 of 35 | not entered | - |
| `drivers/iommu/io-pgfault.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/iommu/iommu-pages.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/iommu/iommu-sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 1 of 6 | - | - |
| `drivers/iommu/iommu-traces.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 43, 0 | 0 of 37 | - | - |
| `drivers/iommu/iommu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 111, 0 | 5 of 111 | - | - |
| `drivers/iommu/iommufd/device.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 36, 0 | 0 of 36 | - | - |
| `drivers/iommu/iommufd/driver.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `drivers/iommu/iommufd/eventq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 17, 0 | 0 of 17 | not entered | - |
| `drivers/iommu/iommufd/hw_pagetable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 14, 0 | 0 of 14 | - | - |
| `drivers/iommu/iommufd/io_pagetable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 31, 0 | 0 of 31 | - | - |
| `drivers/iommu/iommufd/ioas.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 0 of 16 | - | - |
| `drivers/iommu/iommufd/iova_bitmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/iommu/iommufd/main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 26, 0 | 1 of 26 | - | - |
| `drivers/iommu/iommufd/pages.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 40, 0 | 0 of 40 | - | - |
| `drivers/iommu/iommufd/vfio_compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/iommu/iommufd/viommu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | not entered | - |
| `drivers/iommu/iova.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 18, 0 | 1 of 18 | - | - |
| `drivers/iommu/irq_remapping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 1 of 11 | - | - |
| `drivers/irqchip/irq-msi-lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/mailbox/mailbox.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 25, 0 | 1 of 25 | - | - |
| `drivers/mailbox/pcc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 1 of 13 | - | - |
| `drivers/md/dm-builtin.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/md/md-autodetect.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | not entered | - |
| `drivers/md/md-bitmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 68, 0 | 1 of 68 | - | - |
| `drivers/md/md.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 251, 0 | 3 of 251 | - | - |
| `drivers/misc/eeprom/eeprom_93cx6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/misc/mei/bus-fixup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | - | - |
| `drivers/misc/mei/bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 49, 0 | 1 of 49 | - | - |
| `drivers/misc/mei/client.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 55, 0 | 0 of 55 | - | - |
| `drivers/misc/mei/debugfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/misc/mei/dma-ring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/misc/mei/hbm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 27, 0 | 0 of 27 | not entered | - |
| `drivers/misc/mei/hw-me.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 42, 0 | 0 of 42 | - | - |
| `drivers/misc/mei/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | - | - |
| `drivers/misc/mei/interrupt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/misc/mei/main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 26, 0 | 1 of 26 | - | - |
| `drivers/misc/mei/mei-trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 0 of 21 | - | - |
| `drivers/misc/mei/pci-me.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 14, 0 | 1 of 14 | - | - |
| `drivers/net/hyperv/netvsc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 18, 0 | 2 of 18 | - | - |
| `drivers/net/hyperv/netvsc_bpf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | not entered | - |
| `drivers/net/hyperv/netvsc_drv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 61, 0 | 2 of 61 | - | - |
| `drivers/net/hyperv/netvsc_trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 35, 0 | 0 of 30 | - | - |
| `drivers/net/hyperv/rndis_filter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/net/loopback.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 6 of 13 | - | - |
| `drivers/net/netkit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 40, 0 | 2 of 40 | - | - |
| `drivers/net/phy/mii_timestamper.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/net/phy/stubs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 0, 0 | - | - | - |
| `drivers/net/xen-netfront.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 41, 0 | 1 of 41 | not compared | - |
| `drivers/nvdimm/badrange.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/nvdimm/btt_devs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 0 of 15 | - | - |
| `drivers/nvdimm/bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 55, 0 | 3 of 55 | - | - |
| `drivers/nvdimm/claim.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/nvdimm/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 1 of 24 | - | - |
| `drivers/nvdimm/dimm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | - | - |
| `drivers/nvdimm/dimm_devs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 50, 0 | 0 of 50 | - | - |
| `drivers/nvdimm/label.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 24, 0 | 1 of 24 | not compared | - |
| `drivers/nvdimm/namespace_devs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 50, 0 | 0 of 50 | - | - |
| `drivers/nvdimm/nd_perf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `drivers/nvdimm/region.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 1 of 7 | - | - |
| `drivers/nvdimm/region_devs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 80, 0 | 0 of 80 | - | - |
| `drivers/nvmem/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 62, 0 | 7 of 62 | - | - |
| `drivers/pci/access.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 39, 0 | 0 of 39 | - | - |
| `drivers/pci/ats.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/pci/bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 21, 0 | 0 of 21 | not entered | - |
| `drivers/pci/devres.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/pci/host-bridge.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/pci/hotplug/acpi_pcihp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/pci/hotplug/acpiphp_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 12, 0 | 0 of 12 | - | - |
| `drivers/pci/hotplug/acpiphp_glue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 21, 0 | 0 of 21 | - | - |
| `drivers/pci/hotplug/pci_hotplug_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 17, 0 | 1 of 17 | - | - |
| `drivers/pci/hotplug/pciehp_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 14, 0 | 1 of 14 | not compared | - |
| `drivers/pci/hotplug/pciehp_ctrl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | not entered | - |
| `drivers/pci/hotplug/pciehp_hpc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 29, 0 | 0 of 29 | - | - |
| `drivers/pci/hotplug/pciehp_pci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/pci/iomap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/pci/iov.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 47, 0 | 0 of 47 | - | - |
| `drivers/pci/irq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | - | - |
| `drivers/pci/mmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/pci/msi/api.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 0 of 15 | - | - |
| `drivers/pci/msi/irqdomain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 20, 0 | 0 of 20 | not entered | - |
| `drivers/pci/msi/msi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 22, 0 | 0 of 22 | - | - |
| `drivers/pci/msi/pcidev_msi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/pci/pci-acpi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 31, 0 | 1 of 31 | - | - |
| `drivers/pci/pci-driver.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 47, 0 | 3 of 47 | - | - |
| `drivers/pci/pci-label.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/pci/pci-sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 79, 0 | 0 of 79 | - | - |
| `drivers/pci/pci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 197, 0 | 2 of 197 | - | - |
| `drivers/pci/pcie/aspm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 45, 0 | 0 of 45 | not entered | - |
| `drivers/pci/pcie/bwctrl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 1 of 8 | - | - |
| `drivers/pci/pcie/pme.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 1 of 12 | - | - |
| `drivers/pci/pcie/portdrv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 26, 0 | 3 of 26 | - | - |
| `drivers/pci/pcie/rcec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/pci/probe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 59, 0 | 3 of 59 | - | - |
| `drivers/pci/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 1 of 15 | - | - |
| `drivers/pci/quirks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 192, 0 | 1 of 192 | - | - |
| `drivers/pci/rebar.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | not entered | - |
| `drivers/pci/remove.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/pci/rom.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/pci/search.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 3 of 13 | - | - |
| `drivers/pci/setup-bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 37, 0 | 1 of 37 | - | - |
| `drivers/pci/setup-res.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/pci/slot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 1 of 11 | - | - |
| `drivers/pci/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 0 of 21 | - | - |
| `drivers/pci/vc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/pci/vpd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 19, 0 | 0 of 19 | - | - |
| `drivers/pci/xen-pcifront.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 19, 0 | 1 of 19 | - | - |
| `drivers/pnp/card.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 0 of 15 | - | - |
| `drivers/pnp/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 1 of 8 | - | - |
| `drivers/pnp/driver.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 17, 0 | 2 of 17 | - | - |
| `drivers/pnp/interface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `drivers/pnp/manager.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `drivers/pnp/pnpacpi/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 1 of 11 | not compared | - |
| `drivers/pnp/pnpacpi/rsparser.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 19, 0 | 0 of 19 | - | - |
| `drivers/pnp/quirks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 0 of 10 | - | - |
| `drivers/pnp/resource.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 0 of 24 | - | - |
| `drivers/pnp/support.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `drivers/pnp/system.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 1 of 3 | - | - |
| `drivers/power/supply/power_supply_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 66, 0 | 1 of 66 | - | - |
| `drivers/power/supply/power_supply_sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 14, 0 | 1 of 14 | - | - |
| `drivers/pps/kapi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/pps/pps.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 1 of 13 | - | - |
| `drivers/pps/sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 6, 0 | 0 of 6 | not entered | - |
| `drivers/ptp/ptp_chardev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/ptp/ptp_clock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 26, 0 | 1 of 26 | - | - |
| `drivers/ptp/ptp_sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/ptp/ptp_vclock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | - | - |
| `drivers/rtc/class.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 3 of 9 | - | - |
| `drivers/rtc/dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 2 of 12 | not compared | - |
| `drivers/rtc/interface.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 95, 0 | 5 of 83 | - | - |
| `drivers/rtc/lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-3` | 7, 0 | 4 of 7 | not entered | 7 of 7 held, judged on the previous kernel |
| `drivers/rtc/nvmem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 1 of 1 | - | - |
| `drivers/rtc/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 1 of 3 | - | - |
| `drivers/rtc/rtc-cmos.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 25, 0 | 8 of 25 | - | - |
| `drivers/rtc/rtc-mc146818-lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 5, 0 | 4 of 5 | not entered | 6 of 6 held, judged on the previous kernel |
| `drivers/rtc/sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 2 of 16 | - | - |
| `drivers/scsi/hosts.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 21, 0 | 1 of 21 | not compared | - |
| `drivers/scsi/scsi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 58, 0 | 1 of 53 | - | - |
| `drivers/scsi/scsi_bsg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/scsi/scsi_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/scsi/scsi_debugfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/scsi/scsi_devinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 4 of 15 | - | - |
| `drivers/scsi/scsi_error.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 35, 0 | 0 of 35 | - | - |
| `drivers/scsi/scsi_ioctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/scsi/scsi_lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 79, 0 | 0 of 79 | not entered | - |
| `drivers/scsi/scsi_lib_dma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/scsi/scsi_logging.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | - | - |
| `drivers/scsi/scsi_netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 1 of 3 | - | - |
| `drivers/scsi/scsi_pm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 16, 0 | 0 of 16 | - | - |
| `drivers/scsi/scsi_proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 17, 0 | 1 of 17 | - | - |
| `drivers/scsi/scsi_scan.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 25, 0 | 0 of 25 | - | - |
| `drivers/scsi/scsi_sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 1 of 2 | - | - |
| `drivers/scsi/scsi_sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 98, 0 | 1 of 98 | not compared | - |
| `drivers/scsi/scsi_trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/scsi/scsicam.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/scsi/vmw_pvscsi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 22, 0 | 1 of 22 | - | - |
| `drivers/thermal/gov_step_wise.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/thermal/intel/therm_throt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 27, 0 | 2 of 27 | - | - |
| `drivers/thermal/thermal_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 73, 0 | 3 of 70 | - | - |
| `drivers/thermal/thermal_helpers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 0 of 9 | - | - |
| `drivers/thermal/thermal_sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 40, 0 | 0 of 40 | not entered | - |
| `drivers/thermal/thermal_thresholds.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `drivers/thermal/thermal_trip.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 5, 0 | 0 of 5 | not entered | - |
| `drivers/tty/hvc/hvc_console.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 26, 0 | 1 of 26 | - | - |
| `drivers/tty/hvc/hvc_irq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 0 of 4 | not entered | - |
| `drivers/tty/hvc/hvc_xen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 19, 0 | 2 of 19 | - | - |
| `drivers/tty/n_null.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 4, 0 | 1 of 4 | same, 1 call | 4 of 4 held, judged on the previous kernel |
| `drivers/tty/n_tty.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3`, `b4-21`, `b4-three` | 32, 0 | 6 of 32 | same, 12 calls | 75 of 75 held, judged on the previous kernel |
| `drivers/tty/pty.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 22, 0 | 2 of 22 | not compared | 32 of 32 held, judged on the previous kernel |
| `drivers/tty/serial/8250/8250_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `alp-4`, `alp-3`, `b-3`, `alp-2`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 24, 0 | 13 of 24 | not compared | 30 of 30 held, judged on the previous kernel; of this one 23 of 23 with a signature |
| `drivers/tty/serial/8250/8250_dma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 11, 0 | 0 of 11 | not entered | - |
| `drivers/tty/serial/8250/8250_early.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-3` | 6, 0 | 0 of 6 | not entered | 8 of 8 held, judged on the previous kernel |
| `drivers/tty/serial/8250/8250_exar.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 30, 0 | 1 of 30 | - | - |
| `drivers/tty/serial/8250/8250_mxpcie.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 14, 0 | 1 of 14 | - | - |
| `drivers/tty/serial/8250/8250_pci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 71, 0 | 1 of 71 | - | - |
| `drivers/tty/serial/8250/8250_pcilib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 0 of 2 | not entered | - |
| `drivers/tty/serial/8250/8250_pericom.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 1 of 5 | not compared | - |
| `drivers/tty/serial/8250/8250_platform.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 9, 0 | 3 of 9 | same, 4 calls | 11 of 11 held, judged on the previous kernel |
| `drivers/tty/serial/8250/8250_pnp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 1 of 7 | - | - |
| `drivers/tty/serial/8250/8250_port.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16`, `b4-21`, `b4-three` | 88, 0 | 32 of 88 | same, 33,883 calls | 137 of 137 held, judged on the previous kernel; of this one 76 of 79 with a signature |
| `drivers/tty/serial/8250/8250_rsa.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552` | 8, 0 | 4 of 8 | same, 7 calls | - |
| `drivers/tty/serial/earlycon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 8, 0 | 2 of 8 | same, 2 calls | 8 of 8 held, judged on the previous kernel |
| `drivers/tty/serial/serial_base_bus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 12, 0 | 7 of 12 | same, 21 calls | 12 of 12 held, judged on the previous kernel |
| `drivers/tty/serial/serial_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 87, 0 | 28 of 87 | same, 7,869 calls | 114 of 114 held, judged on the previous kernel; of this one 65 of 68 with a signature |
| `drivers/tty/serial/serial_ctrl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 6, 0 | 3 of 6 | differs in `alp-8`, 1 call | 6 of 6 held, judged on the previous kernel |
| `drivers/tty/serial/serial_port.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `alp-4`, `alp-3`, `b-3`, `alp-2` | 14, 0 | 7 of 14 | not compared | 15 of 15 held, judged on the previous kernel |
| `drivers/tty/sysrq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552` | 40, 0 | 4 of 40 | same, 3 calls | - |
| `drivers/tty/tty_audit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 2 of 6 | - | - |
| `drivers/tty/tty_baudrate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 3 of 4 | same, 9 calls | 4 of 4 held, judged on the previous kernel |
| `drivers/tty/tty_buffer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 20, 0 | 1 of 20 | same, 17 calls | 26 of 26 held, judged on the previous kernel |
| `drivers/tty/tty_io.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `b4-21`, `b4-three` | 90, 0 | 24 of 90 | same, 470 calls | 113 of 113 held, judged on the previous kernel |
| `drivers/tty/tty_ioctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4` | 24, 0 | 10 of 24 | same, 35 calls | 27 of 28 held, judged on the previous kernel |
| `drivers/tty/tty_jobctrl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 13, 0 | 5 of 13 | not compared | 19 of 19 held, judged on the previous kernel |
| `drivers/tty/tty_ldisc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 27, 0 | 9 of 27 | same, 25 calls | 36 of 36 held, judged on the previous kernel |
| `drivers/tty/tty_ldsem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `alp-4`, `alp-3`, `b-3`, `alp-2` | 7, 0 | 6 of 7 | not compared | 15 of 15 held, judged on the previous kernel |
| `drivers/tty/tty_mutex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 6, 0 | 5 of 6 | same, 2 calls | 6 of 6 held, judged on the previous kernel |
| `drivers/tty/tty_port.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 29, 0 | 9 of 29 | same, 141 calls | 33 of 33 held, judged on the previous kernel |
| `drivers/tty/vt/consolemap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368` | 20, 0 | 5 of 20 | same, 3 calls | 22 of 25 held, judged on the previous kernel |
| `drivers/tty/vt/keyboard.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 80, 0 | 4 of 80 | same, 2 calls | 103 of 103 held, judged on the previous kernel |
| `drivers/tty/vt/selection.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 6, 0 | 1 of 6 | same, 2 calls | 15 of 15 held, judged on the previous kernel |
| `drivers/tty/vt/ucs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 0 of 3 | not entered | 8 of 8 held |
| `drivers/tty/vt/vc_screen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 12, 0 | 1 of 12 | same, 1 call | 21 of 21 held, judged on the previous kernel |
| `drivers/tty/vt/vt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-5` | 108, 0 | 16 of 108 | same, 131 calls | 169 of 176 held, judged on the previous kernel |
| `drivers/tty/vt/vt_ioctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-5` | 19, 0 | 1 of 19 | same, 1 call | 25 of 25 held, judged on the previous kernel |
| `drivers/usb/host/pci-quirks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 17, 0 | 0 of 17 | - | - |
| `drivers/video/aperture.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 7, 0 | 0 of 7 | - | - |
| `drivers/video/cmdline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | not entered | - |
| `drivers/video/console/dummycon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 10, 0 | 5 of 10 | same, 30 calls | 10 of 10 held, judged on the previous kernel |
| `drivers/video/console/vgacon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `b-2` | 24, 0 | 2 of 24 | same, 2 calls | 31 of 31 held, judged on the previous kernel |
| `drivers/video/display_timing.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/video/fbdev/core/fb_notify.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 0 of 3 | - | - |
| `drivers/video/hdmi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 27, 0 | 0 of 27 | - | - |
| `drivers/video/nomodeset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/video/screen_info_generic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 2 of 4 | - | - |
| `drivers/video/screen_info_pci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 2 of 4 | not compared | - |
| `drivers/video/videomode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/virt/coco/guest/tsm-mr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 31, 0 | 0 of 28 | - | - |
| `drivers/virt/vmgenid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 1 of 6 | - | - |
| `drivers/virtio/virtio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552` | 33, 0 | 10 of 33 | same, 27 calls | - |
| `drivers/virtio/virtio_anchor.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 2, 0 | 1 of 2 | same, 1 call | - |
| `drivers/virtio/virtio_mmio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368` | 27, 0 | 14 of 27 | same, 107 calls | - |
| `drivers/virtio/virtio_pci_admin_legacy_io.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 8, 0 | 0 of 8 | - | - |
| `drivers/virtio/virtio_pci_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 28, 0 | 1 of 28 | not compared | - |
| `drivers/virtio/virtio_pci_legacy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | - | - |
| `drivers/virtio/virtio_pci_legacy_dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 12, 0 | 0 of 12 | - | - |
| `drivers/virtio/virtio_pci_modern.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 30, 0 | 0 of 30 | - | - |
| `drivers/virtio/virtio_pci_modern_dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 23, 0 | 0 of 23 | - | - |
| `drivers/virtio/virtio_ring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368` | 72, 0 | 26 of 72 | same, 710 calls | - |
| `drivers/watchdog/watchdog_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 35, 0 | 2 of 31 | not compared | - |
| `drivers/watchdog/watchdog_dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 38, 0 | 1 of 38 | - | - |
| `drivers/xen/acpi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | not entered | - |
| `drivers/xen/balloon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 2 of 13 | - | - |
| `drivers/xen/biomerge.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/xen/cpu_hotplug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 1 of 5 | - | - |
| `drivers/xen/dbgp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | - | - |
| `drivers/xen/efi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 0 of 15 | - | - |
| `drivers/xen/events/events_2l.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 0 of 13 | - | - |
| `drivers/xen/events/events_base.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 76, 0 | 0 of 76 | - | - |
| `drivers/xen/events/events_fifo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 16, 0 | 0 of 16 | not entered | - |
| `drivers/xen/features.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `drivers/xen/grant-dma-ops.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/xen/grant-table.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 58, 0 | 1 of 58 | - | - |
| `drivers/xen/manage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 1 of 10 | - | - |
| `drivers/xen/mem-reservation.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/xen/pci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 1 of 6 | - | - |
| `drivers/xen/pcpu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 1 of 10 | - | - |
| `drivers/xen/platform-pci.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 1 of 5 | not compared | - |
| `drivers/xen/privcmd-buf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers/xen/privcmd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 19, 0 | 1 of 19 | - | - |
| `drivers/xen/swiotlb-xen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 0 of 15 | - | - |
| `drivers/xen/sys-hypervisor.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 25, 0 | 2 of 25 | - | - |
| `drivers/xen/time.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/xen/xen-acpi-pad.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | - | - |
| `drivers/xen/xen-balloon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `drivers/xen/xenbus/xenbus_client.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 29, 0 | 0 of 29 | not entered | - |
| `drivers/xen/xenbus/xenbus_comms.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `drivers/xen/xenbus/xenbus_dev_backend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 1 of 4 | - | - |
| `drivers/xen/xenbus/xenbus_dev_frontend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 14, 0 | 1 of 14 | - | - |
| `drivers/xen/xenbus/xenbus_probe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 36, 0 | 3 of 36 | - | - |
| `drivers/xen/xenbus/xenbus_probe_backend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 13, 0 | 1 of 13 | - | - |
| `drivers/xen/xenbus/xenbus_probe_frontend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 20, 0 | 2 of 20 | - | - |
| `drivers/xen/xenbus/xenbus_xs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 27, 0 | 0 of 27 | - | - |
| `drivers/xen/xenfs/super.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 1 of 6 | not compared | - |
| `drivers/xen/xenfs/xenstored.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `drivers/xen/xlate_mmu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `drivers__block__virtio_blk` | `b4-773`, `b4-552` | 31, 0 | 15 of 31 | same, 228 calls | - |
| `fs/aio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 64, 0 | 5 of 64 | same, 3 calls | - |
| `fs/anon_inodes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-5` | 12, 0 | 2 of 12 | same, 2 calls | 12 of 13 held, judged on the previous kernel |
| `fs/attr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-5` | 9, 0 | 7 of 9 | same, 302 calls | 10 of 10 held, judged on the previous kernel |
| `fs/backing-file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 12, 0 | 1 of 12 | - | - |
| `fs/bad_inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 25, 0 | 1 of 25 | same, 9 calls | 25 of 25 held, judged on the previous kernel |
| `fs/binfmt_elf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 6, 0 | 3 of 6 | same, 1 call | - |
| `fs/binfmt_script.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 3, 0 | 2 of 3 | same, 2 calls | - |
| `fs/bpf_fs_kfuncs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 16, 0 | 1 of 16 | - | - |
| `fs/buffer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368` | 75, 0 | 44 of 75 | same, 14,945 calls | - |
| `fs/char_dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4` | 23, 0 | 13 of 23 | same, 162 calls | 28 of 28 held, judged on the previous kernel |
| `fs/compat_binfmt_elf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | - | - |
| `fs/coredump.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552` | 29, 0 | 1 of 28 | same, 1 call | - |
| `fs/crypto/block.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | - | - |
| `fs/crypto/crypto.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | not compared | - |
| `fs/crypto/fname.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | - | - |
| `fs/crypto/hkdf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `fs/crypto/hooks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 0 of 12 | - | - |
| `fs/crypto/keyring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 2 of 28 | - | - |
| `fs/crypto/keysetup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `fs/crypto/keysetup_v1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 0 of 5 | - | - |
| `fs/crypto/policy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 19, 0 | 0 of 19 | - | - |
| `fs/d_path.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 12, 0 | 7 of 12 | not compared | 20 of 20 held, judged on the previous kernel |
| `fs/dcache.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `a-arch`, `a-mm`, `a-sched`, `a-fs` | 93, 0 | 58 of 93 | same, 2,653 calls | 118 of 123 held, judged on the previous kernel |
| `fs/debugfs/file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 102, 0 | 3 of 102 | - | - |
| `fs/debugfs/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 30, 0 | 16 of 30 | - | - |
| `fs/devpts/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 17, 0 | 7 of 17 | same, 1 call | 21 of 21 held, judged on the previous kernel |
| `fs/direct-io.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 9, 0 | 1 of 9 | - | - |
| `fs/drop_caches.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 3, 0 | 1 of 3 | same, 1 call | - |
| `fs/eventfd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 17, 0 | 0 of 17 | not entered | - |
| `fs/eventpoll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 47, 0 | 1 of 47 | not compared | - |
| `fs/exec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 39, 0 | 29 of 39 | same, 123 calls | 61 of 61 held, judged on the previous kernel |
| `fs/exportfs/expfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 8, 0 | 0 of 8 | not entered | - |
| `fs/failfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 13, 0 | 4 of 13 | same, 4 calls | 13 of 13 held, judged on the previous kernel |
| `fs/fcntl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `alp-4`, `alp-3`, `alp-2` | 26, 0 | 8 of 26 | same, 1 call | 35 of 35 held, judged on the previous kernel |
| `fs/fhandle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 9, 0 | 0 of 9 | not entered | - |
| `fs/file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368` | 53, 0 | 30 of 53 | same, 297 calls | 62 of 71 held, judged on the previous kernel |
| `fs/file_attr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 17, 0 | 0 of 17 | not entered | 19 of 19 held, judged on the previous kernel |
| `fs/file_table.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-4` | 27, 0 | 19 of 27 | same, 2 calls | 27 of 28 held, judged on the previous kernel |
| `fs/filesystems.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 10, 0 | 7 of 10 | same, 80 calls | 9 of 9 held, judged on the previous kernel |
| `fs/fs-writeback.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-5` | 245, 0 | 34 of 213 | same, 2,690 calls | 67 of 67 held, judged on the previous kernel |
| `fs/fs_context.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 17, 0 | 11 of 17 | same, 133 calls | 19 of 19 held, judged on the previous kernel |
| `fs/fs_dirent.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 3 of 3 | same, 11 calls | 3 of 3 held, judged on the previous kernel |
| `fs/fs_parser.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 14, 0 | 5 of 14 | same, 50 calls | 18 of 18 held, judged on the previous kernel |
| `fs/fs_pin.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 6, 0 | 0 of 6 | not entered | 6 of 6 held, judged on the previous kernel |
| `fs/fs_struct.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 10, 0 | 6 of 10 | same, 217 calls | 12 of 12 held, judged on the previous kernel |
| `fs/fserror.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 5, 0 | 3 of 5 | same, 12 calls | 8 of 8 held, judged on the previous kernel |
| `fs/fsopen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 12, 0 | 0 of 12 | not entered | 17 of 17 held, judged on the previous kernel |
| `fs/hugetlbfs/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 69, 0 | 8 of 64 | - | - |
| `fs/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 18, 0 | 12 of 18 | same, 23 calls | 17 of 17 held, judged on the previous kernel |
| `fs/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b-2` | 119, 0 | 49 of 115 | same, 1,364 calls | 94 of 104 held, judged on the previous kernel |
| `fs/ioctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 9, 0 | 4 of 9 | same, 9 calls | 20 of 20 held, judged on the previous kernel |
| `fs/iomap/bio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 8, 0 | 0 of 8 | not entered | - |
| `fs/iomap/buffered-io.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 32, 0 | 0 of 32 | not entered | - |
| `fs/iomap/direct-io.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 16, 0 | 1 of 16 | not compared | - |
| `fs/iomap/fiemap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 2, 0 | 0 of 2 | not entered | - |
| `fs/iomap/ioend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 13, 0 | 1 of 13 | same, 1 call | - |
| `fs/iomap/iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 0 of 4 | not entered | - |
| `fs/iomap/seek.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 2, 0 | 0 of 2 | not entered | - |
| `fs/iomap/swapfile.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 1, 0 | 0 of 1 | not entered | - |
| `fs/iomap/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 77, 0 | 0 of 63 | no function | - |
| `fs/kernel_read_file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 4, 0 | 1 of 4 | not entered | 4 of 4 held, judged on the previous kernel |
| `fs/kernfs/dir.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368` | 49, 0 | 28 of 49 | differs in `alp-8`, 1,633 calls | - |
| `fs/kernfs/file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 22, 0 | 10 of 22 | same, 161 calls | - |
| `fs/kernfs/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 14, 0 | 4 of 14 | not entered | - |
| `fs/kernfs/mount.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 18, 0 | 9 of 18 | same, 1 call | - |
| `fs/kernfs/symlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 2, 0 | 2 of 2 | same, 409 calls | - |
| `fs/libfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-5` | 90, 0 | 24 of 90 | same, 534 calls | 92 of 92 held, judged on the previous kernel |
| `fs/locks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 134, 0 | 14 of 121 | same, 73 calls | - |
| `fs/mnt_idmapping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 10, 0 | 7 of 10 | same, 4 calls | 14 of 14 held, judged on the previous kernel |
| `fs/mpage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 7, 0 | 7 of 7 | not compared | - |
| `fs/namei.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `a-arch`, `a-mm`, `a-sched`, `a-fs` | 178, 0 | 86 of 178 | same, 1,746 calls | 222 of 223 held, judged on the previous kernel |
| `fs/namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `b4-21` | 171, 0 | 72 of 171 | same, 1,700 calls | 266 of 277 held, judged on the previous kernel |
| `fs/nfs_common/common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `fs/nfs_common/nfs_ssc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 0 of 4 | not entered | - |
| `fs/nls/nls_base.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 12, 0 | 0 of 12 | - | - |
| `fs/notify/fanotify/fanotify.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5` | 12, 0 | 0 of 12 | not entered | - |
| `fs/notify/fanotify/fanotify_user.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 26, 0 | 1 of 26 | same, 1 call | - |
| `fs/notify/fdinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 3, 0 | 0 of 3 | not entered | - |
| `fs/notify/fsnotify.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 22, 0 | 6 of 21 | same, 52 calls | - |
| `fs/notify/group.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 6, 0 | 1 of 6 | not entered | - |
| `fs/notify/inotify/inotify_fsnotify.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 8, 0 | 0 of 8 | not entered | - |
| `fs/notify/inotify/inotify_user.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 20, 0 | 1 of 18 | same, 1 call | - |
| `fs/notify/mark.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 25, 0 | 2 of 25 | same, 20 calls | - |
| `fs/notify/notification.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 7, 0 | 0 of 7 | same, 1 call | - |
| `fs/nsfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 27, 0 | 3 of 27 | same, 3 calls | 26 of 28 held, judged on the previous kernel |
| `fs/nullfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-5` | 13, 0 | 4 of 13 | same, 7 calls | 13 of 13 held, judged on the previous kernel |
| `fs/open.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 100, 0 | 35 of 98 | same, 134 calls | 110 of 110 held, judged on the previous kernel |
| `fs/pidfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368` | 35, 0 | 8 of 35 | same, 557 calls | 37 of 39 held, judged on the previous kernel |
| `fs/pipe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2`, `b4-21`, `b4-three` | 46, 0 | 20 of 46 | same, 2 calls | 53 of 57 held, judged on the previous kernel |
| `fs/pnode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 9, 0 | 4 of 9 | same, 8 calls | 34 of 34 held, judged on the previous kernel |
| `fs/posix_acl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 33, 0 | 5 of 33 | same, 461 calls | - |
| `fs/proc/array.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 14, 0 | 2 of 14 | same, 32 calls | - |
| `fs/proc/base.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 117, 0 | 23 of 117 | same, 226 calls | - |
| `fs/proc/cmdline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 2, 0 | 2 of 2 | not compared | - |
| `fs/proc/consoles.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 5, 0 | 1 of 5 | same, 1 call | - |
| `fs/proc/cpuinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 2, 0 | 2 of 2 | no Rust seen, 1 call | - |
| `fs/proc/devices.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 5, 0 | 1 of 5 | same, 1 call | - |
| `fs/proc/fd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 16, 0 | 0 of 16 | not entered | - |
| `fs/proc/generic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 39, 0 | 24 of 39 | same, 205 calls | - |
| `fs/proc/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 24, 0 | 14 of 24 | same, 144 calls | - |
| `fs/proc/kmsg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552` | 5, 0 | 1 of 5 | same, 1 call | - |
| `fs/proc/loadavg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 2, 0 | 1 of 2 | not compared | - |
| `fs/proc/meminfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 2, 0 | 1 of 2 | same, 1 call | - |
| `fs/proc/namespaces.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 5, 0 | 0 of 5 | not entered | - |
| `fs/proc/page.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 6, 0 | 1 of 6 | same, 1 call | - |
| `fs/proc/proc_net.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 4 of 17 | - | - |
| `fs/proc/proc_sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368` | 36, 0 | 26 of 36 | same, 133 calls | - |
| `fs/proc/proc_tty.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 8, 0 | 2 of 8 | same, 5 calls | - |
| `fs/proc/root.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 12, 0 | 11 of 12 | same, 20 calls | - |
| `fs/proc/self.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552` | 3, 0 | 3 of 3 | same, 1 call | - |
| `fs/proc/softirqs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 2, 0 | 1 of 2 | same, 1 call | - |
| `fs/proc/stat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 3, 0 | 1 of 3 | same, 1 call | - |
| `fs/proc/task_mmu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 54, 0 | 1 of 54 | not entered | - |
| `fs/proc/thread_self.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 3, 0 | 2 of 3 | same, 2 calls | - |
| `fs/proc/uptime.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 2, 0 | 1 of 2 | same, 1 call | - |
| `fs/proc/util.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 1, 0 | 1 of 1 | same, 57 calls | - |
| `fs/proc/version.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 2, 0 | 1 of 2 | same, 1 call | - |
| `fs/proc/vmcore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 25, 0 | 3 of 25 | same, 1 call | - |
| `fs/proc_namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 11, 0 | 8 of 11 | not entered | - |
| `fs/pstore/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 22, 0 | 8 of 22 | - | - |
| `fs/pstore/platform.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 14, 0 | 2 of 14 | - | - |
| `fs/quota/dquot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 56, 0 | 13 of 56 | - | - |
| `fs/quota/kqid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `fs/quota/netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 3, 0 | 1 of 3 | - | - |
| `fs/quota/quota.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 0 of 27 | - | - |
| `fs/ramfs/file-mmu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-5` | 1, 0 | 0 of 1 | no Rust seen | 1 of 1 held, judged on the previous kernel |
| `fs/ramfs/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-5` | 14, 0 | 1 of 14 | same, 1 call | 14 of 14 held, judged on the previous kernel |
| `fs/read_write.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2`, `alp-4`, `alp-3`, `alp-2`, `b4-21`, `b4-three` | 90, 0 | 28 of 90 | not compared | 93 of 93 held, judged on the previous kernel |
| `fs/readdir.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2`, `alp-4`, `alp-3` | 17, 0 | 4 of 17 | not compared | 15 of 15 held, judged on the previous kernel |
| `fs/remap_range.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 10, 0 | 0 of 10 | not entered | 13 of 13 held, judged on the previous kernel |
| `fs/select.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-5` | 35, 0 | 9 of 35 | not entered | 38 of 38 held, judged on the previous kernel |
| `fs/seq_file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b-3` | 48, 0 | 24 of 48 | same, 1,366 calls | 49 of 49 held, judged on the previous kernel |
| `fs/signalfd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 12, 0 | 1 of 12 | same, 103 calls | - |
| `fs/splice.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `alp-4`, `alp-3`, `alp-2`, `b-5` | 42, 0 | 4 of 42 | not compared | 54 of 54 held, judged on the previous kernel |
| `fs/stack.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 2, 0 | 0 of 2 | not entered | 2 of 2 held, judged on the previous kernel |
| `fs/stat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one` | 52, 0 | 19 of 52 | same, 1,041 calls | 54 of 54 held, judged on the previous kernel |
| `fs/statfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 24, 0 | 3 of 24 | same, 2 calls | 26 of 26 held, judged on the previous kernel |
| `fs/super.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-4` | 68, 0 | 28 of 68 | same, 119 calls | 81 of 81 held, judged on the previous kernel |
| `fs/sync.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one` | 24, 0 | 4 of 22 | same, 3 calls | 27 of 27 held, judged on the previous kernel |
| `fs/sysctls.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 1, 0 | 1 of 1 | no Rust seen, 1 call | - |
| `fs/sysfs/dir.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5` | 7, 0 | 3 of 7 | same, 320 calls | - |
| `fs/sysfs/file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 31, 0 | 8 of 31 | differs in `alp-8`, 220 calls | - |
| `fs/sysfs/group.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 15, 0 | 8 of 15 | same, 710 calls | - |
| `fs/sysfs/mount.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 4, 0 | 4 of 4 | same, 1 call | - |
| `fs/sysfs/symlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 7, 0 | 4 of 7 | same, 516 calls | - |
| `fs/timerfd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 27, 0 | 1 of 27 | not entered | - |
| `fs/tracefs/event_inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 16, 0 | 2 of 16 | - | - |
| `fs/tracefs/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 35, 0 | 18 of 35 | - | - |
| `fs/unicode/utf8-core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 1 of 10 | - | - |
| `fs/unicode/utf8-norm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | not entered | - |
| `fs/utimes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 18, 0 | 1 of 18 | same, 4 calls | 18 of 18 held, judged on the previous kernel |
| `fs/verity/enable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `fs/verity/hash_algs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | - | - |
| `fs/verity/init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 42, 0 | 1 of 37 | - | - |
| `fs/verity/measure.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 6, 0 | 1 of 6 | not compared | - |
| `fs/verity/open.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 12, 0 | 1 of 12 | not compared | - |
| `fs/verity/pagecache.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | not entered | - |
| `fs/verity/read_metadata.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 4, 0 | 0 of 4 | - | - |
| `fs/verity/signature.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 1 of 3 | - | - |
| `fs/verity/verify.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `fs/xattr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368` | 83, 0 | 4 of 83 | same, 16 calls | 107 of 109 held, judged on the previous kernel |
| `fs__ext2__acl` | `b4-773`, `b4-552` | 4, 0 | 2 of 4 | same, 4 calls | - |
| `fs__ext2__balloc` | `b4-773`, `b4-552` | 14, 0 | 12 of 14 | same, 3,172 calls | - |
| `fs__ext2__dir` | `b4-773`, `b4-552` | 13, 0 | 9 of 13 | same, 44 calls | - |
| `fs__ext2__file` | `b4-773`, `b4-552` | 6, 0 | 4 of 6 | same, 30 calls | - |
| `fs__ext2__ialloc` | `b4-773`, `b4-552` | 5, 0 | 5 of 5 | same, 13 calls | - |
| `fs__ext2__inode` | `b4-773`, `b4-552`, `b4-368` | 24, 0 | 18 of 24 | same, 1,613 calls | - |
| `fs__ext2__ioctl` | `b4-773` | 3, 0 | 0 of 3 | not entered | - |
| `fs__ext2__namei` | `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 11, 0 | 6 of 11 | same, 21 calls | - |
| `fs__ext2__super` | `b4-773`, `b4-552`, `b4-368` | 31, 0 | 19 of 31 | same, 48 calls | - |
| `fs__ext2__symlink` | `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 0, 0 | - | no function | - |
| `fs__ext2__trace` | `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 0, 0 | - | no function | - |
| `fs__ext2__xattr` | `b4-773`, `b4-552` | 8, 0 | 4 of 8 | same, 7 calls | - |
| `fs__ext2__xattr_security` | `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 4, 0 | 2 of 4 | same, 4 calls | - |
| `fs__ext2__xattr_trusted` | `b4-773` | 3, 0 | 0 of 3 | not entered | - |
| `fs__ext2__xattr_user` | `b4-773` | 3, 0 | 0 of 3 | not entered | - |
| `fs__mbcache` | `b4-773`, `b4-552` | 16, 0 | 3 of 16 | same, 5 calls | - |
| `init/calibrate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 4, 0 | 1 of 4 | same, 1 call | 6 of 6 held |
| `init/do_mounts.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 22, 0 | 2 of 22 | same, 2 calls | 23 of 23 held, judged on the previous kernel; of this one 13 of 14 with a signature |
| `init/do_mounts_initrd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 4, 0 | 0 of 4 | not entered | - |
| `init/init_task.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 0, 0 | - | no function | - |
| `init/initramfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 30, 0 | 24 of 30 | same, 139 calls | - |
| `init/main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16`, `b4-21`, `b4-three` | 70, 0 | 25 of 67 | same, 266 calls | 54 of 57 held, judged on the previous kernel; of this one 17 of 28 with a signature |
| `init/noinitramfs.c` | `b-one`, `c-one` | 1, 0 | 1 of 1 | same, 1 call | 1 of 1 held |
| `init/version.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `io_uring/advise.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `io_uring/alloc_cache.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `io_uring/bpf-ops.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 13, 0 | 2 of 13 | not compared | - |
| `io_uring/bpf_filter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 6, 0 | 0 of 6 | - | - |
| `io_uring/cancel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 18, 0 | 0 of 18 | not entered | - |
| `io_uring/cmd_net.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `io_uring/epoll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `io_uring/eventfd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `io_uring/fdinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `io_uring/filetable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 8, 0 | 0 of 8 | not entered | - |
| `io_uring/fs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `io_uring/futex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 15, 0 | 0 of 15 | - | - |
| `io_uring/io-wq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 40, 0 | 1 of 40 | not compared | - |
| `io_uring/io_uring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 219, 0 | 1 of 202 | - | - |
| `io_uring/kbuf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 19, 0 | 0 of 19 | - | - |
| `io_uring/loop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `io_uring/memmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `io_uring/msg_ring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `io_uring/napi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 0 of 11 | - | - |
| `io_uring/net.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 37, 0 | 0 of 37 | - | - |
| `io_uring/nop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 2, 0 | 0 of 2 | not entered | - |
| `io_uring/notif.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `io_uring/opdef.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `io_uring/openclose.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `io_uring/poll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 0 of 17 | - | - |
| `io_uring/query.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `io_uring/register.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | - | - |
| `io_uring/rsrc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 41, 0 | 0 of 41 | - | - |
| `io_uring/rw.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 32, 0 | 0 of 32 | not entered | - |
| `io_uring/splice.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `io_uring/sqpoll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 0 of 12 | - | - |
| `io_uring/statx.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `io_uring/sync.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `io_uring/tctx.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 0 of 12 | - | - |
| `io_uring/timeout.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 19, 0 | 0 of 19 | - | - |
| `io_uring/truncate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `io_uring/tw.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 0 of 12 | not entered | - |
| `io_uring/uring_cmd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 0 of 16 | - | - |
| `io_uring/wait.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | - | - |
| `io_uring/waitid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `io_uring/xattr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `io_uring/zcrx.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 41, 0 | 0 of 41 | - | - |
| `ipc/compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `ipc/ipc_sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 11, 0 | 2 of 11 | same, 2 calls | - |
| `ipc/mq_sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | not compared | - |
| `ipc/mqueue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 49, 0 | 8 of 49 | - | - |
| `ipc/msg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 40, 0 | 1 of 40 | same, 1 call | - |
| `ipc/msgutil.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 5, 0 | 1 of 5 | same, 1 call | - |
| `ipc/namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 9, 0 | 4 of 9 | same, 3 calls | - |
| `ipc/sem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 50, 0 | 3 of 50 | same, 227 calls | - |
| `ipc/shm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 55, 0 | 3 of 55 | same, 105 calls | - |
| `ipc/syscall.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 2, 0 | 0 of 2 | no function | - |
| `ipc/util.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 24, 0 | 3 of 24 | differs in `alp-8`, 1 call | - |
| `kernel/acct.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 11, 0 | 3 of 11 | same, 207 calls | - |
| `kernel/async.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 11, 0 | 7 of 11 | same, 113 calls | 12 of 12 held, judged on the previous kernel |
| `kernel/audit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 62, 0 | 12 of 62 | - | - |
| `kernel/audit_fsnotify.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 8, 0 | 1 of 8 | - | - |
| `kernel/audit_tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 24, 0 | 1 of 24 | - | - |
| `kernel/audit_watch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 1 of 15 | - | - |
| `kernel/auditfilter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 2 of 20 | - | - |
| `kernel/auditsc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 49, 0 | 2 of 49 | differs in `alp-8`, 30 calls | - |
| `kernel/bpf/arena.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 43, 0 | 3 of 43 | - | - |
| `kernel/bpf/arraymap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 63, 0 | 0 of 63 | - | - |
| `kernel/bpf/backtrack.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `kernel/bpf/bloom_filter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `kernel/bpf/bpf_cgrp_storage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | - | - |
| `kernel/bpf/bpf_inode_storage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | - | - |
| `kernel/bpf/bpf_insn_array.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 15, 0 | 1 of 15 | - | - |
| `kernel/bpf/bpf_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 1 of 24 | differs in `alp-8`, 1 call | - |
| `kernel/bpf/bpf_local_storage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 20, 0 | 0 of 20 | - | - |
| `kernel/bpf/bpf_lru_list.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `kernel/bpf/bpf_lsm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 275, 0 | 0 of 274 | - | - |
| `kernel/bpf/bpf_lsm_proto.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `kernel/bpf/bpf_struct_ops.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 40, 0 | 1 of 40 | - | - |
| `kernel/bpf/bpf_task_storage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 1 of 10 | - | - |
| `kernel/bpf/btf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 209, 0 | 48 of 209 | - | - |
| `kernel/bpf/btf_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | not entered | - |
| `kernel/bpf/btf_relocate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `kernel/bpf/cfg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `kernel/bpf/cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 63, 0 | 4 of 63 | - | - |
| `kernel/bpf/cgroup_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 1 of 15 | - | - |
| `kernel/bpf/check_btf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `kernel/bpf/cnum.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 34, 0 | 0 of 34 | - | - |
| `kernel/bpf/const_fold.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `kernel/bpf/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 165, 0 | 19 of 154 | differs in `alp-8`, 1,531 calls | - |
| `kernel/bpf/cpumap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 16, 0 | 0 of 16 | - | - |
| `kernel/bpf/cpumask.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 29, 0 | 1 of 29 | - | - |
| `kernel/bpf/crypto.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 2 of 11 | - | - |
| `kernel/bpf/devmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 2 of 27 | - | - |
| `kernel/bpf/diagnostics.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 56, 0 | 0 of 56 | - | - |
| `kernel/bpf/disasm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `kernel/bpf/dispatcher.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `kernel/bpf/dmabuf_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 1 of 12 | not compared | - |
| `kernel/bpf/fixups.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 0 of 20 | - | - |
| `kernel/bpf/hashtab.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 111, 0 | 0 of 111 | - | - |
| `kernel/bpf/helpers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 183, 0 | 1 of 183 | - | - |
| `kernel/bpf/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 36, 0 | 9 of 36 | - | - |
| `kernel/bpf/kmem_cache_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 1 of 10 | - | - |
| `kernel/bpf/link_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | - | - |
| `kernel/bpf/liveness.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3` | 27, 0 | 0 of 27 | not entered | - |
| `kernel/bpf/local_storage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 19, 0 | 0 of 19 | not entered | - |
| `kernel/bpf/log.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 21, 0 | 0 of 21 | - | - |
| `kernel/bpf/lpm_trie.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `kernel/bpf/map_in_map.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | - | - |
| `kernel/bpf/map_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 2 of 13 | - | - |
| `kernel/bpf/memalloc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 24, 0 | 3 of 24 | not compared | - |
| `kernel/bpf/mprog.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 9, 0 | 0 of 9 | - | - |
| `kernel/bpf/net_namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 14, 0 | 2 of 14 | - | - |
| `kernel/bpf/offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 42, 0 | 1 of 42 | differs in `alp-8`, 1 call | - |
| `kernel/bpf/percpu_freelist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `kernel/bpf/prog_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | - | - |
| `kernel/bpf/queue_stack_maps.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | - | - |
| `kernel/bpf/range_tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `kernel/bpf/relo_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 0 of 13 | - | - |
| `kernel/bpf/reuseport_array.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 0 of 10 | - | - |
| `kernel/bpf/ringbuf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 23, 0 | 0 of 23 | - | - |
| `kernel/bpf/rqspinlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 1 of 12 | not compared | - |
| `kernel/bpf/stackmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 27, 0 | 0 of 27 | not entered | - |
| `kernel/bpf/states.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 1 of 13 | - | - |
| `kernel/bpf/stream.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `kernel/bpf/syscall.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 191, 0 | 2 of 191 | - | - |
| `kernel/bpf/sysfs_btf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | - | - |
| `kernel/bpf/task_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 36, 0 | 1 of 36 | - | - |
| `kernel/bpf/tcx.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 13, 0 | 0 of 13 | - | - |
| `kernel/bpf/tnum.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 0 of 27 | no function | - |
| `kernel/bpf/token.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `kernel/bpf/trampoline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 42, 0 | 1 of 42 | - | - |
| `kernel/bpf/verifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 277, 0 | 2 of 277 | - | - |
| `kernel/capability.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 19, 0 | 4 of 19 | same, 103 calls | 5 of 5 held, judged on the previous kernel |
| `kernel/cgroup/cgroup-v1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 37, 0 | 3 of 37 | - | - |
| `kernel/cgroup/cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 255, 0 | 36 of 239 | - | - |
| `kernel/cgroup/cpuset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 81, 0 | 10 of 81 | - | - |
| `kernel/cgroup/dmem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 29, 0 | 1 of 29 | same, 1 call | - |
| `kernel/cgroup/freezer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 3 of 5 | - | - |
| `kernel/cgroup/legacy_freezer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 3 of 14 | - | - |
| `kernel/cgroup/namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 2 of 6 | - | - |
| `kernel/cgroup/pids.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 3 of 13 | - | - |
| `kernel/cgroup/rstat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 6 of 12 | - | - |
| `kernel/compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `kernel/context_tracking.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 32, 0 | 10 of 30 | not entered | - |
| `kernel/cpu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 114, 0 | 32 of 111 | differs in `alp-8`, 596 calls | 24 of 24 held, judged on the previous kernel |
| `kernel/crash_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 21, 0 | 2 of 21 | - | - |
| `kernel/crash_reserve.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 3 of 10 | - | - |
| `kernel/cred.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 16, 0 | 11 of 16 | same, 761 calls | 17 of 17 held, judged on the previous kernel |
| `kernel/delayacct.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 20, 0 | 2 of 20 | - | - |
| `kernel/dma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 4 | - | - |
| `kernel/dma/direct.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-4` | 24, 0 | 1 of 24 | same, 2 calls | 32 of 32 held, judged on the previous kernel |
| `kernel/dma/dummy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `kernel/dma/mapping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 147, 0 | 2 of 131 | not compared | 52 of 52 held, judged on the previous kernel |
| `kernel/dma/ops_helpers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `kernel/dma/pool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 4 of 10 | - | - |
| `kernel/dma/remap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4` | 5, 0 | 0 of 5 | not entered | 4 of 4 held, judged on the previous kernel |
| `kernel/dma/swiotlb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 46, 0 | 5 of 43 | same, 123 calls | 42 of 42 held, judged on the previous kernel |
| `kernel/elfcorehdr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `kernel/entry/common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 7, 0 | 6 of 6 | same, 4 calls | 5 of 5 held, judged on the previous kernel |
| `kernel/entry/syscall-common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 21, 0 | 2 of 19 | no Rust seen | 2 of 2 held, judged on the previous kernel |
| `kernel/entry/syscall_user_dispatch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | not compared | - |
| `kernel/entry/virt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `kernel/events/callchain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 8, 0 | 1 of 8 | same, 1 call | 13 of 14 held, judged on the previous kernel |
| `kernel/events/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 303, 0 | 61 of 298 | same, 654 calls | 502 of 519 held, judged on the previous kernel |
| `kernel/events/hw_breakpoint.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 23, 0 | 2 of 23 | same, 417 calls | 42 of 43 held, judged on the previous kernel |
| `kernel/events/ring_buffer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 20, 0 | 0 of 20 | not entered | 29 of 30 held, judged on the previous kernel |
| `kernel/events/uprobes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 51, 0 | 10 of 51 | - | - |
| `kernel/exec_domain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-5` | 4, 0 | 1 of 4 | same, 1 call | 3 of 3 held, judged on the previous kernel |
| `kernel/exec_state.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 9, 0 | 9 of 9 | same, 1 call | 9 of 9 held, judged on the previous kernel |
| `kernel/exit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 38, 0 | 20 of 38 | same, 524 calls | 60 of 60 held, judged on the previous kernel |
| `kernel/extable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 7, 0 | 5 of 7 | same, 605 calls | 7 of 7 held, judged on the previous kernel |
| `kernel/fork.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b4-21` | 109, 0 | 55 of 102 | same, 1,185 calls | 109 of 110 held, judged on the previous kernel |
| `kernel/freezer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | - | - |
| `kernel/futex/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 32, 0 | 9 of 32 | same, 232 calls | - |
| `kernel/futex/pi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 13, 0 | 0 of 13 | not entered | - |
| `kernel/futex/requeue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 4, 0 | 0 of 4 | not entered | - |
| `kernel/futex/syscalls.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 27, 0 | 0 of 27 | not entered | - |
| `kernel/futex/waitwake.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `b4-21`, `b4-three` | 13, 0 | 0 of 13 | not entered | - |
| `kernel/groups.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 15, 0 | 1 of 15 | not entered | - |
| `kernel/iomem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `alp-4`, `alp-3`, `b-3`, `alp-2` | 7, 0 | 0 of 7 | not entered | 8 of 8 held, judged on the previous kernel |
| `kernel/irq/affinity.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `kernel/irq/autoprobe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 3, 0 | 0 of 3 | not entered | 3 of 3 held, judged on the previous kernel |
| `kernel/irq/chip.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 61, 0 | 11 of 61 | same, 148 calls | 71 of 71 held, judged on the previous kernel |
| `kernel/irq/cpuhotplug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `kernel/irq/devres.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 9, 0 | 0 of 9 | not entered | 12 of 12 held, judged on the previous kernel |
| `kernel/irq/dummychip.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 3, 0 | 0 of 3 | not entered | 3 of 3 held, judged on the previous kernel |
| `kernel/irq/handle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 8, 0 | 2 of 8 | same, 172 calls | 9 of 9 held, judged on the previous kernel |
| `kernel/irq/irqdesc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 39, 0 | 9 of 39 | same, 161 calls | 44 of 44 held, judged on the previous kernel |
| `kernel/irq/irqdomain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 54, 0 | 6 of 54 | same, 7 calls | 78 of 78 held, judged on the previous kernel |
| `kernel/irq/kexec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2`, `alp-4`, `alp-3`, `alp-2` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `kernel/irq/manage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 68, 0 | 9 of 68 | same, 8 calls | 73 of 73 held, judged on the previous kernel |
| `kernel/irq/matrix.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 63, 0 | 4 of 52 | same, 58 calls | 18 of 18 held, judged on the previous kernel |
| `kernel/irq/migration.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | not entered | - |
| `kernel/irq/msi.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 51, 0 | 0 of 51 | - | - |
| `kernel/irq/pm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 2 of 9 | - | - |
| `kernel/irq/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323` | 30, 0 | 7 of 30 | same, 81 calls | - |
| `kernel/irq/resend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 4, 0 | 2 of 4 | same, 21 calls | 6 of 6 held, judged on the previous kernel |
| `kernel/irq/spurious.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 7, 0 | 1 of 7 | same, 86 calls | 11 of 11 held, judged on the previous kernel |
| `kernel/irq_work.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 11, 0 | 9 of 11 | same, 136 calls | 12 of 13 held, judged on the previous kernel |
| `kernel/jump_label.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 29, 0 | 15 of 29 | - | - |
| `kernel/kallsyms.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 27, 0 | 9 of 27 | differs in `alp-8`, 1,174 calls | - |
| `kernel/kcmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 6, 0 | 1 of 6 | same, 1 call | - |
| `kernel/kexec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 6, 0 | 0 of 6 | - | - |
| `kernel/kexec_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 24, 0 | 2 of 24 | - | - |
| `kernel/kprobes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3` | 84, 0 | 14 of 84 | not compared | - |
| `kernel/ksyms_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-5` | 1, 0 | 0 of 1 | not entered | 2 of 2 held, judged on the previous kernel |
| `kernel/ksysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `alp-4`, `alp-3`, `alp-2` | 14, 0 | 1 of 14 | not compared | 5 of 5 held, judged on the previous kernel |
| `kernel/kthread.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `a-arch` | 56, 0 | 32 of 56 | same, 850 calls | 63 of 64 held, judged on the previous kernel |
| `kernel/latencytop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 8, 0 | 2 of 8 | differs in `alp-8`, 30 calls | - |
| `kernel/locking/mutex.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 60, 0 | 12 of 57 | same, 10,840 calls | 39 of 39 held, judged on the previous kernel |
| `kernel/locking/osq_lock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `kernel/locking/percpu-rwsem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 9, 0 | 6 of 9 | same, 57 calls | 13 of 13 held, judged on the previous kernel |
| `kernel/locking/qrwlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `kernel/locking/qspinlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 8 | - | - |
| `kernel/locking/rtmutex_api.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 29, 0 | 2 of 29 | same, 21 calls | - |
| `kernel/locking/rwsem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 16, 0 | 10 of 16 | same, 33,382 calls | 45 of 46 held, judged on the previous kernel |
| `kernel/locking/semaphore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 13, 0 | 3 of 13 | same, 4 calls | 17 of 18 held, judged on the previous kernel |
| `kernel/locking/spinlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 36, 0 | 21 of 36 | - | - |
| `kernel/module/kallsyms.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 2 of 11 | - | - |
| `kernel/module/kmod.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 3 of 3 | - | - |
| `kernel/module/main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 129, 0 | 45 of 124 | - | - |
| `kernel/module/procfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 6 | - | - |
| `kernel/module/signing.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 4 | - | - |
| `kernel/module/strict_rwx.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 6 of 6 | - | - |
| `kernel/module/sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 4 of 8 | not compared | - |
| `kernel/module/tracking.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 1 of 8 | - | - |
| `kernel/module/tree_lookup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 5, 0 | 4 of 5 | not compared | - |
| `kernel/module/version.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 6, 0 | 3 of 6 | not compared | - |
| `kernel/module_signature.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `kernel/notifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 38, 0 | 17 of 35 | same, 121 calls | 26 of 26 held, judged on the previous kernel |
| `kernel/nscommon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `alp-4`, `alp-3`, `b-3`, `alp-2` | 6, 0 | 3 of 6 | not compared | 6 of 6 held, judged on the previous kernel |
| `kernel/nsproxy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 18, 0 | 10 of 18 | same, 456 calls | 22 of 22 held, judged on the previous kernel |
| `kernel/nstree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 16, 0 | 4 of 16 | same, 24 calls | 44 of 44 held, judged on the previous kernel |
| `kernel/padata.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 24, 0 | 2 of 24 | - | - |
| `kernel/panic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 44, 0 | 9 of 44 | same, 1,396 calls | 37 of 37 held, judged on the previous kernel; of this one 23 of 27 with a signature |
| `kernel/params.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 55, 0 | 12 of 55 | same, 676 calls | 43 of 43 held, judged on the previous kernel; of this one 36 of 36 with a signature |
| `kernel/pid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 41, 0 | 23 of 41 | same, 2,519 calls | 36 of 42 held, judged on the previous kernel |
| `kernel/pid_namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 18, 0 | 5 of 18 | same, 108 calls | - |
| `kernel/power/console.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `kernel/power/main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 54, 0 | 5 of 54 | - | - |
| `kernel/power/poweroff.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 3, 0 | 1 of 3 | differs in `alp-8`, 1 call | - |
| `kernel/power/process.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `kernel/power/qos.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 22, 0 | 3 of 22 | not entered | 15 of 15 held, judged on the previous kernel |
| `kernel/power/suspend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `kernel/printk/nbcon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 37, 0 | 21 of 37 | same, 17,723 calls | 51 of 51 held, judged on the previous kernel; of this one 28 of 28 with a signature |
| `kernel/printk/printk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 111, 0 | 37 of 110 | same, 1,238 calls | 129 of 132 held, judged on the previous kernel; of this one 69 of 72 with a signature |
| `kernel/printk/printk_ringbuffer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 17, 0 | 13 of 17 | same, 565 calls | 41 of 41 held, judged on the previous kernel; of this one 12 of 12 with a signature |
| `kernel/printk/printk_safe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 9, 0 | 6 of 9 | same, 170 calls | 9 of 9 held |
| `kernel/printk/sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 2, 0 | 1 of 2 | not compared | - |
| `kernel/profile.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 3 of 8 | - | - |
| `kernel/ptrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 26, 0 | 2 of 26 | same, 16 calls | 45 of 45 held, judged on the previous kernel |
| `kernel/range.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 6, 0 | 3 of 6 | same, 9 calls | 6 of 6 held |
| `kernel/rcu/rcu_segcblist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 27, 0 | 14 of 27 | - | - |
| `kernel/rcu/srcutiny.c` | `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 12, 0 | 4 of 12 | same, 277 calls | 14 of 14 held, judged on the previous kernel |
| `kernel/rcu/srcutree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 38, 0 | 8 of 38 | - | - |
| `kernel/rcu/sync.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 5, 0 | 5 of 5 | same, 57 calls | 6 of 6 held |
| `kernel/rcu/tiny.c` | `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 12, 0 | 7 of 12 | same, 1,831 calls | 12 of 12 held, judged on the previous kernel |
| `kernel/rcu/tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-two`, `alp-rcu-tree` | 161, 0 | 65 of 161 | same, 16,620 calls | - |
| `kernel/rcu/update.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 65, 0 | 15 of 63 | differs in `alp-8`, 24 calls | 6 of 6 held, judged on the previous kernel |
| `kernel/reboot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one` | 51, 0 | 5 of 51 | same, 5 calls | 49 of 50 held, judged on the previous kernel |
| `kernel/regset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 0 of 3 | not entered | 3 of 4 held, judged on the previous kernel |
| `kernel/resource.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b-2` | 59, 0 | 16 of 59 | same, 39 calls | 63 of 65 held, judged on the previous kernel |
| `kernel/rseq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 31, 0 | 1 of 29 | same, 1 call | - |
| `kernel/sched/build_policy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `a-sched` | 256, 0 | 77 of 253 | same, 6,435 calls | 370 of 382 held, judged on the previous kernel |
| `kernel/sched/build_utility.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `a-sched` | 336, 0 | 116 of 336 | same, 5,194 calls | 223 of 236 held, judged on the previous kernel |
| `kernel/sched/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `a-sched`, `alp-sched-core` | 536, 0 | 99 of 480 | same, 5,933 calls | 193 of 198 held, judged on the previous kernel |
| `kernel/sched/fair.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `a-sched` | 174, 0 | 74 of 173 | same, 5,875 calls | 292 of 298 held, judged on the previous kernel |
| `kernel/seccomp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 3 of 27 | differs in `alp-8`, 30 calls | - |
| `kernel/signal.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4`, `b4-21`, `b4-three` | 183, 0 | 48 of 177 | same, 679 calls | 185 of 185 held, judged on the previous kernel |
| `kernel/smp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 52, 0 | 16 of 49 | - | - |
| `kernel/smpboot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 11, 0 | 5 of 11 | same, 3 calls | 14 of 14 held, judged on the previous kernel |
| `kernel/softirq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 79, 0 | 17 of 72 | same, 701 calls | 53 of 53 held, judged on the previous kernel |
| `kernel/stacktrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 10, 0 | 3 of 10 | not entered | - |
| `kernel/static_call.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 1 of 1 | no Rust seen | 1 of 1 held, judged on the previous kernel |
| `kernel/static_call_inline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 9, 0 | 7 of 9 | same, 109 calls | 21 of 22 held, judged on the previous kernel |
| `kernel/stop_machine.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 25, 0 | 14 of 25 | differs in `alp-8`, 9 calls | - |
| `kernel/sys.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 144, 0 | 15 of 126 | same, 1 call | 109 of 109 held, judged on the previous kernel |
| `kernel/sys_ni.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 67, 0 | 0 of 67 | no Rust seen | 237 of 237 held, judged on the previous kernel |
| `kernel/sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 31, 0 | 12 of 31 | same, 1 call | 15 of 15 held, judged on the previous kernel |
| `kernel/task_work.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 6, 0 | 3 of 6 | same, 214 calls | 8 of 8 held, judged on the previous kernel |
| `kernel/taskstats.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 3 of 8 | - | - |
| `kernel/time/alarmtimer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 54, 0 | 2 of 50 | same, 1 call | 18 of 18 held, judged on the previous kernel |
| `kernel/time/clockevents.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 26, 0 | 11 of 26 | same, 99 calls | 25 of 26 held, judged on the previous kernel |
| `kernel/time/clocksource.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 32, 0 | 13 of 32 | same, 6 calls | 58 of 60 held, judged on the previous kernel |
| `kernel/time/hrtimer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 52, 0 | 29 of 52 | same, 1,081 calls | 78 of 79 held, judged on the previous kernel |
| `kernel/time/itimer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 14, 0 | 0 of 14 | not entered | - |
| `kernel/time/jiffies.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 26, 0 | 3 of 26 | same, 85 calls | 13 of 13 held, judged on the previous kernel |
| `kernel/time/namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 12, 0 | 3 of 12 | same, 3 calls | - |
| `kernel/time/namespace_vdso.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 5, 0 | 1 of 5 | not entered | - |
| `kernel/time/ntp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 12, 0 | 6 of 12 | same, 293 calls | 35 of 35 held, judged on the previous kernel |
| `kernel/time/posix-clock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 11, 0 | 0 of 11 | not entered | - |
| `kernel/time/posix-cpu-timers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 35, 0 | 6 of 35 | differs in `alp-8`, 63 calls | - |
| `kernel/time/posix-stubs.c` | `b-one`, `c-one` | 4, 0 | 0 of 4 | not entered | 13 of 13 held, judged on the previous kernel |
| `kernel/time/posix-timers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 83, 0 | 5 of 83 | same, 105 calls | - |
| `kernel/time/sleep_timeout.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 12, 0 | 4 of 12 | same, 113 calls | 12 of 12 held, judged on the previous kernel |
| `kernel/time/tick-broadcast-hrtimer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 4, 0 | 0 of 4 | not entered | - |
| `kernel/time/tick-broadcast.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 30, 0 | 8 of 30 | same, 138 calls | 27 of 27 held, judged on the previous kernel |
| `kernel/time/tick-common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 20, 0 | 8 of 20 | same, 12 calls | 17 of 17 held, judged on the previous kernel |
| `kernel/time/tick-oneshot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 6, 0 | 4 of 6 | same, 92 calls | - |
| `kernel/time/tick-sched.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323` | 50, 0 | 20 of 50 | same, 143 calls | - |
| `kernel/time/time.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-4` | 47, 0 | 7 of 47 | same, 37 calls | 43 of 43 held, judged on the previous kernel |
| `kernel/time/timeconv.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 1, 0 | 1 of 1 | same, 2 calls | 1 of 1 held |
| `kernel/time/timecounter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 3 of 3 held |
| `kernel/time/timekeeping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `alp-4`, `alp-3`, `alp-2`, `b-5` | 63, 0 | 26 of 63 | same, 2,853 calls | 104 of 106 held, judged on the previous kernel |
| `kernel/time/timekeeping_debug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | - | - |
| `kernel/time/timer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 157, 0 | 32 of 141 | same, 159 calls | 67 of 67 held, judged on the previous kernel |
| `kernel/time/timer_list.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 9, 0 | 1 of 9 | same, 1 call | 8 of 8 held, judged on the previous kernel |
| `kernel/time/timer_migration.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 104, 0 | 8 of 90 | - | - |
| `kernel/time/vsyscall.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `base-180`, `b-1` | 4, 0 | 1 of 4 | same, 3 calls | 6 of 6 held, judged on the previous kernel |
| `kernel/trace/blktrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 1, 0 | 0 of 1 | - | - |
| `kernel/trace/bpf_trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 134, 0 | 4 of 133 | - | - |
| `kernel/trace/error_report-traces.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 7 | - | - |
| `kernel/trace/pid_list.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 2 of 8 | - | - |
| `kernel/trace/power-traces.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 120, 0 | 0 of 101 | - | - |
| `kernel/trace/rethook.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 1 of 14 | - | - |
| `kernel/trace/ring_buffer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 111, 0 | 15 of 111 | - | - |
| `kernel/trace/rpm-traces.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 33, 0 | 0 of 27 | not entered | - |
| `kernel/trace/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 257, 0 | 26 of 257 | - | - |
| `kernel/trace/trace_btf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `kernel/trace/trace_clock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 1 of 5 | - | - |
| `kernel/trace/trace_dynevent.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 22, 0 | 2 of 22 | - | - |
| `kernel/trace/trace_eprobe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 25, 0 | 1 of 25 | - | - |
| `kernel/trace/trace_event_perf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `kernel/trace/trace_events.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 115, 0 | 26 of 115 | - | - |
| `kernel/trace/trace_events_filter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 2 of 27 | same, 4,035 calls | - |
| `kernel/trace/trace_events_trigger.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 64, 0 | 5 of 64 | not compared | - |
| `kernel/trace/trace_export.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `kernel/trace/trace_kprobe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 50, 0 | 3 of 50 | - | - |
| `kernel/trace/trace_nop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 3, 0 | 0 of 3 | - | - |
| `kernel/trace/trace_output.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 61, 0 | 2 of 61 | - | - |
| `kernel/trace/trace_pid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 0 of 7 | - | - |
| `kernel/trace/trace_printk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 4 of 27 | - | - |
| `kernel/trace/trace_probe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 56, 0 | 0 of 56 | not entered | - |
| `kernel/trace/trace_sched_switch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 31, 0 | 2 of 31 | - | - |
| `kernel/trace/trace_seq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 14, 0 | 0 of 14 | - | - |
| `kernel/trace/trace_stat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 0 of 10 | - | - |
| `kernel/trace/trace_syscalls.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 28, 0 | 11 of 28 | - | - |
| `kernel/trace/trace_uprobe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 36, 0 | 1 of 36 | - | - |
| `kernel/tracepoint.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 3 of 20 | - | - |
| `kernel/tsacct.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 3 of 5 | - | - |
| `kernel/ucount.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 15, 0 | 10 of 15 | differs in `alp-8`, 62 calls | 15 of 16 held, judged on the previous kernel |
| `kernel/uid16.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 45, 0 | 0 of 37 | - | - |
| `kernel/umh.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 12, 0 | 7 of 12 | same, 617 calls | 15 of 15 held, judged on the previous kernel |
| `kernel/unwind/deferred.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `alp-4`, `alp-3`, `b-3`, `alp-2` | 9, 0 | 4 of 9 | same, 329 calls | 12 of 12 held, judged on the previous kernel |
| `kernel/unwind/user.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 6 of 6 held, judged on the previous kernel |
| `kernel/up.c` | `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 1 of 4 | same, 280 calls | 4 of 4 held, judged on the previous kernel |
| `kernel/user-return-notifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `kernel/user.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 4, 0 | 2 of 4 | same, 205 calls | 10 of 10 held, judged on the previous kernel |
| `kernel/user_namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368` | 45, 0 | 10 of 45 | same, 6 calls | - |
| `kernel/utsname.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 7, 0 | 3 of 7 | same, 3 calls | - |
| `kernel/utsname_sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 3, 0 | 3 of 3 | same, 1 call | - |
| `kernel/vhost_task.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `kernel/vmcore_info.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 3 of 9 | - | - |
| `kernel/watchdog.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 40, 0 | 11 of 40 | - | - |
| `kernel/watchdog_perf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 3 of 11 | - | - |
| `kernel/workqueue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `a-sched` | 184, 0 | 73 of 180 | same, 444 calls | 218 of 224 held, judged on the previous kernel |
| `lib/argv_split.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 3 of 3 held |
| `lib/asn1_decoder.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | not compared | - |
| `lib/assoc_array.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 15, 0 | 6 of 15 | not compared | - |
| `lib/base64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 2 of 2 held |
| `lib/bcd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1`, `alp-4`, `alp-3`, `alp-2` | 2, 0 | 1 of 2 | not compared | 2 of 2 held, judged on the previous kernel |
| `lib/bitmap-str.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 6, 0 | 0 of 6 | not entered | 17 of 17 held |
| `lib/bitmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 35, 0 | 12 of 35 | same, 388 calls | 34 of 34 held, judged on the previous kernel; of this one 33 of 33 with a signature |
| `lib/bitrev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 0, 0 | - | no function | - |
| `lib/bsearch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1c` | 1, 0 | 1 of 1 | not entered | 1 of 1 held |
| `lib/bucket_locks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 2, 0 | 0 of 2 | not entered | 2 of 2 held |
| `lib/bug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 8, 0 | 1 of 8 | not entered | - |
| `lib/buildid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 12, 0 | 3 of 12 | not entered | 14 of 14 held, judged on the previous kernel |
| `lib/bust_spinlocks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1c` | 1, 0 | 0 of 1 | no Rust seen, 1 call | 1 of 1 held |
| `lib/closure.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 0 of 11 | - | - |
| `lib/clz_ctz.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 0 of 4 | no Rust seen | 4 of 4 held, judged on the previous kernel |
| `lib/clz_tab.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `lib/cmdline.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16`, `four`, `first3` | 5, 0 | 3 of 5 | same, 56 calls | 6 of 6 held; of this one 5 of 5 with a signature |
| `lib/cpu_rmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 0 of 10 | not entered | - |
| `lib/cpumask.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `lib/crc/crc-t10dif-main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 3 | - | - |
| `lib/crc/crc32-main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 7, 0 | 1 of 6 | not entered | - |
| `lib/crc/crc64-main.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 1 of 4 | - | - |
| `lib/crypto/aes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 47, 0 | 1 of 47 | - | - |
| `lib/crypto/blake2s.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 5, 0 | 4 of 5 | same, 936 calls | 6 of 6 held, judged on the previous kernel |
| `lib/crypto/chacha-block-generic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 3, 0 | 2 of 3 | same, 352 calls | 3 of 3 held |
| `lib/crypto/gf128hash.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 1 of 10 | not compared | - |
| `lib/crypto/hash_info.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `lib/crypto/md5.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `lib/crypto/memneq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 1, 0 | 1 of 1 | - | - |
| `lib/crypto/mpi/generic_mpih-add1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `lib/crypto/mpi/generic_mpih-lshift.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `lib/crypto/mpi/generic_mpih-mul1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 1 of 1 | - | - |
| `lib/crypto/mpi/generic_mpih-mul2.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `lib/crypto/mpi/generic_mpih-mul3.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | not compared | - |
| `lib/crypto/mpi/generic_mpih-rshift.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `lib/crypto/mpi/generic_mpih-sub1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `lib/crypto/mpi/mpi-add.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `lib/crypto/mpi/mpi-bit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | - | - |
| `lib/crypto/mpi/mpi-cmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 2 of 2 | - | - |
| `lib/crypto/mpi/mpi-div.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `lib/crypto/mpi/mpi-mod.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `lib/crypto/mpi/mpi-mul.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | not entered | - |
| `lib/crypto/mpi/mpi-pow.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 2, 0 | 1 of 2 | - | - |
| `lib/crypto/mpi/mpi-sub-ui.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 1, 0 | 1 of 1 | - | - |
| `lib/crypto/mpi/mpicoder.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 3 of 6 | - | - |
| `lib/crypto/mpi/mpih-cmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `lib/crypto/mpi/mpih-div.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 3, 0 | 1 of 3 | - | - |
| `lib/crypto/mpi/mpih-mul.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 6 of 7 | - | - |
| `lib/crypto/mpi/mpiutil.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 5 of 7 | - | - |
| `lib/crypto/sha1.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 21, 0 | 1 of 20 | not compared | - |
| `lib/crypto/sha256.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 34, 0 | 5 of 33 | same, 1 call | 30 of 31 held, judged on the previous kernel |
| `lib/crypto/sha512.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 1 of 27 | - | - |
| `lib/crypto/utils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 0 of 1 | - | - |
| `lib/ctype.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `alp-4`, `alp-3`, `b-3`, `alp-2`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16`, `four`, `first3` | 0, 0 | - | no function | - |
| `lib/debug_locks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1c` | 1, 0 | 0 of 1 | not entered | 1 of 1 held |
| `lib/dec_and_lock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 1 of 4 | not entered | 4 of 4 held |
| `lib/decompress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held |
| `lib/decompress_bunzip2.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5` | 6, 0 | 0 of 6 | not entered | - |
| `lib/decompress_inflate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 3, 0 | 0 of 3 | not entered | - |
| `lib/decompress_unlz4.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 1, 0 | 0 of 1 | not entered | - |
| `lib/decompress_unlzma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 13, 0 | 0 of 13 | not entered | - |
| `lib/decompress_unlzo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 2, 0 | 0 of 2 | not entered | - |
| `lib/decompress_unxz.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 1, 0 | 0 of 1 | not entered | - |
| `lib/decompress_unzstd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5` | 4, 0 | 0 of 4 | not entered | - |
| `lib/devres.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 19, 0 | 3 of 19 | same, 1 call | 19 of 19 held, judged on the previous kernel |
| `lib/dim/dim.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | not entered | - |
| `lib/dim/net_dim.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 0 of 13 | - | - |
| `lib/dim/rdma_dim.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `lib/dump_stack.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4` | 5, 0 | 0 of 5 | not entered | 6 of 6 held, judged on the previous kernel |
| `lib/dynamic_debug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552` | 24, 0 | 7 of 24 | same, 11 calls | - |
| `lib/dynamic_queue_limits.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 4 | - | - |
| `lib/earlycpio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 0 of 1 | no function | 1 of 1 held, judged on the previous kernel |
| `lib/errname.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 1, 0 | 0 of 1 | not entered | - |
| `lib/errseq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 5, 0 | 1 of 5 | not compared | 4 of 4 held |
| `lib/extable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 6, 0 | 4 of 6 | not compared | 6 of 6 held |
| `lib/find_bit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 16, 0 | 8 of 16 | same, 916 calls | 16 of 16 held, judged on the previous kernel |
| `lib/flex_proportions.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 9, 0 | 5 of 9 | not compared | 9 of 9 held, judged on the previous kernel |
| `lib/fonts/font_8x16.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `lib/fonts/font_8x8.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `lib/fonts/fonts.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `lib/fw_table.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `lib/genalloc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 27, 0 | 4 of 27 | differs in `alp-8`, 10 calls | - |
| `lib/generic-radix-tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 7, 0 | 0 of 7 | not entered | 7 of 7 held, judged on the previous kernel |
| `lib/glob.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `lib/group_cpus.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 4, 0 | 2 of 4 | same, 1 call | 1 of 1 held |
| `lib/hexdump.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16`, `four` | 5, 0 | 3 of 5 | same, 6 calls | 5 of 5 held, judged on the previous kernel; of this one 5 of 5 with a signature |
| `lib/idr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 14, 0 | 8 of 14 | same, 4,270 calls | 13 of 13 held, judged on the previous kernel |
| `lib/interval_tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `lib/iomap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 28, 0 | 1 of 28 | same, 1 call | 41 of 41 held, judged on the previous kernel |
| `lib/iomap_copy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 2 of 2 held |
| `lib/iomem_copy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 0, 0 | - | no function | - |
| `lib/iov_iter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-4` | 37, 0 | 12 of 37 | same, 1,006 calls | 72 of 72 held, judged on the previous kernel |
| `lib/irq_poll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 8, 0 | 1 of 8 | - | - |
| `lib/irq_regs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1`, `alp-4`, `alp-3`, `alp-2` | 0, 0 | - | no function | - |
| `lib/is_single_threaded.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `lib/kasprintf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1c` | 5, 0 | 4 of 5 | not compared | 3 of 3 held |
| `lib/kfifo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 26, 0 | 2 of 26 | same, 23 calls | 33 of 33 held, judged on the previous kernel |
| `lib/klist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 14, 0 | 8 of 14 | differs in `alp-8`, 110 calls | 24 of 24 held, judged on the previous kernel |
| `lib/kobject.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 35, 0 | 24 of 35 | same, 3,859 calls | 46 of 46 held, judged on the previous kernel |
| `lib/kobject_uevent.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 17, 0 | 11 of 17 | same, 2,374 calls | 9 of 9 held, judged on the previous kernel |
| `lib/kstrtox.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 27, 0 | 5 of 27 | same, 13 calls | 28 of 28 held; of this one 26 of 26 with a signature |
| `lib/list_debug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 3, 0 | 2 of 3 | - | - |
| `lib/list_sort.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1`, `alp-4`, `alp-3`, `alp-2` | 1, 0 | 0 of 1 | not entered | 3 of 3 held |
| `lib/llist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1a` | 3, 0 | 1 of 3 | not entered | 3 of 3 held |
| `lib/lockref.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 6, 0 | 5 of 6 | not compared | 6 of 6 held, judged on the previous kernel |
| `lib/logic_pio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 6, 0 | 0 of 6 | not entered | 7 of 7 held, judged on the previous kernel |
| `lib/lwq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 2 of 2 held |
| `lib/lz4/lz4_decompress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 12, 0 | 0 of 12 | not entered | - |
| `lib/lzo/lzo1x_compress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `lib/lzo/lzo1x_compress_safe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `lib/lzo/lzo1x_decompress_safe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 1, 0 | 0 of 1 | not entered | - |
| `lib/maple_tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `lib-1-37` | 100, 0 | 56 of 97 | same, 478 calls | 190 of 208 held, judged on the previous kernel |
| `lib/math/div64.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held |
| `lib/math/gcd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 2 of 2 held, judged on the previous kernel |
| `lib/math/int_log.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 2 of 2 held, judged on the previous kernel |
| `lib/math/int_pow.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `lib/math/int_sqrt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1a` | 1, 0 | 1 of 1 | same, 1 call | 1 of 1 held, judged on the previous kernel |
| `lib/math/lcm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 2 of 2 held |
| `lib/math/reciprocal_div.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1a` | 3, 0 | 1 of 3 | no function | 2 of 2 held, judged on the previous kernel |
| `lib/memcat_p.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held |
| `lib/memregion.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `lib/memweight.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 1, 0 | 0 of 1 | not entered | 1 of 1 held, judged on the previous kernel |
| `lib/min_heap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 0 of 11 | - | - |
| `lib/net_utils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `lib/nlattr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 25, 0 | 4 of 25 | - | - |
| `lib/nmi_backtrace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 3, 0 | 0 of 3 | not entered | 3 of 3 held, judged on the previous kernel |
| `lib/objpool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 5, 0 | 0 of 5 | not entered | 6 of 6 held, judged on the previous kernel |
| `lib/oid_registry.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 1 of 3 | - | - |
| `lib/once.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 5, 0 | 3 of 5 | not compared | 6 of 6 held, judged on the previous kernel |
| `lib/parser.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 9, 0 | 0 of 9 | not entered | 12 of 12 held |
| `lib/percpu-refcount.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 13, 0 | 6 of 13 | same, 5 calls | 17 of 17 held, judged on the previous kernel |
| `lib/percpu_counter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 8 of 11 | - | - |
| `lib/plist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 3, 0 | 2 of 3 | not compared | 3 of 3 held |
| `lib/radix-tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 33, 0 | 19 of 33 | same, 19,261 calls | 65 of 67 held, judged on the previous kernel |
| `lib/random32.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 3, 0 | 2 of 3 | same, 2 calls | 4 of 4 held |
| `lib/ratelimit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 2, 0 | 1 of 2 | not entered | 1 of 1 held, judged on the previous kernel |
| `lib/rbtree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 11, 0 | 7 of 11 | same, 1 call | 18 of 20 held, judged on the previous kernel |
| `lib/rcuref.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1c` | 3, 0 | 0 of 3 | not entered | 2 of 2 held, judged on the previous kernel |
| `lib/refcount.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `b-all`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 7, 0 | 2 of 7 | not compared | 6 of 6 held, judged on the previous kernel |
| `lib/rhashtable.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `lib-1-37` | 23, 0 | 8 of 23 | same, 128 calls | 39 of 43 held, judged on the previous kernel |
| `lib/sbitmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 24, 0 | 11 of 24 | same, 746 calls | - |
| `lib/scatterlist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 34, 0 | 7 of 34 | same, 269 calls | 39 of 39 held, judged on the previous kernel |
| `lib/seq_buf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 12, 0 | 1 of 12 | same, 1 call | 12 of 12 held, judged on the previous kernel |
| `lib/sg_pool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 5, 0 | 3 of 5 | same, 179 calls | - |
| `lib/siphash.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1` | 12, 0 | 2 of 12 | not compared | 12 of 12 held |
| `lib/sort.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16`, `first3` | 5, 0 | 2 of 5 | differs in `alp-8`, 13 calls | 12 of 12 held; of this one 4 of 4 with a signature |
| `lib/stackdepot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 19, 0 | 2 of 19 | same, 2 calls | - |
| `lib/string.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16`, `four` | 28, 0 | 16 of 28 | same, 10,784 calls | 29 of 29 held, judged on the previous kernel; of this one 28 of 28 with a signature |
| `lib/string_helpers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 25, 0 | 4 of 25 | same, 187 calls | 30 of 30 held, judged on the previous kernel |
| `lib/strncpy_from_user.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 1, 0 | 1 of 1 | same, 49 calls | 2 of 2 held, judged on the previous kernel |
| `lib/strnlen_user.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 1, 0 | 1 of 1 | same, 11 calls | 2 of 2 held, judged on the previous kernel |
| `lib/sys_info.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `lib-1c` | 4, 0 | 1 of 4 | same, 1 call | 3 of 3 held, judged on the previous kernel |
| `lib/syscall.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 2, 0 | 0 of 2 | not entered | 2 of 2 held, judged on the previous kernel |
| `lib/textsearch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | not entered | - |
| `lib/timerqueue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `alp-4`, `alp-3`, `alp-2`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1`, `alp-1`, `lib-1c` | 4, 0 | 1 of 4 | not compared | 6 of 6 held |
| `lib/ucs2_string.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `lib/union_find.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `lib/usercopy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 3, 0 | 2 of 3 | same, 16 calls | 3 of 3 held, judged on the previous kernel |
| `lib/uuid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `b-1` | 7, 0 | 3 of 7 | same, 3 calls | 9 of 9 held |
| `lib/vdso/datastore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `base-65`, `k3-lib-1`, `lib-1-37`, `lib-1` | 3, 0 | 3 of 3 | same, 2 calls | 3 of 3 held, judged on the previous kernel |
| `lib/vsprintf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-2`, `b-1`, `b-3`, `b-4`, `b-5`, `base-65`, `k3-lib-1`, `a-arch`, `a-mm`, `a-sched`, `a-fs`, `r15`, `r16` | 74, 0 | 36 of 74 | same, 884 calls | 85 of 85 held, judged on the previous kernel; of this one 16 of 16 with a signature |
| `lib/win_minmax.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 2, 0 | 0 of 2 | not entered | 3 of 3 held |
| `lib/xarray.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `base-180`, `base-65`, `lib-1-37` | 45, 0 | 27 of 45 | same, 9,853 calls | 73 of 73 held, judged on the previous kernel |
| `lib/xxhash.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 6, 0 | 1 of 6 | not entered | - |
| `lib/xz/xz_dec_bcj.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 6, 0 | 0 of 6 | not entered | - |
| `lib/xz/xz_dec_lzma2.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 12, 0 | 0 of 12 | not entered | - |
| `lib/xz/xz_dec_stream.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 6, 0 | 0 of 6 | not entered | - |
| `lib/xz/xz_dec_syms.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `alp-4`, `alp-3`, `alp-2` | 0, 0 | - | no function | - |
| `lib/zlib_deflate/deflate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 12, 0 | 0 of 12 | - | - |
| `lib/zlib_deflate/deflate_syms.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | no function | - |
| `lib/zlib_deflate/deftree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `lib/zlib_inflate/inffast.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 1, 0 | 0 of 1 | not entered | - |
| `lib/zlib_inflate/inflate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 8, 0 | 0 of 8 | not entered | - |
| `lib/zlib_inflate/inflate_syms.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 0, 0 | - | no function | - |
| `lib/zlib_inflate/inftrees.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 1, 0 | 0 of 1 | not entered | - |
| `lib/zlib_inflate/infutil.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 1, 0 | 0 of 1 | not entered | - |
| `lib/zstd/common/debug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `alp-4`, `alp-3`, `alp-2` | 0, 0 | - | no function | - |
| `lib/zstd/common/entropy_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 10, 0 | 0 of 10 | not entered | - |
| `lib/zstd/common/error_private.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 1, 0 | 0 of 1 | no Rust seen | - |
| `lib/zstd/common/fse_decompress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 5, 0 | 0 of 5 | not entered | - |
| `lib/zstd/common/zstd_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 6, 0 | 0 of 6 | not entered | - |
| `lib/zstd/compress/fse_compress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 11, 0 | 0 of 11 | - | - |
| `lib/zstd/compress/hist.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `lib/zstd/compress/huf_compress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 20, 0 | 0 of 20 | - | - |
| `lib/zstd/compress/zstd_compress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 150, 0 | 0 of 150 | - | - |
| `lib/zstd/compress/zstd_compress_literals.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | not entered | - |
| `lib/zstd/compress/zstd_compress_sequences.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `lib/zstd/compress/zstd_compress_superblock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `lib/zstd/compress/zstd_double_fast.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 6, 0 | 0 of 6 | - | - |
| `lib/zstd/compress/zstd_fast.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | - | - |
| `lib/zstd/compress/zstd_lazy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 89, 0 | 0 of 89 | - | - |
| `lib/zstd/compress/zstd_ldm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `lib/zstd/compress/zstd_opt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 29, 0 | 0 of 29 | - | - |
| `lib/zstd/compress/zstd_preSplit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | not entered | - |
| `lib/zstd/decompress/huf_decompress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 16, 0 | 0 of 16 | not entered | - |
| `lib/zstd/decompress/zstd_ddict.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773` | 12, 0 | 0 of 12 | not entered | - |
| `lib/zstd/decompress/zstd_decompress.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 66, 0 | 0 of 66 | not entered | - |
| `lib/zstd/decompress/zstd_decompress_block.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 16, 0 | 0 of 16 | not entered | - |
| `lib/zstd/zstd_common_module.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 0, 0 | - | no function | - |
| `lib/zstd/zstd_compress_module.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 0 of 27 | - | - |
| `lib/zstd/zstd_decompress_module.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `alp-4`, `alp-3`, `alp-2` | 17, 0 | 0 of 17 | not entered | - |
| `mm/backing-dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4` | 47, 0 | 14 of 47 | differs in `alp-8`, 2 calls | 43 of 43 held, judged on the previous kernel |
| `mm/balloon.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 1 of 10 | - | - |
| `mm/bpf_memcontrol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | - | - |
| `mm/compaction.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 124, 0 | 7 of 109 | no function | - |
| `mm/debug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-2` | 1, 0 | 0 of 1 | not entered | 4 of 4 held, judged on the previous kernel |
| `mm/dmapool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-4` | 9, 0 | 0 of 9 | not entered | 16 of 16 held, judged on the previous kernel |
| `mm/early_ioremap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 13, 0 | 6 of 13 | same, 12,674 calls | 12 of 12 held, judged on the previous kernel |
| `mm/execmem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 15, 0 | 12 of 15 | - | - |
| `mm/fadvise.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-5` | 7, 0 | 0 of 7 | not entered | 2 of 2 held, judged on the previous kernel |
| `mm/filemap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 139, 0 | 45 of 132 | same, 6,966 calls | 111 of 113 held, judged on the previous kernel |
| `mm/folio-compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-5` | 11, 0 | 1 of 11 | same, 1 call | 11 of 11 held, judged on the previous kernel |
| `mm/folio.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-5` | 61, 0 | 22 of 57 | same, 4,812 calls | 35 of 35 held, judged on the previous kernel |
| `mm/gup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368` | 40, 0 | 6 of 40 | same, 8 calls | 70 of 70 held, judged on the previous kernel |
| `mm/highmem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-5` | 0, 0 | - | no function | - |
| `mm/huge_memory.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 127, 0 | 14 of 125 | - | - |
| `mm/hugetlb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 144, 0 | 13 of 143 | - | - |
| `mm/hugetlb_cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 32, 0 | 7 of 32 | same, 1 call | - |
| `mm/hugetlb_sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 4 | - | - |
| `mm/hugetlb_sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 17, 0 | 4 of 17 | not compared | - |
| `mm/hugetlb_vmemmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 4 of 16 | - | - |
| `mm/init-mm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4` | 1, 0 | 1 of 1 | no Rust seen, 1 call | 1 of 1 held, judged on the previous kernel |
| `mm/interval_tree.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 11, 0 | 7 of 11 | same, 14 calls | 31 of 31 held, judged on the previous kernel |
| `mm/kfence/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 32, 0 | 18 of 32 | - | - |
| `mm/kfence/report.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 8, 0 | 0 of 8 | - | - |
| `mm/khugepaged.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 103, 0 | 6 of 96 | same, 1 call | - |
| `mm/ksm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 134, 0 | 4 of 125 | not compared | - |
| `mm/list_lru.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-5` | 28, 0 | 11 of 28 | same, 84 calls | 34 of 34 held, judged on the previous kernel |
| `mm/maccess.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-all`, `b-3` | 9, 0 | 2 of 9 | same, 98 calls | 9 of 9 held, judged on the previous kernel |
| `mm/madvise.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 23, 0 | 0 of 23 | not entered | - |
| `mm/mapping_dirty_helpers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `mm/memblock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `a-mm` | 88, 0 | 52 of 88 | same, 322 calls | 92 of 93 held, judged on the previous kernel |
| `mm/memcontrol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 187, 0 | 32 of 183 | - | - |
| `mm/memfd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 11, 0 | 1 of 11 | not compared | - |
| `mm/memory-tiers.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 25, 0 | 5 of 25 | - | - |
| `mm/memory.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2`, `alp-4`, `alp-3` | 112, 0 | 35 of 112 | same, 64 calls | 182 of 183 held, judged on the previous kernel |
| `mm/memory_hotplug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 55, 0 | 4 of 55 | - | - |
| `mm/mempolicy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 88, 0 | 25 of 88 | - | - |
| `mm/mempool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 25, 0 | 10 of 25 | same, 383 calls | 30 of 30 held, judged on the previous kernel |
| `mm/migrate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 33, 0 | 1 of 33 | - | - |
| `mm/mincore.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b-one`, `c-one`, `b-5` | 9, 0 | 0 of 9 | not entered | 12 of 12 held, judged on the previous kernel |
| `mm/mlock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 30, 0 | 2 of 28 | not compared | 38 of 38 held, judged on the previous kernel |
| `mm/mm_init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 51, 0 | 32 of 51 | same, 3,202 calls | 56 of 59 held, judged on the previous kernel |
| `mm/mmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 70, 0 | 32 of 68 | same, 120 calls | 55 of 55 held, judged on the previous kernel |
| `mm/mmap_lock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 35, 0 | 6 of 32 | same, 70 calls | 6 of 6 held, judged on the previous kernel |
| `mm/mmu_gather.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-4` | 17, 0 | 10 of 17 | same, 7 calls | 29 of 29 held, judged on the previous kernel |
| `mm/mmu_notifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 21, 0 | 0 of 21 | - | - |
| `mm/mmzone.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-3` | 6, 0 | 6 of 6 | same, 2,521 calls | 6 of 6 held, judged on the previous kernel |
| `mm/mprotect.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 9, 0 | 5 of 9 | same, 2 calls | 23 of 25 held, judged on the previous kernel |
| `mm/mremap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 12, 0 | 3 of 12 | not compared | 58 of 58 held, judged on the previous kernel |
| `mm/mseal.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181` | 4, 0 | 0 of 4 | not entered | 7 of 7 held, judged on the previous kernel |
| `mm/msync.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-5` | 5, 0 | 0 of 5 | not entered | 3 of 3 held, judged on the previous kernel |
| `mm/numa.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | - | - |
| `mm/numa_memblks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 18, 0 | 8 of 18 | - | - |
| `mm/oom_kill.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `base-180`, `b-1` | 92, 0 | 2 of 84 | same, 2 calls | 37 of 39 held, judged on the previous kernel |
| `mm/page-writeback.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323` | 54, 0 | 25 of 54 | same, 2,189 calls | 88 of 90 held, judged on the previous kernel |
| `mm/page_alloc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `a-mm` | 120, 0 | 57 of 120 | same, 3,810 calls | 180 of 193 held, judged on the previous kernel |
| `mm/page_counter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 1 of 10 | same, 4 calls | - |
| `mm/page_frag_cache.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one` | 4, 0 | 0 of 4 | not entered | 9 of 9 held, judged on the previous kernel |
| `mm/page_io.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 20, 0 | 0 of 20 | not entered | - |
| `mm/page_isolation.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 15, 0 | 0 of 14 | - | - |
| `mm/page_reporting.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `mm/page_vma_mapped.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-2` | 5, 0 | 0 of 5 | not entered | 5 of 5 held, judged on the previous kernel |
| `mm/pagewalk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-5` | 14, 0 | 0 of 14 | not entered | 22 of 23 held, judged on the previous kernel |
| `mm/percpu.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `a-mm`, `b4-21`, `b4-three` | 75, 0 | 26 of 70 | same, 217 calls | 65 of 74 held, judged on the previous kernel |
| `mm/pgtable-generic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 17, 0 | 4 of 17 | differs in `alp-8`, 166 calls | 11 of 11 held, judged on the previous kernel |
| `mm/process_vm_access.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 5, 0 | 0 of 5 | not entered | - |
| `mm/readahead.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-4` | 38, 0 | 6 of 34 | same, 38 calls | 18 of 18 held, judged on the previous kernel |
| `mm/rmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-5` | 75, 0 | 13 of 71 | same, 443 calls | 65 of 65 held, judged on the previous kernel |
| `mm/rodata_test.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `mm/secretmem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 13, 0 | 3 of 13 | same, 6 calls | - |
| `mm/shmem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 123, 0 | 51 of 123 | same, 1,206 calls | 18 of 18 held, judged on the previous kernel |
| `mm/show_mem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 4, 0 | 2 of 4 | same, 3 calls | 8 of 8 held, judged on the previous kernel |
| `mm/shrinker.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b4-181`, `b-3` | 10, 0 | 6 of 10 | same, 31 calls | 13 of 13 held, judged on the previous kernel |
| `mm/shuffle.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `mm/slab_common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 161, 0 | 17 of 147 | same, 450 calls | 33 of 33 held, judged on the previous kernel |
| `mm/slub.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b-one`, `c-one`, `alp-4`, `a-mm`, `alp-two`, `alp-slub` | 206, 0 | 87 of 206 | same, 409 calls | 216 of 224 held, judged on the previous kernel |
| `mm/sparse-vmemmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `b-5` | 22, 0 | 11 of 22 | same, 7 calls | 24 of 27 held, judged on the previous kernel |
| `mm/sparse.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 11, 0 | 8 of 11 | same, 2 calls | 15 of 16 held, judged on the previous kernel |
| `mm/swap_state.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 22, 0 | 4 of 22 | same, 1 call | - |
| `mm/swapfile.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368` | 63, 0 | 5 of 63 | same, 4 calls | - |
| `mm/truncate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 21, 0 | 8 of 21 | not compared | 22 of 22 held, judged on the previous kernel |
| `mm/usercopy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 5, 0 | 3 of 5 | not compared | - |
| `mm/util.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b4-323`, `b-2` | 59, 0 | 23 of 59 | same, 7,424 calls | 50 of 50 held, judged on the previous kernel |
| `mm/vma.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b-4` | 53, 0 | 40 of 53 | same, 21 calls | 92 of 92 held, judged on the previous kernel |
| `mm/vma_exec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one` | 2, 0 | 2 of 2 | same, 2 calls | 2 of 2 held, judged on the previous kernel |
| `mm/vma_init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-3` | 4, 0 | 4 of 4 | same, 10 calls | 7 of 7 held, judged on the previous kernel |
| `mm/vmalloc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b4-181`, `a-mm`, `b4-21`, `b4-three` | 125, 0 | 46 of 122 | same, 1,135 calls | 159 of 161 held, judged on the previous kernel |
| `mm/vmpressure.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 4, 0 | 1 of 4 | - | - |
| `mm/vmscan.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b4-368`, `b4-323`, `b-5` | 257, 0 | 14 of 234 | differs in `alp-8`, 6 calls | 83 of 84 held, judged on the previous kernel |
| `mm/vmstat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b-2` | 74, 0 | 20 of 74 | same, 2 calls | 3 of 3 held, judged on the previous kernel |
| `mm/workingset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one` | 10, 0 | 2 of 10 | same, 1,307 calls | 15 of 15 held, judged on the previous kernel |
| `mm/zsmalloc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 2 of 28 | - | - |
| `mm/zswap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 35, 0 | 2 of 35 | - | - |
| `net/8021q/vlan_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 18, 0 | 1 of 18 | - | - |
| `net/bpf/bpf_dummy_struct_ops.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 2 of 14 | - | - |
| `net/bpf/test_run.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 69, 0 | 1 of 67 | - | - |
| `net/compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | not entered | - |
| `net/core/bpf_ksock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 10, 0 | 1 of 10 | not compared | - |
| `net/core/bpf_sk_storage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 33, 0 | 2 of 33 | - | - |
| `net/core/datagram.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 23, 0 | 1 of 23 | - | - |
| `net/core/dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 326, 0 | 34 of 326 | - | - |
| `net/core/dev_addr_lists.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 49, 0 | 6 of 49 | - | - |
| `net/core/dev_api.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 0 of 20 | - | - |
| `net/core/dev_ioctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 13, 0 | 0 of 13 | not entered | - |
| `net/core/devmem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 20, 0 | 0 of 20 | not entered | - |
| `net/core/dst.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 21, 0 | 0 of 21 | - | - |
| `net/core/dst_cache.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `net/core/fib_notifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 3 of 10 | - | - |
| `net/core/fib_rules.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 5 of 28 | - | - |
| `net/core/filter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 282, 0 | 6 of 281 | - | - |
| `net/core/flow_dissector.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 23, 0 | 2 of 23 | - | - |
| `net/core/flow_offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 43, 0 | 0 of 43 | - | - |
| `net/core/gen_estimator.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 6, 0 | 0 of 6 | not entered | - |
| `net/core/gen_stats.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 1 of 12 | - | - |
| `net/core/gro.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 18, 0 | 3 of 18 | - | - |
| `net/core/gro_cells.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 1 of 5 | - | - |
| `net/core/gso.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/core/hotdata.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `net/core/link_watch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 1 of 10 | - | - |
| `net/core/lwt_bpf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 12, 0 | 1 of 12 | - | - |
| `net/core/lwtunnel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 1 of 13 | not compared | - |
| `net/core/neighbour.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 80, 0 | 6 of 80 | - | - |
| `net/core/net-procfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 18, 0 | 3 of 18 | - | - |
| `net/core/net-sysfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 128, 0 | 16 of 128 | - | - |
| `net/core/net-traces.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 460, 0 | 0 of 390 | - | - |
| `net/core/net_namespace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 36, 0 | 11 of 36 | - | - |
| `net/core/netclassid_cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 2 of 8 | - | - |
| `net/core/netdev-genl-gen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | no Rust seen | - |
| `net/core/netdev-genl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 36, 0 | 3 of 36 | - | - |
| `net/core/netdev_config.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `net/core/netdev_queues.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 0 of 4 | not entered | - |
| `net/core/netdev_rx_queue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 0 of 16 | - | - |
| `net/core/netdev_work.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 0 of 7 | - | - |
| `net/core/netevent.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `net/core/netpoll.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `net/core/netprio_cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 4 of 11 | - | - |
| `net/core/page_pool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 32, 0 | 2 of 32 | not compared | - |
| `net/core/page_pool_user.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 3 of 16 | - | - |
| `net/core/ptp_classifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 4 | - | - |
| `net/core/rtnetlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 117, 0 | 34 of 117 | - | - |
| `net/core/scm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 14, 0 | 0 of 14 | - | - |
| `net/core/secure_seq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `net/core/skbuff.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 174, 0 | 21 of 174 | - | - |
| `net/core/skmsg.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 34, 0 | 0 of 34 | - | - |
| `net/core/sock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 142, 0 | 19 of 142 | differs in `alp-8`, 20 calls | - |
| `net/core/sock_diag.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 18, 0 | 3 of 18 | - | - |
| `net/core/sock_map.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 61, 0 | 1 of 61 | - | - |
| `net/core/sock_reuseport.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `net/core/stream.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | - | - |
| `net/core/sysctl_net_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 16, 0 | 2 of 16 | - | - |
| `net/core/timestamping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `net/core/tso.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 8, 0 | 0 of 8 | not entered | - |
| `net/core/utils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | not entered | - |
| `net/core/xdp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 45, 0 | 5 of 45 | - | - |
| `net/devlink/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 93, 0 | 1 of 87 | - | - |
| `net/devlink/dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 48, 0 | 0 of 48 | - | - |
| `net/devlink/dpipe.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 20, 0 | 0 of 20 | - | - |
| `net/devlink/health.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 42, 0 | 0 of 42 | - | - |
| `net/devlink/linecard.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 0 of 20 | - | - |
| `net/devlink/netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 0 of 17 | - | - |
| `net/devlink/netlink_gen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | not entered | - |
| `net/devlink/param.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 21, 0 | 0 of 21 | - | - |
| `net/devlink/port.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 44, 0 | 3 of 44 | - | - |
| `net/devlink/rate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 22, 0 | 0 of 22 | - | - |
| `net/devlink/region.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 30, 0 | 0 of 30 | - | - |
| `net/devlink/resource.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 20, 0 | 0 of 20 | - | - |
| `net/devlink/sb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 26, 0 | 0 of 26 | - | - |
| `net/devlink/sh_dev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `net/devlink/trap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 44, 0 | 0 of 44 | not entered | - |
| `net/devres.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `net/dns_resolver/dns_key.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3` | 8, 0 | 1 of 8 | not compared | - |
| `net/dns_resolver/dns_query.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `net/ethernet/eth.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 24, 0 | 1 of 24 | - | - |
| `net/ethtool/bitset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 10, 0 | 0 of 10 | - | - |
| `net/ethtool/cabletest.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 0 of 11 | - | - |
| `net/ethtool/channels.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/cmis_cdb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 10, 0 | 0 of 10 | not entered | - |
| `net/ethtool/cmis_fw_update.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `net/ethtool/coalesce.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | - | - |
| `net/ethtool/common.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 1 of 28 | - | - |
| `net/ethtool/debug.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/eee.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/eeprom.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/features.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/fec.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | not entered | - |
| `net/ethtool/ioctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 84, 0 | 0 of 84 | - | - |
| `net/ethtool/linkinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/linkmodes.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/linkstate.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `net/ethtool/mm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 17, 0 | 0 of 17 | not entered | - |
| `net/ethtool/module.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `net/ethtool/mse.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `net/ethtool/netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 28, 0 | 2 of 28 | not compared | - |
| `net/ethtool/pause.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 6, 0 | 0 of 6 | not entered | - |
| `net/ethtool/phc_vclocks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `net/ethtool/phy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/plca.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 0 of 7 | - | - |
| `net/ethtool/privflags.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `net/ethtool/pse-pd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `net/ethtool/rings.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/rss.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 19, 0 | 0 of 19 | not entered | - |
| `net/ethtool/stats.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 18, 0 | 0 of 18 | - | - |
| `net/ethtool/strset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | - | - |
| `net/ethtool/tsconfig.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `net/ethtool/tsinfo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 10, 0 | 0 of 10 | - | - |
| `net/ethtool/tunnels.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 0 of 5 | - | - |
| `net/ethtool/wol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/handshake/alert.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `net/handshake/genl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | no function | - |
| `net/handshake/netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 2 of 10 | - | - |
| `net/handshake/request.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 1 of 16 | - | - |
| `net/handshake/tlshd.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 11, 0 | 0 of 11 | - | - |
| `net/handshake/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 75, 0 | 0 of 60 | - | - |
| `net/ipv4/af_inet.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 43, 0 | 8 of 43 | - | - |
| `net/ipv4/arp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3` | 37, 0 | 3 of 37 | not compared | - |
| `net/ipv4/bpf_tcp_ca.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 24, 0 | 2 of 24 | - | - |
| `net/ipv4/datagram.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | not entered | - |
| `net/ipv4/devinet.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 54, 0 | 12 of 54 | - | - |
| `net/ipv4/fib_frontend.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 37, 0 | 3 of 37 | - | - |
| `net/ipv4/fib_notifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `net/ipv4/fib_rules.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 20, 0 | 1 of 20 | - | - |
| `net/ipv4/fib_semantics.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 42, 0 | 1 of 42 | - | - |
| `net/ipv4/fib_trie.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 39, 0 | 2 of 39 | - | - |
| `net/ipv4/gre_demux.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `net/ipv4/gre_offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | not compared | - |
| `net/ipv4/icmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 37, 0 | 2 of 36 | - | - |
| `net/ipv4/igmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 64, 0 | 4 of 64 | - | - |
| `net/ipv4/inet_connection_sock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 36, 0 | 0 of 36 | - | - |
| `net/ipv4/inet_fragment.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 18, 0 | 3 of 18 | - | - |
| `net/ipv4/inet_hashtables.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 34, 0 | 2 of 34 | - | - |
| `net/ipv4/inet_timewait_sock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 11, 0 | 0 of 11 | not entered | - |
| `net/ipv4/inetpeer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 2 of 6 | - | - |
| `net/ipv4/ip_forward.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | not entered | - |
| `net/ipv4/ip_fragment.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 2 of 13 | - | - |
| `net/ipv4/ip_input.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `net/ipv4/ip_options.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 9, 0 | 0 of 9 | - | - |
| `net/ipv4/ip_output.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 33, 0 | 1 of 33 | - | - |
| `net/ipv4/ip_sockglue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 34, 0 | 0 of 34 | - | - |
| `net/ipv4/ip_tunnel_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 23, 0 | 1 of 23 | - | - |
| `net/ipv4/ipconfig.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 29, 0 | 2 of 29 | - | - |
| `net/ipv4/ipmr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 67, 0 | 4 of 67 | not compared | - |
| `net/ipv4/ipmr_base.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 1 of 15 | - | - |
| `net/ipv4/metrics.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `net/ipv4/netfilter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `net/ipv4/netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `net/ipv4/nexthop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 49, 0 | 3 of 49 | - | - |
| `net/ipv4/ping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 25, 0 | 3 of 25 | - | - |
| `net/ipv4/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 6, 0 | 2 of 6 | not compared | - |
| `net/ipv4/protocol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 2 of 4 | not compared | - |
| `net/ipv4/raw.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 30, 0 | 7 of 30 | - | - |
| `net/ipv4/route.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 75, 0 | 7 of 75 | - | - |
| `net/ipv4/syncookies.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 10, 0 | 0 of 10 | - | - |
| `net/ipv4/sysctl_net_ipv4.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 18, 0 | 3 of 18 | - | - |
| `net/ipv4/tcp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 94, 0 | 2 of 94 | - | - |
| `net/ipv4/tcp_bpf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `net/ipv4/tcp_cong.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 25, 0 | 4 of 25 | - | - |
| `net/ipv4/tcp_cubic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 8, 0 | 1 of 8 | not compared | - |
| `net/ipv4/tcp_fastopen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | - | - |
| `net/ipv4/tcp_input.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 80, 0 | 0 of 80 | - | - |
| `net/ipv4/tcp_ipv4.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 69, 0 | 5 of 69 | - | - |
| `net/ipv4/tcp_metrics.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 16, 0 | 2 of 16 | - | - |
| `net/ipv4/tcp_minisocks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 10, 0 | 0 of 10 | - | - |
| `net/ipv4/tcp_offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 1 of 12 | - | - |
| `net/ipv4/tcp_output.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 64, 0 | 1 of 64 | - | - |
| `net/ipv4/tcp_plb.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | not entered | - |
| `net/ipv4/tcp_recovery.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 5, 0 | 0 of 5 | - | - |
| `net/ipv4/tcp_timer.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 17, 0 | 0 of 17 | - | - |
| `net/ipv4/tcp_ulp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 1 of 6 | - | - |
| `net/ipv4/udp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 89, 0 | 8 of 89 | - | - |
| `net/ipv4/udp_bpf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 4 | - | - |
| `net/ipv4/udp_offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 1 of 15 | - | - |
| `net/ipv4/udp_tunnel_stub.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `net/ipv4/xfrm4_input.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | not entered | - |
| `net/ipv4/xfrm4_output.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 3, 0 | 0 of 3 | - | - |
| `net/ipv4/xfrm4_policy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 2 of 10 | - | - |
| `net/ipv4/xfrm4_protocol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `net/ipv4/xfrm4_state.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 1, 0 | 1 of 1 | - | - |
| `net/ipv6/addrconf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 118, 0 | 13 of 118 | - | - |
| `net/ipv6/addrconf_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | - | - |
| `net/ipv6/addrlabel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 5 of 15 | - | - |
| `net/ipv6/af_inet6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 4 of 20 | not compared | - |
| `net/ipv6/anycast.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 20, 0 | 2 of 20 | - | - |
| `net/ipv6/datagram.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | - | - |
| `net/ipv6/exthdrs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 16, 0 | 1 of 16 | - | - |
| `net/ipv6/exthdrs_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `net/ipv6/exthdrs_offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `net/ipv6/fib6_notifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 6, 0 | 1 of 6 | - | - |
| `net/ipv6/fib6_rules.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 19, 0 | 2 of 19 | - | - |
| `net/ipv6/icmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 22, 0 | 3 of 22 | not compared | - |
| `net/ipv6/inet6_connection_sock.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `net/ipv6/inet6_hashtables.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 0 of 11 | - | - |
| `net/ipv6/ioam6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 23, 0 | 2 of 23 | - | - |
| `net/ipv6/ip6_checksum.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `net/ipv6/ip6_fib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 52, 0 | 3 of 52 | - | - |
| `net/ipv6/ip6_flowlabel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 19, 0 | 2 of 19 | - | - |
| `net/ipv6/ip6_icmp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `net/ipv6/ip6_input.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | not entered | - |
| `net/ipv6/ip6_offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 18, 0 | 1 of 18 | - | - |
| `net/ipv6/ip6_output.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 38, 0 | 0 of 38 | - | - |
| `net/ipv6/ip6mr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 66, 0 | 4 of 66 | - | - |
| `net/ipv6/ipv6_sockglue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 0 of 17 | - | - |
| `net/ipv6/mcast.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 76, 0 | 10 of 76 | - | - |
| `net/ipv6/mcast_snoop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `net/ipv6/ndisc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 46, 0 | 5 of 46 | - | - |
| `net/ipv6/ndisc_snoop.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | not entered | - |
| `net/ipv6/netfilter.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `net/ipv6/output_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 6, 0 | 0 of 6 | - | - |
| `net/ipv6/ping.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 2 of 13 | - | - |
| `net/ipv6/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 12, 0 | 3 of 12 | - | - |
| `net/ipv6/protocol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 2 of 4 | not compared | - |
| `net/ipv6/raw.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 26, 0 | 4 of 26 | - | - |
| `net/ipv6/reassembly.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 13, 0 | 2 of 13 | - | - |
| `net/ipv6/route.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 159, 0 | 8 of 158 | not compared | - |
| `net/ipv6/rpl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 0 of 2 | - | - |
| `net/ipv6/seg6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 2 of 13 | - | - |
| `net/ipv6/syncookies.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `net/ipv6/sysctl_net_ipv6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 2 of 7 | - | - |
| `net/ipv6/tcp_ipv6.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 37, 0 | 3 of 37 | - | - |
| `net/ipv6/udp.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 42, 0 | 2 of 42 | - | - |
| `net/ipv6/udp_offload.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 1 of 5 | - | - |
| `net/ipv6/xfrm6_input.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | not entered | - |
| `net/ipv6/xfrm6_output.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `net/ipv6/xfrm6_policy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 2 of 11 | - | - |
| `net/ipv6/xfrm6_protocol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 1 of 12 | - | - |
| `net/ipv6/xfrm6_state.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | - | - |
| `net/l3mdev/l3mdev.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 10, 0 | 0 of 10 | - | - |
| `net/mptcp/bpf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 2, 0 | 1 of 2 | - | - |
| `net/mptcp/crypto.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `net/mptcp/ctrl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 25, 0 | 3 of 25 | not compared | - |
| `net/mptcp/diag.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 3, 0 | 1 of 3 | not compared | - |
| `net/mptcp/fastopen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `net/mptcp/mib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `net/mptcp/mptcp_pm_gen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `net/mptcp/options.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 0 of 12 | - | - |
| `net/mptcp/pm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 46, 0 | 2 of 46 | - | - |
| `net/mptcp/pm_kernel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 27, 0 | 2 of 27 | - | - |
| `net/mptcp/pm_netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 1 of 17 | not compared | - |
| `net/mptcp/pm_userspace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 15, 0 | 1 of 15 | not compared | - |
| `net/mptcp/protocol.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 135, 0 | 2 of 129 | - | - |
| `net/mptcp/sched.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 2 of 13 | - | - |
| `net/mptcp/sockopt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `net/mptcp/subflow.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 48, 0 | 2 of 48 | - | - |
| `net/mptcp/syncookies.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 1 of 4 | - | - |
| `net/mptcp/token.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 1 of 10 | - | - |
| `net/netfilter/core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 23, 0 | 2 of 23 | differs in `alp-8`, 2 calls | - |
| `net/netfilter/nf_bpf_link.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 15, 0 | 0 of 15 | - | - |
| `net/netfilter/nf_hooks_lwtunnel.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 2 of 5 | - | - |
| `net/netfilter/nf_log.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 23, 0 | 2 of 23 | - | - |
| `net/netfilter/nf_queue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | - | - |
| `net/netfilter/nf_sockopt.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 4, 0 | 0 of 4 | - | - |
| `net/netfilter/nfnetlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 2 of 17 | - | - |
| `net/netfilter/utils.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `net/netlink/af_netlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 80, 0 | 16 of 79 | differs in `alp-8`, 14 calls | - |
| `net/netlink/diag.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 1 of 7 | - | - |
| `net/netlink/genetlink.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 34, 0 | 7 of 34 | - | - |
| `net/netlink/policy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 9, 0 | 0 of 9 | - | - |
| `net/sched/act_api.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 40, 0 | 1 of 40 | - | - |
| `net/sched/cls_api.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 82, 0 | 2 of 82 | - | - |
| `net/sched/ematch.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 6, 0 | 0 of 6 | - | - |
| `net/sched/sch_api.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 55, 0 | 4 of 55 | - | - |
| `net/sched/sch_blackhole.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 1 of 3 | not compared | - |
| `net/sched/sch_fifo.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `net/sched/sch_frag.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 5, 0 | 0 of 5 | - | - |
| `net/sched/sch_generic.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 46, 0 | 5 of 46 | - | - |
| `net/sched/sch_mq.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `net/shaper/shaper.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 34, 0 | 1 of 34 | - | - |
| `net/shaper/shaper_nl_gen.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 0, 0 | - | - | - |
| `net/socket.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 151, 0 | 21 of 151 | - | - |
| `net/strparser/strparser.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 17, 0 | 1 of 17 | not compared | - |
| `net/sysctl_net.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 10, 0 | 7 of 10 | not compared | - |
| `net/unix/af_unix.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 75, 0 | 16 of 75 | - | - |
| `net/unix/garbage.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 1 of 11 | - | - |
| `net/unix/sysctl_net_unix.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | - | - |
| `net/unix/unix_bpf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 1 of 4 | - | - |
| `net/xdp/xdp_umem.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `net/xdp/xsk.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 41, 0 | 4 of 41 | - | - |
| `net/xdp/xsk_buff_pool.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `alp-5` | 28, 0 | 0 of 28 | not entered | - |
| `net/xdp/xsk_queue.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `net/xdp/xskmap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | - | - |
| `net/xfrm/xfrm_device.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 2, 0 | 2 of 2 | - | - |
| `net/xfrm/xfrm_hash.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | - | - |
| `net/xfrm/xfrm_input.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 2 of 10 | - | - |
| `net/xfrm/xfrm_nat_keepalive.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 3 of 9 | - | - |
| `net/xfrm/xfrm_output.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 10, 0 | 0 of 10 | - | - |
| `net/xfrm/xfrm_policy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 82, 0 | 3 of 82 | not compared | - |
| `net/xfrm/xfrm_proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 1 of 3 | - | - |
| `net/xfrm/xfrm_replay.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 8, 0 | 0 of 8 | - | - |
| `net/xfrm/xfrm_state.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 90, 0 | 2 of 90 | - | - |
| `net/xfrm/xfrm_state_bpf.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 1 of 3 | - | - |
| `net/xfrm/xfrm_sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | - | - |
| `security/apparmor/af_inet.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 11, 0 | 0 of 11 | - | - |
| `security/apparmor/af_unix.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `security/apparmor/apparmorfs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 98, 0 | 0 of 98 | not entered | - |
| `security/apparmor/audit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 9, 0 | 0 of 9 | - | - |
| `security/apparmor/capability.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `security/apparmor/crypto.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 4, 0 | 0 of 4 | - | - |
| `security/apparmor/domain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 0 of 15 | - | - |
| `security/apparmor/file.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 14, 0 | 0 of 14 | - | - |
| `security/apparmor/ipc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 3, 0 | 0 of 3 | - | - |
| `security/apparmor/label.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 47, 0 | 0 of 47 | - | - |
| `security/apparmor/lib.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 17, 0 | 0 of 17 | not entered | - |
| `security/apparmor/lsm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 107, 0 | 0 of 107 | - | - |
| `security/apparmor/match.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 0 of 12 | - | - |
| `security/apparmor/mount.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 12, 0 | 0 of 12 | - | - |
| `security/apparmor/net.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 10, 0 | 0 of 10 | - | - |
| `security/apparmor/path.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 0 of 2 | - | - |
| `security/apparmor/policy.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 28, 0 | 0 of 28 | - | - |
| `security/apparmor/policy_compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `security/apparmor/policy_ns.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | not entered | - |
| `security/apparmor/policy_unpack.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 29, 0 | 0 of 29 | - | - |
| `security/apparmor/procattr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 2, 0 | 0 of 2 | - | - |
| `security/apparmor/resource.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 4, 0 | 0 of 4 | - | - |
| `security/apparmor/secid.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 7, 0 | 0 of 7 | - | - |
| `security/apparmor/task.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 13, 0 | 0 of 13 | - | - |
| `security/bpf/hooks.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `security/commoncap.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b-one`, `c-one`, `b-all`, `b4-368`, `b-2` | 31, 0 | 8 of 30 | same, 146 calls | 42 of 42 held, judged on the previous kernel |
| `security/device_cgroup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 3 of 15 | same, 2 calls | - |
| `security/inode.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 12, 0 | 6 of 12 | - | - |
| `security/integrity/efi_secureboot.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 1, 0 | 0 of 1 | - | - |
| `security/integrity/iint.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `b4-552`, `b4-368`, `b4-323`, `b4-181`, `alp-4`, `alp-3`, `alp-2` | 4, 0 | 0 of 4 | not entered | - |
| `security/integrity/integrity_audit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 0 of 3 | - | - |
| `security/keys/compat.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 1, 0 | 0 of 1 | - | - |
| `security/keys/compat_dh.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 0 of 1 | - | - |
| `security/keys/dh.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 6, 0 | 0 of 6 | - | - |
| `security/keys/gc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 0 of 7 | not entered | - |
| `security/keys/key.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 22, 0 | 11 of 22 | - | - |
| `security/keys/keyctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 37, 0 | 0 of 37 | - | - |
| `security/keys/keyctl_pkey.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 5, 0 | 0 of 5 | - | - |
| `security/keys/keyring.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 42, 0 | 15 of 42 | - | - |
| `security/keys/permission.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 2, 0 | 1 of 2 | - | - |
| `security/keys/proc.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 1 of 9 | - | - |
| `security/keys/process_keys.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 15, 0 | 2 of 15 | - | - |
| `security/keys/request_key.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | not entered | - |
| `security/keys/request_key_auth.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 13, 0 | 0 of 13 | - | - |
| `security/keys/sysctl.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 1, 0 | 1 of 1 | - | - |
| `security/keys/user_defined.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 9, 0 | 0 of 9 | - | - |
| `security/landlock/audit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 2, 0 | 0 of 2 | - | - |
| `security/landlock/cred.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 5, 0 | 4 of 5 | same, 431 calls | - |
| `security/landlock/domain.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 14, 0 | 1 of 14 | not compared | - |
| `security/landlock/fs.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368` | 34, 0 | 19 of 34 | same, 343 calls | - |
| `security/landlock/id.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 2, 0 | 1 of 2 | same, 1 call | - |
| `security/landlock/log.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7` | 3, 0 | 0 of 3 | - | - |
| `security/landlock/net.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 7, 0 | 3 of 7 | - | - |
| `security/landlock/object.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 2, 0 | 0 of 2 | not entered | - |
| `security/landlock/ruleset.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 7, 0 | 0 of 7 | not entered | - |
| `security/landlock/setup.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 2, 0 | 2 of 2 | same, 1 call | - |
| `security/landlock/syscalls.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773` | 13, 0 | 0 of 13 | not entered | - |
| `security/landlock/task.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 8, 0 | 3 of 8 | same, 17 calls | - |
| `security/landlock/trace.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8` | 118, 0 | 0 of 104 | not entered | - |
| `security/landlock/tsync.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5` | 2, 0 | 0 of 2 | not entered | - |
| `security/lockdown/lockdown.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552` | 7, 0 | 3 of 7 | same, 2 calls | - |
| `security/lsm_audit.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 7, 0 | 0 of 7 | - | - |
| `security/lsm_init.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 20, 0 | 16 of 20 | same, 16 calls | - |
| `security/lsm_notifier.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773` | 3, 0 | 1 of 3 | no Rust seen, 1 call | - |
| `security/lsm_syscalls.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 7, 0 | 0 of 7 | not entered | - |
| `security/min_addr.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `b4-773`, `b-one`, `c-one`, `b-5` | 2, 0 | 1 of 2 | same, 1 call | 3 of 3 held |
| `security/security.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6`, `b4-773`, `alp-5`, `alp-4`, `alp-3`, `alp-2` | 1832, 0 | 90 of 266 | differs in `alp-8`, 814 calls | - |
| `security/yama/yama_lsm.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `b4-773`, `b4-552`, `b4-368`, `b4-323`, `b4-181` | 12, 0 | 4 of 12 | same, 119 calls | - |
| `sound/sound_core.c` | `alp-10`, `alp-11`, `alp-11h`, `alp-12`, `alp-12h`, `alp-9`, `alp-9b`, `alp-8`, `alp-7`, `alp-6` | 3, 0 | 1 of 3 | - | - |
<!-- /numbers -->

All 541 units of the minimal kernel stand in a kernel that boots. Which of them a boot runs, and which are only linked: `plan/UNITS.md`. A table with a line a unit, each cell with its record: `results/board/board.md` and `board.tsv` (`plan/BOARD.md`).

## The milestones

"Done" means that the exit named was reached and stands in a record.

| | what it is | state |
|---|---|---|
| **K0** | the kernel pinned, built, booted and recorded; the judge and its controls | **done** on 7.3.11. More references were added since: the first table |
| **K1** | Arbace reads every C unit; the kernel built from the C that Arbace prints back is the same | **done on 7.3.8**: 539 of 539 units, the image byte for byte the reference's (`was/7.3.8/results/k1/`). Not repeated on 7.3.11; there Arbace's preprocessor gives gcc's tokens in 539 of 539 units (`results/k4/pp-units.tsv`) |
| **K2** | the translator's core, in Arbace | in use in every kernel above. Its own tests are Arbace's and are not held here |
| **K3** | the first units of the boot's path in Rust, a planted fault refused | **done** on 7.3.8 and again on 7.3.11 (`r15`; `plan/K3.md`) |
| **K4** | `goto`, inline assembler, `lib/`, printk, the serial driver in Rust | **done** in the minimal kernel: all their units are in Rust in `b-one`, no function left to C |
| **K5** | all of the minimal kernel's C units in Rust, or each with a recorded reason | **done: all 541 whole in one kernel, `b-one`, 2026-12-27**, no function left to C (`results/k4/b-one.left.tsv` is empty). One variable, the first processor's interrupt stack, is defined by gcc, because Rust can't align it below its type. The two boots pass, and the comparison with C, call by call, shows no difference in what the older judge sees, which control instructions are not (`results/compare/b-one.tsv`, `plan/COMPARE.md`). The same units over one crate of headers, `c-one`, have been compared by the stricter judge. It was built twice, in two folders, with the same bytes. |
| **K6** | the 27 assembler files and the boot wrapper | not begun as Rust. Arbace's own assembler makes them (`plan/TOOLS.md`) |
| **K7** | Arbace's own assembler, linker and the rest build the kernel | **in part**: `native-6`, the minimal kernel with its 552 C units of 64-bit code compiled, linked and packed by Arbace, boots and is judged; gcc's are 20 units of 16-bit code. In `native-7` these are Arbace's too, and it booted, also through QEMU's BIOS (`plan/KN.md`). **Tried apart**: the usual image byte for byte, with gcc's compiler still in it. A kernel with ten units in Rust has had one step of its build done so, objtool's (`plan/TOOLS.md`) |
| **K8** | less `unsafe` | not begun |

Beside the milestones:

| | state |
|---|---|
| machine code by Arbace itself, without gcc and rustc (`plan/KN.md`) | all C units of 64-bit code of the minimal kernel in one kernel: the row `native-6` above. Against gcc's kernel 349,029 calls judged, 7 differences, each explained; this was the older judge, which doesn't compare control instructions (`results/compare/native-6.tsv`) |
| Alpine's whole configuration (`plan/ALP.md`, `plan/PROGRAMS.md`) | boots in C to the halt, and in five more boots with programs of ours. With all its units in Rust, `alp-11` and `alp-12`, and hardened, `alp-11h` and `alp-12h`, the six boots pass too. The comparison call by call was made of `alp-4` (124 units) and of an eighth of `alp-8`, and covers only the first stretch of the boot (`plan/ALP.md`). On drawn inputs, `alp-11`: of 32,103 functions that none of its own six boots enters 15,886 are held (1,502 entered by a program too; 8,014 verdicts, those on lent memory with them, rest on a test of an older kernel with the same object code), 318 held on lent memory alone, 10,202 entered by a program and 4,101 by a start of an older kernel with the same object code, 951 c2r's own, 645 neither: 403 void, 209 that gcc has only in their callers, 21 assembler text, 6 that differ and were read, 4 clean-ups of the translator, 1 without a size check, 1 not found (`plan/KHARNESS.md`) |
| Alpine's modules (`plan/MODULES-ALP.md`) | x86-64: the 25 that `alp`'s boots load, all 123 units in Rust with nothing of gcc's in them; each module's `.mod.c`, by modpost, is C. They pass `bin/boot-ko`'s five boots on `alp-11` and `alp-12`, and hardened on `alp-11h`, and two of them with two processors beside C's modules; ext4 says what C's does on six disks through a power cut. arm64: 38 modules, 169 units in Rust, do what C's do on C's kernel and on `m2n` (`bin/judge-arm64-modules`). The other modules of Alpine aren't translated |
| Arbace's own x86-64 machine (`plan/MACHINE.md`) | boots the minimal kernel, `b2`, `b3` and Alpine's configuration |
| Arbace as the only program on a kernel | has a repository of its own, the Lisp machine: https://github.com/arbace/lisp-machine. Five records stay here, of its sessions on kernels with units in Rust (`results/user/rust-*.txt`): closed, and made again by nothing here |
| arm64 (`plan/ARM64.md`) | `m2n`, the whole kernel's C in Rust: 2,121 of the 2,122 units that have code; gcc's are `lib/crc/crc64-neon` and one function of `kvm/nested`. Linked by Arbace's own linker. In an emulator it passes the ten boots, on one processor and two, against C's kernel with three programs; for them one rule of the judge was widened after the boot was seen. Wider sessions beside C's kernel showed no fault of the translation; the longest were of `m2`, the same code and data with other names for some functions. Compiled without C's protections. `m2h`, the same units with them: the ten boots, three rules more widened for it, and a short session. Its first link, with another object of one unit, went through the whole round, 101 machines more, where nine lines on four of them were read by hand. An overrun planted in a function that runs at its start is stopped with that function's name (no transcript here); the 38 modules in Rust that it loads have none. Not counted, for both: which of its functions run |
| the prompt's speed (`plan/KN.md`) | the Lisp machine's prompt answers 24 short lines in 559 ms on `alp-11` and in 553 ms on the same kernel by gcc, 1.01 times: medians of three starts each on a busy host, one processor, nothing said of other work |

## Open

- The signature of the kernel's tarball is not checked, only its SHA-256 (`plan/DECISIONS.md`, KDS2).
- `alp`'s build at another path.
- The comparison of Alpine's kernel with C, call by call, beyond the first stretch of the boot, and of a kernel later than `alp-8`; and any comparison of it by the stricter judge.
- No kernel has booted with the smaller stack frames of `plan/STACK.md`.
- `alp-12` on programs of ours, on devices but for one start, with several processors and on drawn inputs: all of that was done with earlier kernels.
- arm64's hardened kernel, `m2h`: `__request_module` with its registers cleared and its entry guarded, and the 38 modules hardened.
- For arm64's `m2n`: a count of the functions that run, a comparison call by call with a larger program and with two processors, a test on drawn inputs, a real processor. For `m2h`: any comparison call by call.
- Other programs that race, on both machines (`plan/SMP.md`).
