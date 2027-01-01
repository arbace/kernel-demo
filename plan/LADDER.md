# The ladder's driver: a batch of units, one command

`bin/ladder batch NAME ID...` (`bin/lib/ladder.py`, its header lists every step and option) takes units of vmlinux from their C to a judged
boot: printed as Rust by Arbace's c2r, compiled by the pinned rustc, their shims by the pinned gcc, put in the C objects' places, the
kernel relinked by Kbuild, booted as its reference was, each transcript judged by `bin/judge-boot`'s judge. The units are named by id
(`lib__string`), by a file (`@FILE`) or by a batch of `plan/batches.tsv` (`+lib-1`). K3's driver keeps the steps of one unit; this one adds
the batch: caches, many trials at once, the search for a culprit, the table.

`bin/ladder --ref NAME` names the reference the units stand in: `k0` (the default; K3's two command lines, `plan/K3.md`) or another that `bin/ref-NAME` recorded, `b2` now
(`plan/B2.md`). Its build is `work/VERSION/NAME/a/out`; the command line, the serial port's interrupts and the initial RAM disk come from its boot record, and every
unit's preprocessed text must have the digest `ref/units-NAME.tsv` records, or the step refuses. A text two references share is printed once.

## What is not done again

| what | taken from the cache while these are the same |
|---|---|
| a print, or a refusal | the unit's preprocessed text, its options, c2r's switches, and the translator: the digest of every namespace of Arbace's checkout that `arbace.kernel.c2r` names, directly or through another, the instruction table, the host's executable |
| an object | the Rust, the shim, the unit's gcc and objtool commands, rustc's flags, the reference build, the code of the step itself |
| a trial's verdict | every object placed, the runtime's, the reference image, kdvmm, the command lines, the reference transcripts, the judge |

**What c2r is told of a unit's options** (`bin/lib/c2ropts.py`). c2r reads some options and Alpine's commands have fifty. Until alp-10 the driver passed two of the unit's own, by hand, and left out two that c2r reads:
`-fpatchable-function-entry=16,16` and `-fzero-call-used-regs=used-gpr`, so its entries in assembly had neither the 16 bytes before them nor cleared registers, and nothing said so (found 2026-12-29, by the arm64 host's first
prints; in alp-10 it is 667 functions of 134 units). Now each option of a command is told to c2r, said to every unit alike, or left out for a reason in that file; one that is none of these stops the driver by name, and so does one
left out that c2r's own text reads. `bin/ladder options` prints the table, `--controls` four faults it must refuse. gcc's object that a print is held to is made with the very options c2r is told.
Since 2026-12-30 two more are told that were left out, for c2r reads them now: `-fno-delete-null-pointer-checks` (what gcc knows of an address), and the stack protector's with the place of its word (the entry of a variadic
function, which c2r writes itself, is guarded where gcc's function is; every other function's guard is the hardening behind rustc). Without the second no unit of Alpine's was printed by a c2r of 2026-12-29 or later: the driver
stopped by that option's name, as it should.

`--any-print` takes a unit's newest print of the very same text whatever c2r made it, so that the link and the boot of a batch can be tried while the
translator changes; the record names each print's own commit. `bin/ladder adopt DIR` takes the prints of a K3 scratch. The text a print was made from is `gcc -E`'s or `gcc -E -P`'s (the
second made here by the unit's own command, its digest in the print's record as its road); with one token changed it is refused (tried 2026-12-26). `LADDER_OBJ="WIDTH GIB LOT"` narrows the compiles' lots
(8 6 32), for a run beside others.

## The base

**On this whole page:** where a comparison with C's run is "the same", or has no difference, it was made with the older judge, which doesn't see control instructions, such as `invlpg` or a write to CR3, nor the interrupt flag (`plan/COMPARE.md`, "What the older comparison doesn't see").

`results/base-REF.tsv` is the one kernel every later lot is added to: each unit, the c2r that printed it, the SHA-256 of its Rust and the build record it booted in. `bin/ladder base BUILD.edn...` writes
it from build records whose boots the judge passes again there. `bin/ladder batch NAME --base --any-print UNIT...` takes the base's units, each with that very print and no newer one, and UNIT... beside
them; when it has booted, `bin/ladder base results/k4/build-NAME.edn` makes it the new base. A print of the base that the cache lacks is refused by name: `bin/ladder adopt DIR UNIT...` takes it from the
scratch that made it. The first, 2026-12-26 14:01 UTC: 65 units of K0, 28 from `results/k3/build-a-fs.edn` and 37 from `results/k4/build-lib-1-37.edn`.

Those 65 in one kernel (`results/k4/base-65.*`, 14:09 UTC): the judge passes both command lines, 336 of 1,481 Rust functions are entered, in 51 of the 62 units that have any in the image. 15 functions are still
in C. The comparison with C's run (`results/compare/base-65.tsv`) said NOT the same at first: 49 units are the same in 94,851 judged calls of 344 functions; the order differs in 12 places, the five
printed being lib-1's (`xa_find`); and `fs__namei` differs in one byte that `filename_init` leaves in the code of `putname`. Read in both images: it fills in a runtime constant, the same address as far
as the printed words show it, in an instruction that stands at another offset of the Rust's `putname`.
Compared again at 15:04 UTC by the comparison's new rules, each with a fault that must be found (`results/compare/base-65.tsv` is this run): **the same**, 778,602 functions entered and bytes
sent in the same order, 94,851 calls of 344 functions judged, 0 differences.

**base-180**, 19:28 UTC the same day (`results/k4/base-180.*`): these 65, the 5 new ones of `results/k3/build-a-arch.edn` and the 110 of `build-b-1.edn` in one kernel, each with the very print it had there. The
judge passes both command lines, 127 of 134 lines byte for byte and 7 in classes, 131 of 138 and 7 with the options. 890 of 3,588 Rust functions are entered, in 99 of the 167 units that have any in the
image; the table was made before the counting told apart the functions it can't watch, so its `-` holds those too. 16 functions are still in C. gcc's objects ask for 66 names the Rust doesn't, each of a
known cause (`names-known.tsv`). No fault was planted in this kernel. The comparison with C's run (`results/compare/base-180.tsv`, 21:50
UTC, the C kernel's `.data` and `.init.data` filled up as the record says): **the same**, 693,591 functions entered and bytes sent in order, 100,264 calls of 519 functions, no difference. The rules of 19:28 UTC could not
say so: they drowned in the kernel's walk over its static call sites, 208 in C and 214 here because functions are inlined in other places.

**b-all**, 21:45 UTC the same day (`results/k4/b-all.*`): those 180, the 113 new units of `results/k3/build-b-2.edn` and the 89 of `build-b-3.edn`: **382 units of K0's 541 in one kernel**, each with the print it
booted with before. Three heads of c2r are in it: 55 prints of the first, 322 of the second, 5 of the third; 29 were made from C texts shortened to what the unit's definitions reach, each held here to the digest of
that text. The judge passes both command lines, as for base-180: 127 of 134 lines byte for byte and 7 in classes, 131 of 138 and 7. 1,419 of 7,281 Rust functions are entered, in 226 of the 367 units that have any in
the image; of 23 the counting can't tell. The same 16 functions as in base-180 are still in C. gcc's objects ask for 161 names the Rust doesn't, in 83 units, each of a known cause. It was the base until b-one. The comparison with C's run (`results/compare/b-all.tsv`,
23:01 UTC): **the same**, 620,098 functions entered and bytes sent in order, 276,347 calls of 908 functions, no difference; 137 of the 382 units are not entered by this boot, so nothing is said of them. The rules of 21:55 UTC
told 4,653 differences: a page more behind `.exit.text`, two variables of one name, and other gaps of the rules; none was the Rust's.

**b-one**, 2026-12-27, 03:36 UTC (`results/k4/b-one.*`): **all 541 of K0's C units in one kernel**. 517 are whole; 24 are in part, with 81 functions left to C, each named with its cause in `b-one.left.tsv`: 49 in 8
units copy between a program and the kernel, where c2r did not yet follow the size a copy is checked against; 30 name a C symbol; 2 are the start-up code's. The prints are of five heads of c2r: 373 of one, 120,
31, 16 and 1 (kernel/sched/fair) of the others; that a later head would print the others the same is not claimed. The judge passes both command lines: 127 of 134
lines byte for byte and 7 in classes, 131 of 138 and 7. 2,361 of 12,490 Rust functions are entered, in 326 of the 521 units that have any in the image. gcc's objects ask for 173 names the Rust doesn't, in 96 units,
each of a known cause. It is the first with C's names for its static functions: 11,364, of them 306 `NAME.isra.0` and 8 `NAME.rust.0` (below). It is now the base, `results/base-k0.tsv`.
The comparison with C's run (`results/compare/b-one.tsv`, `.data` filled up): **the same**, 547,862 functions entered and bytes sent in order, 303,518 calls of 1,492 functions, no difference;
184 units are not entered by this boot, 2 are not compared, 36 show no function of theirs that could be judged. 137 arguments of 82 functions are left out of it, because the Rust doesn't read them and LLVM's callers leave their
registers unset (`b-one.args.tsv`). The run before that rule, a kernel of the same texts with every argument compared, had 17 differences, all in three such arguments: `memmap_init_range`'s `nid` and `altmap`,
`create_boot_cache`'s `usersize`.

Two faults were planted in that kernel, one at a time, as its control. The first, `&` made `|` in fs/inode's `inode_set_ctime_deleg`, was **not found**: this boot does not enter that function (`b-one.entered.tsv`), and the judge says nothing of
what isn't run. The second, two digits of lib/hexdump's table exchanged, was refused at the first boot, and the search named the unit out of 541 and the object in it; the 540 others pass.

Those two builds of the same texts, 03:17 and 03:36 UTC, had images of the same size and not the same bytes: rustc writes the folder a file was compiled in into the places its panics name. Since then the driver compiles with that folder
taken out (`--remap-path-prefix`), with a row of `bin/ladder control` for it. That a whole kernel now comes out the same twice is to be seen at the next one.

**b-one anew**, 2026-12-27, 20:43 UTC. `results/k4/b-one.*` is this kernel now; what is said above of the first b-one stands in the history. The 24 units in part were printed again, with gcc's object of the same text beside them
(`--accepted`), by three later heads of c2r (11, 12 and one: `kernel/events/core`, whose print takes 11 minutes and 6.3 GiB, the others' 1.5 to 4 and at most about 4.5). **539 units are whole, 2 in part, 2 functions are left to C**
(`b-one.left.tsv`): `rip_rel_ptr` in each of the two units of the start-up code. This is not by nature: its operand of an asm statement must be a constant, which it is where the function is part of its caller, and at each of its calls the
argument is an object's address, which Rust's asm can take, too (`sym`), when c2r prints the statement at the call. The other 517 prints are the very ones it had. An hour before, at 19:59, the same kernel stood with events/core's older print
(538 whole, 10 functions in C); the points marked * are measured on that one.
- **The same twice.** * All 541 units were compiled and the kernel linked a second time in another folder, with nothing taken from the first but the prints: vmlinux, bzImage and System.map have the same bytes (131fa70a17…, edd7e56957…, c506cc64bd…). The kernel with the new events/core was linked twice
  from the same objects, with the same bytes (6d17ff6518…, 5598239e25…, 22457fb2cb…).
- Both command lines pass the judge, 127 of 134 lines byte for byte and 131 of 138, 7 in classes each. 2,368 of 12,500 Rust functions are entered, in another run 2,369: a timer decides over one or two.
- **The comparison with C's run**: **the same**, 553,081 functions entered and bytes sent in order, 303,517 calls of 1,491 functions, no difference; 138 arguments of 83 functions are left out as unread. Held by the trees of calls *
  (`UNITS=`, `plan/COMPARE.md`), too: 551,657 events, 298,607 calls of 1,490 functions, no difference.
- **No trap is left in an object** where a call of an assertion was left out. The checks of a copy: every object makes those that gcc's makes, at run time; each of the 24 calls the copying functions as often as gcc's, but `vt_do_diacrit` (keyboard), where LLVM made one call of two,
  each way with its own size. Of three sizes c2r says that gcc may know them and it doesn't (`b-one.lost.tsv`); gcc's object makes no check there that the Rust lacks.
- **It can panic at 5 more places** (`plan/panics.tsv`), all in functions that were C before: four divisions, where C's divides by zero and stops, too, and a call by a pointer.
- **Three faults planted in it** *, one at a time, picked, not drawn (`results/faults.tsv`): two digits of lib/hexdump's table and a comparison in `build_all_zonelists` were refused by the boot; `&&` made `||` in fs/namespace's `sb_prepare_remount_readonly`
  was found neither by the boot nor by the comparison: nothing is mounted again read-only in this boot, and neither says anything of what isn't run.
  K0 has no initrd and runs no program, so no boot of K0 can. B4 has one now, `remount` (`init/reach-remount.c`), which finds the same fault: see below.
- Its random numbers' seed at the start is weaker than Alpine's kernel's: both are built without gcc's plugin latent_entropy, the C reference as well (`:entropy` in the build record).

**b-one, all 541 whole**, 2026-12-27, 23:19 UTC. `results/k4/b-one.*` is this kernel now: the first here in which every C unit is Rust and **no function of a unit is C** (13,134 functions are rustc's, none gcc's). Three units are new,
printed by a later c2r: the start-up code's `gdt_idt` and `map_kernel`, where `rip_rel_ptr` is printed at each call now, and `kernel/irq_64`. The other 538 are the prints it had.
- **irq_64 was wrong until now, and nothing in this kernel had said so.** C lowers the alignment of the interrupt stacks to a page, below their type's 16 KiB. Rust can't lower a type's alignment, and the earlier print asked for 16 KiB. That did no harm in the kernels that booted.
  The driver's new check of each object's alignment against gcc's refused it at the first link, and c2r now leaves that one variable to the unit's C shim. **It is the only shim in this kernel**: a definition of data, no code.
- **What is still not Rust**: the 27 assembler files linked into vmlinux; the assembly inside the C units, which stays assembly in Rust's `asm!`; the vDSO (3 C files, 2 assembler files), which programs run; the real-mode trampoline (assembler);
  the setup code (20 C files compiled with -m16) and the unpacker (8 C files), both with assembler files of their own; and two C files that the build itself writes or stamps at the link (the exported symbols and the version), which have no function.
- Both command lines pass the judge, 127 of 134 lines byte for byte and 131 of 138, 7 in classes each. 2,396 of 12,714 Rust functions are entered, in 330 of the 524 units that have any.
- **The comparison with C's run**: **the same**, 553,081 functions entered and bytes sent in order, 303,517 calls of 1,491 functions, no difference. It does not judge `map_kernel`'s function.
- The two start-up objects against gcc's, before the link: every access is relative to the instruction, as gcc's; no stack guard, no tracing hook. `gdt_idt` calls memcpy and memset in one function,
  `startup_64_load_idt`, where gcc writes the copies out. That is safe there for two reasons. The two calls are reached only in a kernel built with `CONFIG_AMD_MEM_ENCRYPT`, which this one is not; in this image `startup_64_setup_gdt_idt`,
  which runs first, holds `startup_64_load_idt` in place, without that way, and has no call instruction left (in gcc's image it calls it; both images read again on 2026-12-28). And where a kernel does have that option, the code runs at its physical address with the page tables it was entered with, which by the kernel's boot rules map the whole image one to one;
  the two calls and all that they reach in those functions are relative to the instruction, so they land in the same mapped image. Read in the source and in this image, not run: no kernel with that option has booted here with this unit in Rust.
- **A fault planted in `map_kernel`** (picked, not drawn): an addition made a subtraction in `__startup_64`, where the first page tables' physical addresses are made. The boot refuses it: the kernel stops without a line, `__startup_64` the last function entered.
- **The same twice**: all 541 units were compiled and the kernel linked a second time in another folder, with nothing taken from the first but the prints: vmlinux, bzImage and System.map have the same bytes (c66f1117b8…, a0e375f8e6…, c3b9cc17ac…).
- The three new units were not yet held function by function on drawn inputs (`results/kh/`): what stands there for them is of their earlier prints.

**B4's first units**, 2026-12-27 (`results/k4/b4-three.*`, `results/base-b4.tsv`, `bin/ladder --ref b4`): 19 of B4's 773 in one kernel, each printed from B4's own text, all by one c2r, 16 whole. In exec, percpu and vmalloc one function
each is left to C; fork and fs/namespace, the two others chosen, wait for a later c2r. B4's own boot passes the judge, and so do its four wider ones, `calls`, `line`, `oom` and `wide` (`results/k4/boots/b4-three/`). The ladder's boot enters 248 of the 833
functions in Rust, `wide` 565, all five together 572; every unit is entered by one of them. The comparison of B4's own boot (`results/compare/b4-three.tsv`): **the same**, 864,840 in order, 38,399 calls of
159 functions, no difference; the wider boots were not compared so. Not judged there: 32 bytes of the pool into which each interrupt mixes the time and the address it interrupted (`held` in the record), and 9 arguments that the Rust doesn't read.
Its first comparison told 12 differences; read one by one, none was the Rust's.

**B4 with 21 units**, 2026-12-27, 21:02 UTC (`results/k4/b4-21.*`): the two that waited, `fs/namespace` and `kernel/fork`; `fs/exec`, `mm/percpu` and `mm/vmalloc`, which had a function each in C, printed again by a later c2r;
and 16 of the 19 as they were. **All 21 are whole, no function of theirs is left to C.** B4's own boot and its five wider ones pass; 747 of 1,051 functions in Rust are entered by one of them.
- **The comparison is the same** (B4's own boot): 865,659 events in order, 41,270 calls of 206 functions, 15.5 million bytes stored, no difference. Not judged there, besides what the record of the first 19 names: 1,307 bytes or arguments
  that say where a function was called from that is part of its caller in one of the two.
- An hour before it had been told as **not the same**, with 749 differences. A script read each one: all 749 are the one pair of return addresses, behind the call of `copy_process` in `kernel_clone` in C's kernel, behind the call of
  `alloc_thread_stack_node` in `dup_task_struct` here. kernel/fork notes who allocates a task's stack by its own return address (`__builtin_return_address(0)`), in a function that gcc makes part of its caller, and that one of its caller; C doesn't say
  which place it must be. Arbace's judge knew this one level deep and now knows it to four: it asks that the code of the image has such a way of direct calls, not that this run took it, so a wrong caller within that way is only counted.
- **The boot `remount`** (`bin/boot-reach`, `init/reach-remount.c`, `ref/reach/remount.*`) mounts a tmpfs and the disk's ext2 again read-only and back, and asks for each of the kernel's reasons to refuse. The fault that nothing found in b-one,
  planted in B4 (`--plant fs__namespace:3 --boots remount`), passes B4's own boot and is refused there in five lines. So is another, `|` made `&` in `path_mount`. `wide` enters that function, too; whether it shows the fault was not tried.
  `ref/reach.tsv` has no column of this boot yet.

**B4 with 181 units**, 2026-12-27, 23:29 UTC (`results/k4/b4-181.*`): 160 more, printed from B4's own text, no print of the minimal kernel taken over. They are small and middling units outside the core; the scheduler's, the page allocator's
and the entry's come next. **All 181 are whole, no function of theirs is left to C.** B4's own boot and its five wider ones pass; 1,385 of 2,513 functions in Rust are entered by one of them, 691 by the own boot.
- **The comparison is the same** (B4's own boot): 848,409 events in order, 84,771 calls of 509 functions, no difference; 108 units the same, 57 not entered, 16 with nothing to judge.
- An hour before it had been told as **not the same**, with 3 differences. All three were one byte, seen by three functions that call each other, and it is a count: how often the address space was flushed through which the kernel writes into its own code. Each place
  written counts 3. gcc's `lib/crypto/sha256` has 7 places of one patched call, LLVM's 15, since it makes the caller part of more functions; with the call's trampoline that is 24 and 48, which are the two sums found. The judge has a rule for it now: such a number must have been
  raised as often for each place in both kernels, or it is told. It passes over two numbers here, 3 bytes each, and names them; the second had been hidden behind the first.
- No trap is left in an object, and no run-time size check is fewer than gcc's.

**B4 with 323 units**, 2026-12-28 (`results/k4/b4-323.*`): 142 more, printed from B4's own text by the same c2r, the core among them: the scheduler (`kernel/sched/core`), the page allocator, the entry from a program, timers, interrupts and the end of a process. 322 units are
whole; **`kernel/printk/printk` is in part**: no function of it is C, but `syslog_print` makes one run-time size check of a copy to a program fewer than gcc's, since c2r can't tell the buffer's size there. The driver had told of such a check without counting it; it counts it now, with a control.
- B4's own boot and its five wider ones pass; 3,038 of 5,809 functions in Rust are entered by one of them, 1,701 by the own boot.
- **The comparison is the same** (B4's own boot): 794,433 events in order, 334,165 calls of 1,283 functions, no difference; 223 units the same, 79 not entered, 21 with nothing to judge.
- Before that it had been told as **not the same**, with 46 differences in 13 functions. They were read by kind, and none was the Rust's: a flag that an interrupt sets in the wait entry of the task it interrupted, 0xf0 above the registers in C and 0xe0 here (9; two read in both runs);
  a frame of the int3 self test 8 bytes elsewhere (3; the same address is stored, why it stands 8 bytes off was not traced); a place in a table that is a hash of a variable's address (6); the places of one patched call, 7 and 15 (26); and a call's own address (2). The judge has a rule for
  each now: it asks what is stored, not where in the frame. The loosest takes a call's own address anywhere in the 16 bytes before the call, if the caller has the same name in both.
- The first run had told of another order, too, from one place on: the C image had come out a page shorter in its read-only data, for the kernel's list of its symbols was packed smaller after the image had been filled up. `bin/compare` fills it up once more now.
- `arch/x86/mm/fault` was not printed: gcc refused its text beside the print, for want of the kernel's own `-fno-PIE`. It is printed now and comes with the next kernel; so does `arch/x86/kernel/cpu/common`, which had waited behind it.

**B4 with 368 units**, 2026-12-28 (`results/k4/b4-368.*`): 45 more, among them the fault of a page (`arch/x86/mm/fault`), the processor's own setup (`arch/x86/kernel/cpu/common`) and the serial core. All 368 are whole: `kernel/printk/printk`, printed again by a later c2r, makes every
run-time size check that gcc's object makes.
- B4's own boot and its five wider ones pass; 4,434 of 8,025 functions in Rust are entered by one of them, 2,522 by the own boot.
- **The comparison is the same**: 762,770 events in order, 432,177 calls of 1,864 functions, no difference; 268 units the same, 79 not entered, 21 with nothing to judge.
- Before that it had been told as **not the same**, three times. Two causes were `bin/compare`'s: the C image stood a page off, first behind `.data`, for the unwinder's lookup grows with the text that is filled up beside it (4,265 differences), then at the end of the read-only data (724). The 1,200
  differences and 22 places in the order that then stood were gcc's code against LLVM's, or what the judge had read wrong; none was a fault of the Rust: a `strlen` asked again at each pass of a loop, 42 interrupts of the serial line that cut the C off one instruction before a count goes down and the
  Rust right behind it, the clearing of a page that later is a stack, and two stores beside an argument. The judge has rules for them. What they don't see: a loop that goes once too often and does nothing but ask the same again. `b4-323` was not run again by them.
- New for every unit: a name that the Rust's object alone asks for is read, too (`plan/names-known.tsv`). In these 368 there were 23 such names in 6 units, and one name of gcc's that the Rust lacks: the files of debugfs, which this kernel hasn't, and branches that are never entered.

**B4 with 552 units**, 2026-12-28 (`results/k4/b4-552.*`): 184 more, all whole.
- B4's own boot and its five wider ones pass, the controls are refused; 6,480 of 12,052 functions in Rust are entered by one of the six.
- **The comparison is the same**: 729,722 events in order, 514,737 calls of 2,752 functions, no difference; 451 units the same, 80 not entered, 21 with nothing to judge.
- It was first told as 358 differences. They were read one by one, and none is a fault of the Rust: among them 296 counters of static calls, of which gcc's kernel has other places, 31 stores that ours makes elsewhere and 12 of the code's own patching. The judge has rules for them, **built on this day and not ruled by the user**.
- **Not held one for one**, by `plan/compare-told.tsv` and told in the record's first line: the bytes of `.orc_lookup`, which each kernel fills by its own text (105,806 of them; a wrong value there would not be seen), and the entries of three functions that one compiler calls where the other has them as a part of the caller. `mm/slub`'s is not among these 552.
- The kernel was linked by the driver before it put the linker's tables in C's order, and compared by `bin/compare` of that state with the two tables above.

**B4 with all 773 units**, 2026-12-28 (`results/k4/b4-773.*`): 221 more. Every C unit of this reference is in Rust, each printed whole from its own text; none is taken over from the minimal kernel.
- B4's own boot and its five wider ones pass, the controls are refused. 7,442 of the 14,825 functions in Rust that the count can put to a unit are entered by one of the six: **half are not entered by any**, and the boots say nothing of those.
- What is not Rust: the assembler's files, and in three units the inline assembler that a shim by gcc holds, as in every kernel here. This configuration asks for no stack protector and no cleared registers, so nothing of that kind is missing here.
- **Compared with C over the whole boot, nothing differs, and not everything is judged** (`results/compare/b4-773.tsv`, 2026-12-28 14:29 UTC): 725,400 events in the same order; 545,907 calls of 2,995 functions with the same arguments, results and stores;
  997 writes to ports, devices and model registers the same. 525 units are the same, 204 not entered, 27 have no function, 17 as below; none differs. The comparison ends with status 3, "the same, but something is only told": 903 kinds of things are told and not judged, and
  `plan/compare-told.tsv` explains 179 of them. The other **724 are not known** (plan/COMPARE.md, last section). Of the calls that the judge could judge, 673,406 in C's kernel and 665,978 in ours, it passes over 127,499 and 120,071, which one compiler has as a part of the caller, or which lie in a walk over a table.
- **Before that it said NOT the same** of this same kernel, each time by the judge's own fault: 18 calls and 5 places in the order, one slip of the pairing around `find_entry` in the sysctl tables, where a helper's call given only constants was passed over too soon, which could also have hidden a wrong argument;
  then three writes to registers of KVM's, the physical addresses of `apf_reason`, `steal_time` and `kvm_apic_eoi`, the same variables at other places; in the morning 66 and the 5, LLVM's names for the parts of a variable and empty strings. The rules that judge these now are **not ruled by the user**.
- **The same run with the units of the functions** (`--path --units`, by hand, no record) asks whether each function that is a part of its caller is of the caller's unit, and tells 197 places where it isn't. All were read, none is the Rust's: `kmalloc` and the like, which take another way where the compiler knows the size (`plan/compare-ways.tsv`; that way of comparing doesn't read it),
  `seq_puts` likewise, `strlen`, `memcmp` and `strncmp`, which a compiler can work out, and three functions whose caller is itself a part of another (`iput` from `d_delete_notify` in ours, from `vfs_unlink` in C's; `first_online_pgdat` and `next_online_pgdat`).
- 17 units are told as "no Rust seen", because their few functions are as long as gcc's; that their Rust is in the kernel is said by the build record, not by this comparison.
- `base-b4` stays `b4-552` until the 724 are explained or judged: a base is taken only from a kernel that the comparison calls the same.
- **Compared once more, 2026-12-29**, the same image, no boot, by a judge that tells more: still 0 differences, and 1,179 rows told and not judged; 560 have a reason, 616 are pointers into a caller's frame, 3 are open (`plan/COMPARE.md`, "What a
  pointer into a caller's frame means"). The 903 and 724 above were too few: two older rules were silent about such pointers. `base-b4` is still `b4-552`: whether a kernel with such rows can be a base isn't decided.

Faults were planted in `b4-three`, the first of these kernels, one at a time, each in a function that the boot enters. Two were refused by the boot: `!=` made `==` in `generic_write_checks`, for which the search named the unit and the function, and a wrong device number in
`tty_register_device_attr` (not searched). Those that the boot does **not** show were held against C call by call (`bin/ladder batch NAME --plant UNIT:N --compare`; `results/faults.tsv` has a line for each, found or not):

- **Not found by the comparison either**, five, read in the text one by one. One stands in a branch of `serial8250_wait_for_xmitr` that this console's settings never take. Two change a test so that it answers the same for all that came: `vfs_read`'s test of a file opened for reading, which none here fails, and one of `build_open_flags` for
  two flags together. Two read from a wrong place, before an array instead of in it (`tty_register_driver`, `tty_register_device_attr`), and what they read there led to no other call or store. The comparison holds what a call is given, returns and
  stores; **where the Rust reads is not compared**.
- **Found by the comparison alone**, one: `|` made `&` in `__get_vm_area_node`, in the flags it asks memory with. The boot passes; the comparison tells 72 differences in calls, that function's among them.

So a boot that passes, and a comparison that is the same, say nothing of a branch whose condition never came out the other way, nor of a read from a wrong place that gives the same value.

**The same faults before the harness** (`bin/run-kh`, plan/KHARNESS.md: it calls the one function on drawn inputs and compares with gcc's object; as it stood that day, 300 inputs, seed 1, on B4's texts; each function is held in the good text):

| fault | what kind it is | boot | comparison | harness |
|---|---|---|---|---|
| `generic_write_checks`, `!=` made `==` | a test that every write meets | found | not run | found |
| `tty_register_device_attr`, `\|` made `&` | a wrong device number | found | not run | found |
| `__get_vm_area_node`, `\|` made `&` | a flag lost on the way to another call | not found | found | found |
| `vfs_read`, `&` made `\|` | a test that answers the same for all that came | not found | not found | found |
| `build_open_flags`, `&` made `\|` | a test that answers the same for all that came | not found | not found | found |
| `serial8250_wait_for_xmitr`, `&` made `\|` | in a branch not taken | not found | not found | not found: the block not run |
| `tty_register_driver`, `+` made `-` | a read from a wrong place | not found | not found | found |
| `tty_register_device_attr`, `+` made `-` | a read from a wrong place | not found | not found | not found: run, nothing differed |

The harness gives a function what the boot never does, so it sees a test that always answered the same, and a wrong read that ends in a fault. Three of the five that boot and comparison both miss are found by it, two are not. In `tty_register_device_attr` it ran
the changed line and nothing differed; its author's likely reason, not confirmed, is that the index drawn was 0, where `+` and `-` read the same place. The loop of `serial8250_wait_for_xmitr` lies behind six conditions that these draws didn't meet together.

**What it finds depends on its draws.** An earlier state of it found six of the eight too, but not the same six: the fault of `serial8250_wait_for_xmitr` and not that of `__get_vm_area_node`, because of a mistake since corrected (it always told a function that it
was called from an interrupt; that one answer is of a state shortly after that one, with the same mistake). So `not found` is a word about one run of 300 inputs, not about the harness for good, and the column holds the answers of one state, not the best of two.

These eight were picked, not drawn: five of them because the boot and the comparison miss them. The table says which means sees which kind of fault, not how many in a hundred each finds. And the harness judges one function by itself: that the units fit
together, only the boot and the comparison say.

## The text, and a function c2r refuses

c2r reads a unit's source by Arbace's own preprocessor, the headers shared by the units of the lot (`--text source`, the default; Arbace's doc/core/SPEC.md §15.40). Before a unit's first
print the same preprocessor's text (`bin/repr-c pp-units`) is held to the tokens of the pinned `gcc -E`; one that differs is not printed. `batch NAME --to text` does that check alone. `--text own`
prints from that text, `--text gcc` from gcc's.

A function c2r refuses does not cost its unit: it is left to the C's shim, its statics shared with the Rust by symbol (Arbace's doc/core/SPEC.md §15.38; the driver sets `C2R_LEAVE=1`, `C2R_LEAVE=0` refuses
the unit). Such a unit is **in part**, N functions in Rust and M in C, and never counted as complete. `results/k4/NAME.left.tsv` names each such function and its cause, c2r's class; one gcc
compiles for its assembly is `whole in the shim`. The batch's last lines and `plan/UNITS.md` sum them up by cause: functions, units, and the units that cause alone holds back.

## The host's lock

Prints, compiles and trials run under tickets of Arbace's `bin/heavy-lock`, each asked for anew and short: three units a print (`--chunk`; the lot is cut at `--print-seconds`, 570, and what it did
not reach is the next lot; a unit too large for a lot is printed alone, to its end), 32 compiles, one lot of trials (`--width`). Where `KERNEL_DEMO_HEAVY_FIRST` names a command, it runs before each ticket: a host with larger builds can let it wait while one of them waits for memory. By default there is none. A batch
stopped between two tickets goes on from its caches. The seconds a step prints are its work; what it waited for a ticket is told apart.
With `KERNEL_DEMO_HEAVY=` empty and `--width 1` it takes no ticket and runs one trial at a time.

## A trial

A trial is a **plain copy** of the reference's build tree (K0's 81 MB, B4's 168 MB), and Kbuild links there; nothing is mounted, the reference is only read, and trials run side by side (8 unless `--width` says otherwise). Until 2026-12-28 it was an overlay at the
reference's own path in a mount namespace, since a copy compiled everything again. The cause was objtool alone: of all of Kbuild's commands only those of `tools/` name their output directory, a changed command builds the tool again, and with it every unit. In the copy those files name the
copy (`copy_tree`), and Kbuild relinks alone. `bin/ladder control`: with no unit replaced the image is the reference's, byte for byte, on K0 and on B4.

A boot that fails is booted once more with more time. If the second passes, the batch passes and is reported `unstable`. A kernel that stops without its end marker is
**silent**: kdvmm then gives the RIP and the return addresses on its stack (`vmm/rip.go`), named against the trial's own System.map, and one more boot under
`-trace` gives its functions in the order of their first runs, up to the panic or the fault nobody saw.

After the recorded boot `bin/compare` runs the same kernel and the C kernel on Arbace's x86-64 machine and compares the functions entered, the bytes sent, and what each `extern "C"` function of
the units is given, returns and stores. It is a second judge beside the transcript's, never in its place: it sees only what the boot runs. `results/compare/NAME.tsv` holds its verdict on each unit, by the digest of the Rust that was linked;
a difference makes the batch fail, its functions named in `rungs/NAME/compare.txt`.

A difference is not yet a fault of the Rust: link the unit alone (`batch NAME ID --any-print`) and read the function in both images. lib-1's rehearsal showed 26 (2026-12-26, 34 units, 21,023 calls) in
`lib__kobject`, `lib__crypto__sha256` and `lib__string_helpers`; all were the comparison's own, cured the same night: calls partly inlined were paired by their number, a patched call's distance was
compared as a number, and the first store behind a stack was dropped.

Of an IBT kernel `rungs/NAME/link/` keeps what bin/compare links from (`vmlinux.o` with objtool's tables, and three kinds of small objects).

## Names lost

After the compile each unit's object is held to gcc's: a name gcc's asks the kernel for and the Rust with its shim does not, or a global it does not define, is a call or a function lost, until its cause is
known (the rule comes from one case: a loop printed as endless took a call with it, and nothing else said so). `plan/names-known.tsv` holds the causes, `results/k4/NAME.names.tsv` the batch's names, `bin/ladder names
OBJECT...` asks it of any object. It does not see a call lost whose name another call of the unit still asks for, but for these:

A name in the place of another can change what a unit does and leave nothing missing: where gcc's object asks for `strcpy`, the Rust's asked for `strlen` and `memcpy`, since c2r answers `__builtin_constant_p` with 0; source and target were one string, and `memcpy` may copy from the back
(`kernel/trace/trace_events`, found on 2026-12-28 by its lost name). So the names are held both ways: `more:NAME` is one that the Rust alone asks for, `fewer:NAME` a `strcpy`, `strcat`, `strncpy`, `strncat` or `memmove` that both ask for and the Rust at
fewer calls. A cause without units holds for all (what gcc writes in place, a size it knows for constant); every other names its units, each read in the text and in both objects. A unit with a name that nobody has read is IN PART, and says so. A cause that begins with
WRONG was read and changes what the unit does: the unit is not linked.

A unit that makes a run-time size check fewer than gcc's object of it is IN PART, and its line in the record says so (`results/k4/NAME.less.tsv`): the check's name may still be there, from another copy, so the names do not show it.
`plan/checks-less.tsv` has every difference that was read; one that nobody has read counts as in part too, and is called NOT READ.

**A check that rustc drops.** The text may have a `BUG()` and the object not. `python3 -I bin/lib/bugs.py --list FILE OUT` holds the kernel's table of traps in both objects against each other, by the C's lines; `plan/bugs-less.tsv` has
each line that ours lacks, read, and `--unread` names the others. Most are proved by a constant or by a test before them. One kind is lost: a pointer's low bits asked AFTER an access through it. The access (a plain or a volatile one, read or
written) promises LLVM the type's alignment, and gcc takes no such promise. With rustc 1.99.1 and a text of our own the test stays when it stands before the access, when the access is `write_unaligned`, and when the address
goes through an empty `asm!` before it is asked. A check for NULL after an access is not of this kind: `null_pointer_is_valid` (bin/rust-sysroot) keeps it.

**A row of a table that the Rust lacks.** An asm statement that writes a row (a static branch, an alternative, a fault's way out) goes without a word when the C asks `__builtin_constant_p` before it and c2r's text says no.
`python3 -I bin/lib/rows.py LIST ROWS` holds all tables of both objects against each other, by function with all it calls in its unit and by what the row says; `--record` asks the Rust's text of each row that is missing
(`results/k4/alp-10.rows.tsv`), `plan/rows.tsv` has the readings and `test/rows-test` holds the two together. Of alp-10's 2,229 units one lost a row so: `nf_hooks_needed` in `net/ipv6/mcast`, a short way round, not a result;
alp-11's text has it. A class `copies` (the function has the row, gcc's at more places than the Rust's text) is closed by what can be lost: of all
uses of `__builtin_constant_p` in the built units' headers and .c files only `nf_hook`, `nf_hook_list` and `bitmap_weight` with its two likes write a row only where it says yes, so only their two kinds of key are asked for a reading;
`rows.py --outline LIST` names a unit whose Rust calls `bitmap_weight`'s long way and gcc's doesn't (none of alp-10's); a lost `nf_hook` shows by its key alone. Both compilers' objects are
compared before objtool has read them; what objtool writes (`.return_sites`, `.static_call_sites`, `.ibt_endbr_seal`) follows from the code (bin/lib/image_rows.py, below), and of it the calls of static calls' trampolines are compared. The reader takes arm64's objects too: of the 2,097
units of its kernel and the 169 of its 38 modules (2026-12-29) one had lost a row, the same key in `net/ipv6/ndisc`; its new print has it. Naming and laying the tables in C's order lost no row (2,131 objects held beside those before it). The variables are compared apart ("The variables", below); of the tables without a reader here,
`.export_symbol` and `__dyndbg` are no part of the record (looked at once: the same in alp-10 by bytes, in arm64's 155 by what they point to). Rows that the Rust has more than C are counted, not read, but for `sev-startup`'s.

**The variables** (`bin/lib/data.py`, 2026-12-29). Each named variable of gcc's object is held beside the Rust's of the same name, whatever section it lies in: its size, its bytes, each pointer's place, width and target (a string by
its text, all else by the C's name and the distance). Before, only parts were held: seven units' statics against `gcc -O0`, by Arbace's own check of the printed text (plan/K3.md), the tables the kernel walks, by their rows, and in the harness the variables a function writes.

| | units | gcc's variables | bytes | equal in the objects | pointers in these | longer by zeros | a string or a value without its name | gcc's switch tables | equal in the text's object | chance |
| - | - | - | - | - | - | - | - | - | - | - |
| x86-64, alp-11h | 2,229 | 39,779 | 9,012,091 | 37,296 | 84,040 | 479 | 1,632 and 20 | 162 | 190 | 0 |
| arm64, m2 and m2n | 2,097 | 36,195 | 13,384,972 | 33,743 | 75,238 | 51 | 1,993 and 92 | 161 | 153 | 2 |

No variable of either kernel has another value than C's. "The text's object" is rustc's without LLVM's passes: LLVM takes a variable apart, keeps one bit of it or puts a table into the code, and there it still stands whole. By chance: two
fields of random numbers that gcc's plugin latent_entropy draws anew at each compile. No variable compared in the objects lies in a section that is thrown away or write-protected where C's is not, or the other way round. A variable that only the Rust's object has (59 and 41) is one
that gcc put into the code: on x86-64 all are equal to those of gcc's object with `-fno-toplevel-reorder`, on arm64 to x86-64's or read. `results/k4/alp-11h.data.tsv` has a row for each variable that isn't equal in the objects, `plan/data.tsv` what
each kind means and the single readings, `test/data-test` holds them together. arm64's are `m2.data.tsv` and `m2n.data.tsv`: m2n's objects, named anew, give the same rows as m2's, here and in the tables (`m2n.rows.tsv`). The hardened `m2h` (plan/HARDENING.md) has the same rows of variables once more (`m2h.data.tsv`), and in the tables the same rows lost and gone (`m2h.rows.tsv`, all read). Faults planted in 112 units of x86-64's and 105 of arm64's (a byte, a target, an addend, a size, a name; 307 and 282) were all told. **Not compared:** what has no name in either object
(numbers the code reads, the tables that rustc makes of a switch), and how the code uses a variable.

**The hardened kernel's rows** (alp-11h, the same 2,229 texts as alp-11, 2,157 of the objects otherwise; 2026-12-29). `results/k4/alp-11h.rows.tsv` is its record against gcc's objects, all read. Beside alp-11's own objects no
unit has lost a row or gained one of another kind, and one table is shorter: `arch/x86/kernel/alternative` has the WARN of `alternative.c:1151` at one place, not two (`apply_seal_endbr`), with its two marks for objtool.
The static call `apic_call_eoi` stands at one place less in four units: a jump in the last place on two ways, one of them on a condition, has become one behind the cleared registers (read in `apic_ack_irq`). The tables that objtool
makes of the linked kernel are held against its instructions by `bin/lib/image_rows.py` (`results/k4/alp-11h.image-rows.txt`, its controls with it): in gcc's kernel and in both of the Rust's every return and indirect call through
a thunk has its row and every row its instruction, and no function whose `endbr` is sealed has its address in data or in an operand, the kprobes' blacklist apart (51 places in each). alp-11h seals the functions that alp-11 does. A return by
one of the pieces has no row of its own: the piece's one return has it (bin/lib/harden.py).

A unit that makes a check MORE than gcc's: gcc's object doesn't call `__check_object_size` where the copy's size is a constant to it, and the Rust does where c2r answers `__builtin_constant_p` in the body of a plain inline function
(`copy_from_sockptr`, `copy_struct_from_user`). No copy passes that C refuses; but a good one could be refused, and that stops the kernel (mm/usercopy.c). So such a unit is linked only when each of these functions has its line in
`plan/copies-kept.tsv`, for this very text: where the kernel's side of the copy lies, and why the check lets it pass (a variable, whole in its frame; a kmalloc'ed object, whose cache allows all of it; the kernel's own data; a cache of its own,
by the line that makes it and the field's place in its region; anything else read to its end). It is not counted as whole, and the table of kernels says how many there are. What the kernel says when it refuses a copy is
a control of every boot's judge (`bin/boot-batch --controls`). The rule is the project's own and waits for a decision.

## Another configuration's Rust

`bin/rust-sysroot` takes rustc's options from the reference's own `.config` (`RUST_CONFIG`): -O2, and for Alpine's IBT, retpolines, return thunks and padding before each function; `core` is built with
the same, since rustc refuses a mix. A configuration with an option nobody has given the Rust (CFI, LTO, the function tracer) is refused by name. Two things gcc gives the C there have no option in rustc
1.99.1: the stack protector, whose guard rustc reads as a plain global (Alpine's image has that name, per CPU, so it would link and protect nothing: an object that names it is refused), and the zeroing of
registers at a return. Rust units go without both until a kernel is built with `RUST_HARDEN=1` (`plan/HARDENING.md`, 2026-12-28), a real loss of hardening: `results/k4/NAME.unhardened.tsv` names each function. The machine's memory, clock and disk are the reference record's; the
host's e2fsck must find the disk clean after each boot. Not ruled: L-D5, below. Written 2026-12-26, before there was a reference of Alpine's configuration to run it on.

## The culprit

**By unit.** Any subset of the units can stand in the C kernel, so the failing set is cut into eight parts, tried at once, and each part that
fails is cut again, until single units are left. All independent culprits are found in one search. Where no part fails alone, the set is reduced as a
whole, each part left out in turn, to one with nothing in it to leave out. The units found are taken out and the rest is booted again, so a batch with a bad unit
still ends with a recorded boot of the others.

**By function.** `bin/lib/ladder_fn.py` takes the unit apart without translating it again. It is compiled once from each side, the Rust and the
C, with every function and file-scope object that both define made opaque (weak linkage in the Rust, `noipa` in the C: neither compiler reads one's body into another) and
global. In both objects each use of one is then a use of its symbol, and `ld -r` of the two resolves them all to the definition the trial chooses. So any function or object
can come from either side in any combination, sharing the unit's one state, at the cost of a link. Then the same search, over the unit's functions and objects, with two
trials ahead of it: all of them from the Rust must fail, all from the C must boot; if either does not, the step says so and names no function.

This replaces the plan's first idea, sending a function to c2r's C shim: the shim cannot hold a function whose address is taken or that calls another of the unit's, and each try would be a
print of minutes.

What it cannot separate is named with its callers or not at all: a function gcc always inlines, a string, an entry of a table the kernel finds by its
section (an initcall, a parameter). A fault that shows only where rustc folds one function into another disappears when they are opaque; the step says that too.

## The widest boots

`bin/boot-batch NAME` judges a batch that the driver has linked and booted by all the other boots its reference has: Alpine's configuration by `bin/boot-units`' four, B4's by `bin/boot-reach`' four. A boot has the archive, the disk,
the command line and the machine that its record in `ref/` names, and must print the C kernel's lines, byte for byte or in the judge's classes; only the sizes of the image are held to
the batch's own build record. The machine stops once at the entry of each function of the batch, so one boot both judges and counts: `LADDER/boots/NAME/entered.tsv` has a column a boot, and the command names the functions in Rust
that none entered. One boot by name (`bin/boot-batch NAME modules`) adds its column. A boot takes half a minute and less than 2 GiB, the reading of the image before it half a minute and half a GiB.
`--controls NAME`: on those transcripts a changed value and a lost line are refused, and so is the C kernel's build record for the batch's image. `--record NAME`: when
all of the reference's boots pass once more, their transcripts, records and `entered.tsv` go to `results/k4/boots/NAME/`.

## The records

**The counts of functions entered in the records made before 2026-12-26, 14:23 UTC, are too low** (lib-1, k3-lib-1, lib-1-37, base-65): the step put a static function to no unit, because rustc's FILE symbol names the
whole unit and not the source's base name, and so left the static functions out of both numbers. It was found and cured in `bin/lib/k3_exec.py` on K3's own kernel, where 1,129 functions became 1,707.
The verdicts do not rest on these counts. A record's file stays as it was written; the next kernel on the base counts them all.

`results/k4/NAME.tsv`: every unit of the batch, what became of it and why, c2r's commit. `NAME.{txt,edn}`, `NAME-options.{txt,edn}`, `build-NAME.edn`: the two boots and the build of
those that boot, in K3's shape. `bin/ladder table` writes `results/k4/units-k0.tsv`, a line for each of the 541 C units, and `plan/UNITS.md`, the counts by batch: from the records alone, each
recorded boot judged again as it is read. For another reference they are `units-NAME.tsv` and `plan/UNITS-NAME.md`. A unit that `boots` but that no boot runs has shown its link and nothing else;
the table's column of functions run tells the two apart: **linked, not run**. Where the harness (`plan/KHARNESS.md`) compared the functions of such a unit with gcc's, it is **held, not run**, or `differs in the
harness`; its verdict counts only for the very same Rust, by the SHA-256 both records hold.

**One crate for the headers (`--crate`, 2026-12-27; used from then on, the machine code being the same; the default since K0 booted over it on 2026-12-29, c-one below).** What the headers gave the units is one crate, `kernel`, made by Arbace from the
forms of the units' prints (`bin/core-kernel c2r-crate`; Arbace's `doc/core/KERNEL-IDIOM-SURVEY.md` §11); a unit is compiled from a short text that names what it takes from there. The prints are made with those forms, so
they are prints of their own: one of the base that was made without them is refused by name, and `--base` needs a base printed so. The crate's object is empty, or the batch stops; its C shims are linked once, beside the
runtime's object. An object is kept by its short text and all it reaches in the crate, so a changed header compiles only the units that reach the change; one that names a line of the crate (a panic's place) is compiled
again when the crate's text has changed. `--crate-check` compiles every whole text too, has Arbace's judge compare the two objects, and says rustc's time for both. `results/k4/NAME.crate.tsv`: the crate's digest, and of each unit
its short text's, its lines whole and short, and its key. The build record still names the whole texts, which the comparison and the unit's search by function read. A planted fault is put into the short text. `--accepted` with
`--crate` always has `--crate-check`, since the traps left are looked for in the whole text's object.

**What K0 whole over the crate takes** (2026-12-27; reckoned from ten units over the crate and eleven of the earlier prints, 3,330,881 lines of whole texts in all). All 541 prints are new ones, with the forms.
`bin/ladder batch NAME --crate --crate-check --threads 3 --chunk 6 --print-seconds 3600 --print-gib 8 --crate-gib 8 ID...`, every step under a ticket of its own:

| step | time | memory | disk |
|---|---|---|---|
| texts by Arbace's preprocessor, held to gcc's (not with `--accepted`) | 9 s a unit, one process: 80 min; those of the same reference in the store are kept | 3 GiB | 2.5 MB a unit: 1.3 GB |
| prints | 9.8 s for 1,000 lines on one thread: 9 h of threads, 3 h with three; `mm/page_alloc` alone took half an hour once | 2.7 GiB a thread: 8 GiB | 110 bytes a line: 0.4 GB |
| the crate from the forms | 50 s, then 16 s a MB; 150 MB of forms: 40 min, one process | 2.1 GiB for ten units; for 541 not measured | 0.1 GB |
| rustc: the crate, the short texts, and for the check the whole ones; the comparison | minutes; `--crate-check` says rustc's seconds for both, so no run of its own is needed | 8 GiB | under 1 GB |
| link, boots, `--compare` | as b-one's | as b-one's | as b-one's |

So 4 h in one ticket of 8 GiB, 5 h where all the texts are new, and 3 GB of disk beside the kernel's build. A second ticket for prints (`--prints 2`) takes 1.5 h off.
(2026-12-28: the run cut into tickets of at most 35 minutes, `bin/print-bulk --crate`, the controls `--crate-plant`, and what of this holds for Alpine's kernel: `plan/CRATE.md`. It takes `--accepted`, which needs no texts of Arbace's preprocessor.)

**c-one, all 541 units over one crate**, 2026-12-29, 10:56 UTC (`results/k4/c-one.*`, the base of k0 now). The judge passes both boots; the code is that of the whole texts, 12,777 of 12,789 functions, the other 12 being copies that
nothing calls; the comparison with C has no difference in 303,733 calls and 553,422 entries, and 339 kinds of rows that it tells and doesn't judge, so it ends as "told" and not as "the same". The same prints compiled from their whole
texts end alike. Since then `bin/ladder batch` and `bin/print-bulk` go over the crate for the reference k0 without a word; `--no-crate` is the way of the whole texts. The numbers, what was cured on the way, and Alpine's kernel over
a crate, `alp-12`: `plan/CRATE.md`. (The same day, later: compared again by a judge that tells more, 0 differences and 413 rows; the 339 were too few, `plan/COMPARE.md`.)

`plan/c2r-needs.tsv` lists the commits of Arbace that cured silent wrong code in c2r. A boot of prints made without one of them is a **rehearsal**: it tries the driver and finds causes, the batch says so, and
the table counts no unit by it. After such a cure a batch is printed again; where every object comes out the same the trial's verdict is taken from the cache.
Most records name commits of Arbace of before it was published, by ids that nobody can open: `plan/c2r-prints.tsv` says what each of them lacked, and `bin/lib/cures.py` how a checkout is asked.

A planted fault (`--plant ID`, K3's mutants; `--plant ID:N`, the N-th drawn edit of one of the unit's functions) is the search's control: it must name the function changed. Nothing of it is recorded.

On 2026-12-25, with 22 of the 23 units' Rust of 7.3.8 in the C kernel of 7.3.11 (`8250_core` left out: its older text names a function 7.3.11 does not have, which the link step said
by name), the 22 boot and the judge passes both boots; three controls, five faults in all, each found by name and nothing else named:

| planted | seen as | found | seconds |
|---|---|---|---|
| `lib__string`, `sized_strscpy` | silent: no line at all | the function | 329 (a crowded host) |
| `lib__hexdump`, the table `hex_asc_upper` | wrong addresses in the e820 lines | the object | 70 |
| three units at once: a drawn edit each in `e820`, `printk_ringbuffer`, `vsprintf` | 132 lines wrong | all three functions | 222 |

These prints are of another version's text, so nothing of those runs is recorded in `results/`.

The same day on 7.3.11's own text: `lib__ctype`, `lib__cmdline`, `lib__hexdump`, `lib__sort` and `lib__string` boot and pass at both command lines (`results/k4/first3.*`, `four.*`), and
a drawn fault in `lib__string`, silent, is found (384 s, one trial at a time). A later print of `lib__sort` does not link, for it defines a function its C only inlines; the batch
found that by itself, and the objects step now names such a name before any link. The other 18 units wait for their prints.

lib-1 whole, 2026-12-26, a rehearsal (nothing recorded): all 37 units print, 36 with every function in Rust; those 36 link and pass the transcript's judge at both
command lines, 34 together and two more after a fault of the driver was cured (a hyphen in a unit's name is none in a crate's; 41 of the 541 have one). `lib__rhashtable` waits for two
cures of c2r: gcc refuses its shim by a compile-time assertion.

lib-1's record, 2026-12-26 (`results/k4/lib-1.*`): 34 of the 37 units in one kernel; the judge passes both command lines; 76 of 263 Rust functions are entered, in 24 of
the units; the comparison with C's run finds no difference in the 22 it can hold side by side. `lib__xarray` and `lib__rhashtable` keep functions in C that gcc then refuses, `lib__maple_tree` is
refused by c2r. The control (nothing recorded, as every plant): one `!=` of `lib__rbtree` made `==`, an edit the driver drew; the boot stops with a null dereference,
and the search names that unit of the 34 and that function of its 22, and nothing else.

lib-1 whole, 2026-12-26 13:55 UTC (`results/k4/lib-1-37.*`): all 37 units in one kernel, no function left in C; the 34 as printed before, `lib__maple_tree`, `lib__xarray` and
`lib__rhashtable` by a later c2r, whose checks of a copy's size are decided. The judge passes both command lines; 90 of 351 Rust functions are entered, in 27 of the units. The comparison with C's run
said NOT the same at first: no difference in the 22,056 calls it judges, 25 units the same, but 12 places where the order differs. The five it prints are
one kind: `xa_find` has `rcu_read_unlock` as part of it, where gcc calls a copy (read in both objects: the count goes down in both), the next caller enters the same function, and the comparison pairs the
two entries by the name alone. The other seven are not read. No fault was planted in this kernel; lib-1's own control stands above.
Compared again at 15:01 UTC by the new rules, as the base's 65 (`results/compare/lib-1-37.tsv` is this run): **the same**, 848,233 in the same order, 22,056 calls of 87 functions judged,
0 differences.

K3's 23 and lib-1's 34 in one kernel, 2026-12-26 (`results/k4/k3-lib-1.*`; each text the one of `results/k3/build-r15.edn` or `build-lib-1.edn`): the judge passes both command lines; 234 of
818 Rust functions are entered. `bin/compare` says **not the same**, and the record keeps its word: 42 differences in 86,179 calls, in six units, and 22 places where the order of the functions
entered differs. Read one by one (by hand, `--first 60`):
- `memcmp`, 35: the kernel compares the bytes at each place where it calls sha256 through a static call, in the order of the addresses; the Rust object has its functions in another order.
- 6, in printk, nbcon, the ring buffer and the serial driver: one digit of the line that says the memory's size, 1471K of code for 1472K. The transcript's judge holds that number to each image.
- `__kmem_cache_create`, 1, counted for `lib__radix-tree`: another unit's copy of that name, gcc's in both kernels (`.constprop.0`, whose arguments stand elsewhere), given the same function at its other
  address. A false pairing of the comparison.
- order, 1: gcc knows the length of a literal, the Rust calls `strlen` for it once more.
- order, 20, all while the kernel patches its alternatives, whose 1,039 sites have the same shapes in both images. At three sites (the start-up code, `setup_arch`, e820) a jump is short in one kernel and
  long in the other, and a short one is padded with a nop that is read once more. The table has two entries for the start-up code's site; that the second reads what the first left there would explain
  the places 5 to 9 of the 22. That is a reading of the code and of both tables, not a measurement.
- order, 1: the digit above.
None of these is an answer computed wrongly by a unit in Rust.
Compared again at 10:26 UTC by new rules for the above, each taken from the two images and each with a fault that must be found (`results/compare/k3-lib-1.tsv` is this run):
**the same**, 788,045 functions entered in the same order, 86,405 calls judged, 0 differences. The walk over the alternatives is compared, 2,086 calls; three jumps are short in one image alone and as
many calls are let through. Counted as not judged, not as the same: the 35 places of calls in sha256, and the compiler's copy of `__kmem_cache_create`, whose calls are only counted.
593 functions of the units that have a signature are entered by neither kernel in this boot: the comparison says nothing of them.

The sizes at fortify's checks (2026-12-26, 11:10 UTC, measured on an arm64 host): of 872 questions for an object's size, picked for this corner, the c2r of these records answers 311 otherwise than gcc, 179 with a size
too large, a check that comes too late, which no boot would show. In the units themselves: 55 of the 57 texts and six of Alpine's ten are measured, and no answer is another one; `kernel/printk/printk`,
`serial_core` and four of the ten are still to come. Only four of the 57 reach such a question in the code that is printed, always through `check_copy_size`; one is a unit of this batch, `lib__kfifo`, with one
question, answered right. So none of lib-1's 34 is printed again, and both kernels stand; `serial_core` and `lib__kstrtox`, of K3's 23, are printed again by the cured c2r.

**C's names for what is static** (2026-12-27): rustc mangles a static function's name, and the kernel knows its functions by their symbols (kallsyms, the BTF, a probe's place, a stop's report); on Alpine
BPF's fentry found none. Before a trial each unit's object is copied and its own static functions and variables get C's names in the copy (`k3.plain_names`); the object the compile made stays, so nothing is compiled again.
Kept as rustc has them: c2r's own (`c2r_...`), two of one name in a unit, names LLVM split. The driver then says how many of a print's functions stand under their C name and names those that don't. Checked on 378 units
of K0: 6,476 functions, none left; every section's bytes and all 48,323 relocations' places are the same as before. The control: an object left alone is told, with 17 functions of kernel/resource.

**A name stands only for C's own registers** (2026-12-27, found on arm64). LLVM drops an argument that a static function doesn't read and moves the others up, or drops a result
that no caller uses; Rust's own convention passes some structures otherwise than C. The kernel is right all the same, for the callers are changed too. But a BPF program or a probe that finds such a
function by its C name reads the registers by C's prototype, and gets others without an error. So it is named `NAME.isra.0`, as gcc names its own of that kind. Which functions are concerned is read from
LLVM's last IR, written beside the object (the object is byte for byte the same with and without it, seen in 9 units): the IR's signature against the text's (`bin/lib/llvm_args.py`; kept as `ID.o.args`).
A second reading, of the registers that the code reads before it writes them, found nothing beyond the IR's signature in 312 static functions but two that this reading can't judge (a function with a variable number of
arguments, and one that multiplies). An argument read only behind a static key is whole and keeps its name. And a function whose name C's image has once, in another unit, gets `NAME.rust.0`: a kprobe
refuses a name that stands twice, BPF takes the first.
What stays: where a *global* function doesn't read an argument, a caller in its own unit leaves that register unset (`vfs_create` in fs/namei). It must keep its name for the other units; a probe that reads this
argument there gets a leftover. `ID.o.args` lists them (`unread`).

## Decisions, not ruled

- **L-D1** The culprit by function is chosen at the link, not by sending functions to c2r's shim.
- **L-D2** Trials in overlays of the reference's tree at its own path. **Replaced** 2026-12-28: trials in plain copies; the driver mounts nothing.
- **L-D3** The weak linkage exists only in the search's own copies; the Rust that is recorded and booted is compiled as printed.
- **L-D4** A batch with a culprit still records the boot of the others.
- **L-D5** Rust units of a hardened configuration are booted without the stack protector and without zeroed registers, each such function named in the record.
- **L-D6** A trial keeps the C reference's BTF unchanged (built on 2026-12-26: `bin/lib/pahole-ref`): the types are the C source's.
- **L-D7** A static function whose arguments or result are not where C's prototype has them is `NAME.isra.0`, one whose name another unit's C has alone `NAME.rust.0`; a global function that a caller
  in its unit gives nothing for an unread argument keeps its name and is listed.
