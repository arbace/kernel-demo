# alp: Alpine's whole configuration as a reference

**In short** (2026-12-26). The kernel that Alpine Linux ships for virtual machines, in its own configuration but for one option, is built here from the pinned source and boots on this repository's monitor: it mounts a disk with
Alpine's busybox, runs OpenRC through its runlevels and halts, in about ten seconds. All of it is C; it is the reference against which the same kernel with units in Rust is judged. **The widest has all 2,229 units in Rust, with no part of them in C (`alp-11`, below, 2026-12-29, and `alp-12`, printed anew over one crate for the headers, 2027-01-01); the same six boots pass, and enter a little over a third of its Rust functions** (`plan/STATUS.md` has the units by name). Two boots give the same
console but for lines of recorded kinds. A second build at another path is still owed. The one option is gcc's plugin `latent_entropy`, which is off here: so the randomness early in the startup is weaker than in the kernel Alpine ships (below). What its five further boots reach: `plan/PROGRAMS.md`. The rest of this page is for who works on it.

The aim (the user, 2026-12-25, `plan/DECISIONS.md`): Alpine's own kernel, as identical as possible. This is the reference that the ladder's units are to stand in:
Alpine's configuration of `linux-virt` 7.3.11-r0 (`pin/alpine.edn`) in plain C, booted by kdvmm from B4's disk through OpenRC's runlevels to the halt. Why this one configuration and not
a row of growing ones: `plan/ROAD.md`, "Turned round". The order is a working choice, **not ruled**.

**State, 2026-12-26 06:16 UTC.** Tree a stands and boots to the halt: 288 lines, two boots **281 byte for byte, 7 in classes**, each checked against its source; the disk clean after each. The controls fail where they must, **11 of 11**
checks, the crossed and the mutant kernel among them; 7 of 7 records agree. A kernel with one Rust object in it links and boots. **Owed: tree b**, the build at another path, for the disk had no room for it. Until then nothing is said of the build's reproducibility but this: a link repeated in tree a gives the same bytes.

## What it is

| | |
|---|---|
| the configuration | the recipe's own file and one line, `plan/alp.config`: the plugin latent_entropy off. The key's path is added as Alpine's builder adds it |
| the build | `bin/ref-alp config build`: the image and the three modules that the boot loads (mbcache, ext2, virtio_blk), not the other 886 |
| the machine | kdvmm: one processor, the host's own by CPUID, 1 GiB, the serial line, B4's disk over MMIO, a clock that stands still (`-rtc`) |
| the command line | `console=ttyS0 nokaslr initramfs_async=0` |
| the first program | `init/init-alpine.sh`: loads the modules, mounts the disk, hands over to Alpine's `/sbin/init` (`bin/initramfs-alp`) |
| the control trees | b: a whole build at another path. crossed (no virtio disk named on the command line) and mutant (`/proc/PID/comm` ends in a blank): no whole builds but a plain copy of tree a (`bin/lib/tree_copy.py`; until 2026-12-28 an overlay), where Kbuild makes again what the change asks for: one unit each, `virtio_mmio` and `fs/proc/base` |

**KASLR is switched off on the command line, not in the configuration.** So the configuration, every unit's text and the image stay as with it, and only the boot is told. The other options that draw random numbers
(the stack's offset at a system call, the order of free pages and of slabs, the layout of a process) stay on; whether they reach a line of the transcript is for the boots to say.

**latent_entropy is off in the configuration.** The plugin puts code and random constants into C functions at each compile. A unit in Rust can't have it, so C and Rust would differ in what they do, and two builds of the C would not be the same.

*Looked up again, 2026-12-27:* the shipped kernel has this plugin **on**: the recipe asks for it (`virt.x86_64.config`, `CONFIG_GCC_PLUGIN_LATENT_ENTROPY=y`) and the package's configuration says so too. Our reference differs from it in this one option by choice; the
two other lines that differ (below) are the compiler's name and the key's path. It is not that the plugin can't be built here: the build of 2026-12-25 had it. What it does, by its source (`scripts/gcc-plugins/latent_entropy_plugin.c`):

- It gives **two objects** random bytes at compile time: a seed of 64 bytes in drivers/char/random.c, and the 8 bytes of `latent_entropy` in mm/page_alloc.c. Arbace can put drawn bytes into these two in a unit in Rust (`c2r-objects --entropy FILE`), and `bin/ladder` asks for that only where the reference has the plugin on. **No x86-64 kernel here has them** (one of arm64 has: `plan/ARM64.md`).
- It puts **code** into every function marked for it, all `__init` functions among them, that stirs `latent_entropy` as they run. Our Rust can't have that, so such a kernel would still stir less than the shipped one.
- The random constants come from /dev/urandom, or from gcc's `-frandom-seed` where one is given. So "two builds would not be the same" holds as the kernel's Makefiles call gcc, not for every way to call it.

So the reference and the kernels with Rust units held to it both stand without this source of randomness; what the kernel gathers from interrupts and the processor's own instruction is untouched by the option. 

**Decided 2026-12-27 (the user): the plugin stays off, in the C reference and in the kernels with Rust, and these pages say so.** What it means for who runs such a kernel: the two starting values are not drawn at build time and the code in the startup functions isn't there, so
**the randomness early in the startup is weaker than in Alpine's shipped kernel**. How much weaker was not measured. The two values are not filled in the Rust alone either: with the option off the C hasn't them, and C and Rust would differ.

## The judge

`bin/judge-boot`, as for the others, with one difference: two write to the console, the kernel and the programs, and where one's text falls into the other's is a matter of time (seen in seven boots of
the kernel of 2026-12-25). So a transcript is read as three runs of lines, each compared in its own order: the audit thread's, the programs', the kernel's. The classes are K0's and B2's, and one of its own in `test/classes-alp.edn`: the audit's first line prints the time of day, which this kernel has
from KVM's clock, so from the host; it is checked against the moment at which the boot was started (`:started` in the boot's record) and the boot's length.
Where two boots' files differ without a class is one place: a kernel's line that falls into a program's, at the loading of a module and at the mount.

## What the boot enters

`bin/reach alp`, `ref/reach-alp.tsv`: 7,540 of the 48,453 functions of vmlinux's C units, in 1,219 of the 2,180 units that have any. The other 961 units this boot can't judge. A second boot of the same kernel, with programs of ours, enters 289 of them, a third, on a machine with ACPI's tables, 183 more, a fourth, with 22 more modules, 53, and a fifth, with the last programs, 40 (`plan/PROGRAMS.md`, `bin/boot-units`). "Entered" means that one function of the unit ran at least.
Of the ladder's first ten units the boot enters each: find_bit 8 of 16 functions, rbtree 7 of 11, lockref 5 of 6, flex_proportions 6 of 9, extable 4 of 6, once 4 of 6, plist 2 of 3, siphash 2 of 12, refcount 2 of 6, timerqueue 1 of 4.

**One object of the reference build is younger than its image** (found and checked on 2026-12-28). `lib/math/int_pow.o` was written again on 2026-12-26 at 05:37:58 UTC, 12 minutes after the
build had ended; every other file is no younger than what was made of it. Nothing changed by it: the recorded command, run again into another place, writes the same object byte for byte,
and its 91 bytes of code with their two relocations applied are those of `vmlinux` at `int_pow`, whose size (75) and place among its neighbours the image's symbols give as the object has them.
Who made it anew isn't known. The directory may be linked with as before.

## How near to identical

Against the package that this host runs. "Read" is from the files; "to measure" waits for the build.

| | Alpine's | alp's | |
|---|---|---|---|
| the source | the archive and eight patches | the same, by their digests | read |
| the options | `/boot/config-7.3.11-0-virt` | three lines differ: `latent_entropy` off, on in Alpine's (why: above); the compiler's name as written (`gcc`, not `cc`); the signing key's path | read |
| gcc, binutils | 15.2.0, 2.45.1 by the banner | the same versions; whether the same package revisions is not known | read |
| awk | mawk | busybox's | read |
| the time and the number in the banner | 2026-12-23 12:06:21, `#1-Alpine` | the same | read |
| the builder's name in the banner | `buildozer@build-edge-x86_64` | `kd@kd` | read |
| the signing key | made and kept by Alpine | one of our own, the same for all trees, in the store. Its certificate is in the image | read |
| the C units of vmlinux | not known; the build of 2026-12-25 with every option had 2,216 | 2,225, and 55 in assembler (`ref/units-alp.tsv`) | read |
| the image | 13,533,696 bytes | 13,169,152 | measured |
| the modules | 889, stripped, compressed; signed by the option MODULE_SIG_ALL | the three that are loaded, stripped, neither signed nor compressed | read |
| BTF | pahole, version not known | pahole 1.32 | read |
| functions and their code | | | to measure |
| with units in Rust: registers zeroed at a return | in every function gcc compiled | not in the Rust ones: rustc has no option for it (a way since found: `plan/HARDENING.md`). All 80 of alp-1's functions | read (`results/k4/alp-1.unhardened.tsv`) |
| with units in Rust: the stack protector | where gcc's strong rule asks for it | not in the Rust ones; none of alp-1's ten units had one in C | read (the same file) |

The build of 2026-12-25 (`alpine-7.3.11`, latent_entropy on) gives the sizes to expect: its bzImage has the package's size to the byte, its System.map the same 113,006 names; not the same bytes.

## A Rust unit in it

The road is `bin/ladder`'s: tree a seen through an overlay in a mount namespace, the Rust object in the place of the C one, `make bzImage`, and Kbuild does the rest. **Tried on 2026-12-26 with one object**, `int_pow` in five
lines of Rust of our own beside a C file that holds the unit's `EXPORT_SYMBOL` alone: the kernel links, the three C modules load, it boots to the halt, and the judge passes it, 281 of 288 lines byte for byte and 7 in classes.
**The boot never calls that function** (`ref/reach-alp.tsv`), so this shows the road and nothing of what Rust code does there.

| | |
|---|---|
| control: the link with nothing changed | vmlinux, System.map and bzImage byte for byte tree a's |
| time | 130 to 134 s, 8 jobs beside other work |
| memory | 3.9 to 4.1 GB at the peak, page cache included; the largest process 1.8 GB |
| written | 2.9 GB, removed after each trial |
| compiled again | `init/version-timestamp.o`, no unit |

What is different from K0:

1. **The link is longer.** With IBT, vmlinux is linked from `vmlinux.o`, the whole kernel joined by `ld -r`, and objtool goes over that one object, not over each unit's. So each trial joins, checks and links everything. A unit of which objtool then warns that a pointer reaches a function without its ENDBR, or that a return or an indirect branch stands beside the thunk asked for, does not link for `bin/ladder` (`objtool_said`): the C has no such warning, and a host without IBT would boot the kernel all the same. mm/slub as printed without the unit's `-fcf-protection` and `-mfunction-return` is refused so, with 14 warnings; kernel/rcu/tree has none.
2. **objtool takes the Rust code** without a warning: return thunks, ENDBR, the padding, ORC. The object was compiled by the options that `bin/rust-sysroot` reads from this configuration.
3. **BTF is made from DWARF**, and a Rust object has none that pahole takes, so the table would change under the C modules, which name types by their number in it. `bin/lib/pahole-ref` stands for pahole in the link and hands back tree a's table (`bin/ref-alp btf`): the image's `.BTF` is then the same bytes. Whether the modules would load without it isn't tried.
4. **The modules stay tree a's**, built against its symbols' checksums (MODVERSIONS), which Kbuild reads from the unit's command file and so are the C's.

### Ten units in Rust

alp-1 (`results/k4/alp-1.*`, record of 2026-12-26): `find_bit`, `rbtree`, `lockref`, `flex_proportions`, `extable`, `plist`, `siphash`, `refcount`, `once` and `timerqueue` of `lib/`, whole, in the
place of Alpine's C. The kernel links, with IBT and objtool, and boots as the C one: 281 of 288 lines byte for byte, 7 in classes, 0 problems.

- **It runs Rust.** That boot enters 40 of the 80 Rust functions, at least one in each unit. The four widest boots (`bin/boot-batch`, `results/k4/boots/alp-1/`) pass too; the five boots together enter 59, and
  `entered.tsv` there has a column for each. The other 21 are entered by none.
- **A fault is refused.** With one `!=` of `rb_next` made `==`, a function this boot enters, the kernel stops after 158 of the 288 lines and the judge refuses it. The kernel without the fault, beside it, passes.
- **Checks of a copy:** neither gcc's objects of these ten nor the Rust's make one, so no size can go wrong in them.
- **Against C's run** on Arbace's x86-64 machine (the first 1,000,000,000 instructions): nine units without a difference; one, `lib/extable`, has five that are explained but not proven, because the
  comparison doesn't have the entry's name right yet. So this kernel is not called the same.
- Built twice, it is the same image byte for byte.

## The sizes FORTIFY_SOURCE asks for

This configuration checks each copy against the object's size, where the compiler knows it. If c2r knows a size less, the Rust loses a check that C has, and no boot shows it; if c2r's size is too small, the
Rust stops a good copy. So a boot of a unit counts here only when its sizes have been held against gcc's; until then it is a rehearsal. A lister of Arbace's does that, unit by unit.

By the c2r of that day, answer of 2026-12-26, 14:03 UTC: **no run-time check lost and no size too small** in six units:

| unit of arch/x86 | sizes |
|---|---|
| `entry/common`, `entry/vdso/extable`, `kernel/fpu/init` | none known on either side |
| `kernel/irq` | 132 known, the same 132 |
| `kernel/fpu/signal` | none in what gcc emits |
| `kernel/fpu/regset` | two differences, by reading neither a lost check: in `xfpregs_set` c2r doesn't know a size that gcc has as 512, and the length is the constant size of the source; in `fpregs_set` gcc emits no question. `__convert_from_fxsr` and `convert_to_fxsr` keep a size known only at run time as unknown; the index stays inside |

How these six were asked: gcc 15.2.0 for arm64 over the units' texts, asm taken out, so plain inline functions may be inlined otherwise than on x86.

All eleven were then held against the answers of gcc for x86-64, 973 of them (a lister of Arbace's, 2026-12-26, 14:23 UTC): **no run-time check lost where the length varies, no size too small**, so no false
panic from the sizes.

| unit | sizes that agree | the others |
|---|---|---|
| `arch/x86/kernel/fpu/xstate` | 19 of 20 | `memchr_inv` with the constant 48 |
| `mm/memory` | 16 of 20 | the constant memset of `init_rss_vec` |
| `arch/x86/kernel/process` | 12 of 14 | `force_reload_TR`, a constant 16 of 64 |
| `arch/x86/kernel/nmi` | 12 of 12 | |
| `arch/x86/entry/vdso/vma` | no question | |

So the sizes hold back none of the eleven. Seven go into a kernel; four wait for another reason, the next one. None of the eleven has been linked or booted yet.

**A check too many**, found on arm64 on 2026-12-26: c2r answered then `__builtin_constant_p` of an always-inline function's parameter with 0 for every caller, so the Rust asks `__check_object_size`
(HARDENED_USERCOPY, on in this configuration and off in K0, B2, B3, B4 and B4c) about constant sizes too, which C exempts, and a good copy out of a slab object stops the kernel. By the objects of a print of
another configuration of the same C at that head, four of the eleven do it and wait for the cure, to be printed again then: `kernel/fpu/regset` (`fpregs_set`, `xfpregs_set`), `kernel/fpu/signal`
(`copy_fpstate_to_sigframe`, `fpu__restore_sig`), `kernel/fpu/xstate` (`copy_uabi_to_xstate`) and `mm/memory` (`copy_folio_from_user`, `do_wp_page`). The other seven, and the ten units of alp-1, do not.

`bin/ladder` holds each unit's object against gcc's for this (`bin/lib/checks.py`; `bin/ladder checks OBJECT...` by itself): a unit that asks `__check_object_size` where gcc doesn't is named and not linked. The
checks of a copy that gcc's object makes and the Rust's does not, the silent direction, are named by function in the batch's record (`NAME.checks.tsv`), as is a FORTIFY check that the Rust alone makes. What it
can't see: a constant size that reaches the check through a parameter of a function that gcc's object has asking too.

**A size that c2r doesn't know and doesn't say so**, found on 2026-12-27 and in every print made up to then: where a block of a known size comes into memory by another way than the asking
function's own plain store (its caller's store, an inlined helper's, a structure's first value or its copy, a variable, an array's element), c2r takes the size for unknown and writes no `lost` row, so a LOST of 0
in those records can be too low. What it costs: *the kernel acts the same until a length really overflows its buffer; there gcc's kernel stops with a report and the one in Rust copies on.* No check that is
decided while compiling is touched: gcc has accepted each unit. The same goes for *what an object holds from the
start*: gcc knows the size behind a pointer that a const object, or a static one nothing in the unit writes, is initialized with, and c2r said nothing there. Arbace since then knows these sizes and writes a `lost`
row for the ways above, so a LOST of 0 says more from there on; the sizes of those ways themselves are a later change of Arbace's; till the units are printed again with it this is a limit of the demo.

Which units it can touch is named without a print by `bin/sized --ref alp TO`: of the 2,227 C units, 1,134 ask a size in a function that stays, and gcc's own object of 446 makes a check of a copy or a warning of
one past a field (`results/alp-sized.tsv`). Only these 446 can have lost one. Of the 124 units printed for alp so far 16 are among them; the two objects held against each other (`NAME.checks.tsv`)
name one function whose check of a copy the Rust lacks, `rcu_nocb_setup` of `kernel/rcu/tree`, for the size of a member of an inline function's parameter
wasn't handed on in the print that record was made of; the print linked since has the check (looked up in both objects, 2026-12-27). That comparison is by function and doesn't see one of several checks go, nor the
warnings past a field. Of arm64's units 96 whose texts were at hand are asked by `bin/sized --texts`: 33 ask a size (`results/a64-sized.tsv`);
gcc's objects of these haven't been looked at.

**A table whose entries stand apart**, found on 2026-12-26 in `kernel/sched/core` and `kernel/rcu/tree` for this configuration: the sysroot's option that aligns functions to 16 bytes aligned statics to 16 too, so
the entries of `.init.setup`, `__param`, `_ftrace_events` and the like, 24, 40 or 8 bytes each, no longer lay end to end as the kernel's walk over them takes them to. The step of objects now compares the size
and the alignment of each unit's part of every such table with gcc's and refuses a unit that differs, by the section's name (`sections` and `tables` of `bin/lib/checks.py`; the control has one of each fault).
Tables with an entry for a place in the code (exceptions, warnings, jumps) hold as many as the compiler made; of these only the alignment is compared. The two objects are refused, and none of the 65 units of
K0's base, the ten of alp-1 and the 179 objects of batches A and B is.

## Space

Tree a takes 3.7 GB; it is built in 912 s with 12 jobs in 8 GiB of memory, and its units' texts (7.9 GB, not kept) take another ten minutes to digest. The build of 2026-12-25 is deleted; its image, map, symbols, configuration and three modules stay in the store under `alpine-7.3.11/ref-1225/`. Of tree b only the hashes are kept, the overlays go after their judge, and the disk keeps 15 GB free (2026-12-26).

## Decisions, not ruled but for ALP-D2

- **ALP-D1** one configuration, Alpine's, for all units (`plan/ROAD.md`, RD-D1).
- **ALP-D2** latent_entropy off in the configuration, on both sides. **Decided 2026-12-27 (the user)**; what is lost by it: "latent_entropy is off in the configuration", above.
- **ALP-D3** KASLR off on the command line alone.
- **ALP-D4** three modules built, not 889.
- **ALP-D5** the host's processor in the reference, not the smaller one that Arbace's machine is given.

## alp-2: 110 units in Rust in one kernel

`results/k4/alp-2.*`, `results/k4/build-alp-2.edn`, `results/k4/boots/alp-2` (2026-12-27). The ladder's boot, the units', the one with ACPI's tables, the one with more modules, the last programs' and the
widest one pass the judge, 7 lines in classes in each. What to know of it:

- **Not in Rust in it:** 47 functions of 10 units, which `alp-2.left.tsv` names with the reason. They stay in C beside the unit's Rust.
- **Entered:** `alp-2.entered.tsv` says which functions the ladder's own boot runs. One that no boot runs is linked, no more.
- **Its planted fault says nothing:** it stood in `default_llseek`, which the boot doesn't run, so the judge passed that kernel too. That the judge refuses a changed transcript is shown by its other controls (`bin/boot-batch --controls`).
- **Not for an IBT processor:** no boot ran on one. The 37 wrappers that take a return address (8 units) begin with `endbr64` and none has a bare `ret`, read in the texts of this very kernel; Rust's other functions were not looked at for it.
- **C's names for what is static:** the linked symbols of a unit's own functions and variables are those of its C. Where LLVM gave one other arguments than its C has, it bears the bare name in this kernel all the same, so a tool
  that reads arguments by a name's type (BTF) reads wrong ones there. Later kernels call such a one `NAME.isra.0`.
- **Less hardened than the C:** `alp-2.unhardened.tsv`. And no print makes gcc's run-time size checks behind an allocation.

## alp-3: 120 units, C's names and the wrappers

`results/k4/alp-3.*`, `results/k4/build-alp-3.edn`, `results/k4/boots/alp-3` (2026-12-27). alp-2's units but for one, and eleven more. The same six boots pass, 7 lines in classes in each; the planted fault, a condition turned round in
`vfs_write`, is refused (that run was not asked to find the unit by itself). What to know of it:

- **Whole and in part:** 104 units have no function in C; 16 keep 93 there, by name in `alp-3.left.tsv` (most of them `libata-scsi`, 26, and `timekeeping`, 17).
- **Left out:** `drivers/ata/libata-core` (it stands in alp-2; no text of it at the heads of this one), and `arch/x86/kernel/fpu/xstate`. With that one in it, the kernel passed the ladder's own boot and stopped a copy of a 32-bit
  signal's return in two of the others: a function left to C called a Rust one without the size that this one asks of its call. That is cured in Arbace. Its new print is whole, and is held back by the ladder for a check of a copy
  that it makes of a constant size. gcc's object asks that check too, in `copy_from_buffer`, which the Rust has inlined (read in both objects); the ladder doesn't see it yet.
- **Not tried in it:** `mm/slub`, `kernel/rcu/tree` and `kernel/sched/core`, which have kernels of their own (`alp-slub`, `alp-rcu-tree`, `alp-sched-core`). `alp-sched-core` was linked twice: until 2026-12-30 the records of five wider boots of the first link stood here, and they were removed, for its build record is of the second link and that kernel wasn't booted so.
- **Checks of a copy that the Rust alone makes:** 9 functions in 5 units, `alp-3.checks.tsv`. The sizes read are right or without a bound; those in the C beside `fpu/regset` were not read.
- **C's names:** where LLVM gave a static function other arguments than its C has, it is `NAME.isra.0` here, 29 functions of 15 units, as `alp-3.args.tsv` lists them.
- **Not for an IBT processor**, as alp-2: no boot ran on one. All 26 wrappers (8 units) begin with `endbr64`, none has a bare `ret`.

## alp-4: 124 units, with the slab allocator and RCU's tree

`results/k4/alp-4.*`, `results/k4/build-alp-4.edn`, `results/k4/boots/alp-4` (2026-12-27). alp-3's 120 units with `drivers/ata/libata-core`, `arch/x86/kernel/fpu/xstate`, `mm/slub` and `kernel/rcu/tree`. The ladder's boot and the same five others pass the judge, 7 lines in classes in each, 0 problems, and their controls are refused. What to know of it:

- **Whole and in part:** 106 units are whole; 17 keep 94 functions in C, by name in `alp-4.left.tsv`: alp-3's 93 and one of a header in `mm/slub`. `drivers/base/devres` is in part by a run-time size check fewer than gcc's:
  `devm_krealloc` copies into an allocation whose size c2r can't tell (`alp-4.less.tsv`, found on 2026-12-27 after the boots; `plan/checks-less.tsv` has the reading).
- **Entered:** 1,205 of its 2,693 Rust functions with a symbol by one of the six boots, in 97 units (601 by the ladder's own): `boots/alp-4/entered.tsv`.
- **`arch/x86/kernel/fpu/xstate` is in it now.** The ladder held it back for a check of a copy of a constant size, which gcc's object asks too, in a function of its own that the Rust has inlined. `bin/lib/checks.py` now counts the
  places on both sides: as many as gcc's or fewer, and the row stays in `alp-4.checks.tsv` under a word of its own, `asked`; one more, and the unit is refused. `bin/ladder control` has a row for each.
- **Checks of a copy that the Rust alone makes:** 11 functions in 6 units. The two new ones, in `mm/slub`, were read: `__fill_map` is given the 4,096 bytes that `object_map` has, or no bound; `bootstrap` the size of its source's struct.
- **C's names:** 42 static functions of 19 units have other arguments than their C (`alp-4.args.tsv`) and stand as `NAME.isra.0`; one, whose name another unit's C has alone, is `NAME.rust.0`.
- **Not for an IBT processor**, as before: no boot ran on one. All 62 wrappers (10 units) have `endbr64`, none a bare `ret`.
- **A size check may be missing without a row.** The Arbace that printed `mm/slub` asks too little about sizes that are kept in memory, so `lost: 0` is not the last word there; the other units are of the same head or older ones.
  A later Arbace has the cure, not joined yet when this kernel was linked; what it changes was not counted then.
- **Compared with the C kernel by calls: not the same, and only the first stretch of the boot is compared** (`results/compare/alp-4.tsv`, 2026-12-27, 43 minutes). It was made with the older judge, which doesn't see control instructions, such as `invlpg` or a write to CR3, nor the interrupt flag (`plan/COMPARE.md`, "What the older comparison doesn't see"); the stricter one has not been run on this configuration. Up to where the two come apart, 1,051,874 functions entered and
  bytes sent are the same in the same order, of 77 million in C's run and 73 in ours, and 18,100 calls of 32 functions are judged by what they were given, returned and stored: 0 differences, 12 units the same. 45 units were not entered, 61 are not
  compared. So this says nothing for or against most of the units; the six boots do.
  The 38 differences in the order are of four kinds, each read in both images' code or in the order itself:
  - 34, the last one, at which it ends, among them: gcc has `next_slab_obj` once as a call in `build_slab_freelist` and once more as a part of its loop; the Rust calls it for each object. A slab of some 200 objects or more is a longer row of
    calls than the 400 that the comparison searches ahead. Searching 1,500 ahead was tried and is no cure: it pairs wrong calls.
  - 1 of the same function in `do_kmem_cache_create`.
  - 1 in `bootstrap`: gcc copies the cache's structure by `rep movsb` in place, the Rust calls `memcpy`.
  - 2 of the tables of jumps and static calls, whose entries stand in another order.
  To compare the rest, the comparison needs a rule for a function that is a part of its caller at some of its places while that caller is itself a part of another in the other image; or a kernel without `mm/slub`.
- **Assertions, read again for alp-3 and alp-4** (2026-12-27): the arm64 side found that a statement of assertion could be left out as never reached while the printed text, whose `__builtin_constant_p` answers otherwise, does come to
  its place, silently. Arbace's `c2r-judge` lists such calls. Over the texts of the 124 units and of `kernel/sched/core`: 125 judged, 958 assertions, **no finding**; its own fixture, judged with the same options, gives its five.
  What this doesn't say: the judge goes by today's rules, not by those of the heads that printed these texts, and it doesn't list calls left out because gcc's object has none.
- **Why functions stay in C:** in `libata-scsi` (26) and `timekeeping` (17) every cause is an assertion that c2r can't decide because it depends on `__builtin_constant_p`, or a call of a function left to C which asks that or an object's size.
  Older prints of 14 of the 17 units have more in Rust, 13 of them everything. They are by earlier heads of Arbace and are not used; that those heads did not yet refuse such an assertion is the likely reason, not read for each.
- **Not in it:** `kernel/sched/core`. Its text came after the link (one function in C; `alp-sched-core` is its own kernel): it is for the next one.

## alp-5: 621 units, the first of the bulk print

`results/k4/alp-5.*`, `results/k4/build-alp-5.edn`, `results/k4/boots/alp-5` (2026-12-27). alp-4's 124 units and what the bulk print (`plan/BULK.md`) had of lots 1, 18, 19, 20 and 21 by then. The ladder's boot and the same five others pass the judge, 7 lines in
classes in each, 0 problems; the controls on their transcripts are refused. What to know of it:

- **Entered: 2,869 of its 11,627 Rust functions with a symbol**, by one of the six boots, in 393 units of 600 that have such a function (`boots/alp-5/entered.tsv`). **Of 8,758 the boots say nothing.** By where the units are from:

  | from | Rust functions with a symbol | entered by the ladder's boot | by any of the six | units entered |
  |---|---|---|---|---|
  | alp-4 | 2,858 | 600 | 1,209 | 99 of 118 |
  | lot 1 | 2,181 | 359 | 856 | 93 of 93 |
  | lot 18 | 2,067 | 162 | 455 | 101 of 101 |
  | lot 19 | 1,610 | 184 | 349 | 100 of 100 |
  | lot 20 | 1,406 | 0 | 0 | 0 of 95 |
  | lot 21 | 1,505 | 0 | 0 | 0 of 93 |

  Lots 20 and 21 are the units that no boot of the C kernel enters: that they are linked and the kernel boots is all that is known of them here, beside the checks on their objects.
- **A correction to the count of entries:** a unit with a hyphen or a dot in its name has a crate without it, and the count left its static functions out: 903 here, of 64 units. It knows them now, and the five boots were repeated; all pass. alp-4's count above
  has the same gap and was not repeated.
- **Programs of our own on it**, the arm64 kernels' programs ported to x86-64, each on the C kernel twice and then on `alp-5`, line by line: the network one in two parts (4,679 and 341 lines), time, futexes and sockets (502), and two more (518 and 151 lines; the last without an alarm, a second
  processor and a sleep, which the monitor can't give). They enter 216 functions that the six boots don't. One line that differs is ours: `/proc/net/ptype` shows a static function by a name of c2r's; 218 such functions kept it. The driver renames them from the next kernel on, this one has them still.
  The other differences are between the C kernel's two boots as well.
- **Two faults planted by hand** in `drivers/base/bus`: one in `bus_register` is refused by the judge (150 lines against 288). A condition turned around in `bus_add_device` is **not seen**: it only leaves out an attribute file under /sys that no boot looks at.
- **Whole and in part:** 583 units are whole. 19 keep 84 functions in C, by name in `alp-5.left.tsv`. 21, two of those 19 among them, make a run-time size check fewer than gcc's (`alp-5.less.tsv`; `plan/checks-less.tsv` has the function and the size that is missing).
- **Printed and not in it:** `net/ipv4/ipconfig`, `drivers/input/keyboard/atkbd` and `drivers/md/md-bitmap` were refused; `kernel/time/hrtimer` and `drivers/tty/serial/serial_core` keep a trap; `drivers/iommu/intel/nested` and `net/mptcp/sockopt` ask
  `__check_object_size` where gcc doesn't; `drivers/md/md` and `net/xfrm/xfrm_state` had no print. `arch/x86/kernel/cpu/common` was refused by a check of ours that was too wide. `kernel/sched/core` is for a kernel of its own.
- **`arch/x86/kernel/irq_64` was in it at first, and the first boot was refused for that:** it ran to its end, but had 63 pages of data for each processor where the C kernel has 62. The C aligns the interrupt stack's variable to 4,096 bytes, below its type's
  16,384; a static in Rust can't be aligned below its type. Read in the two objects; no other unit of the 622 has it.
- **Size checks that the Rust alone makes:** 46 functions, one more place each than gcc's object has (`alp-5.checks.tsv`, `more`). Not each was read.
- **C's names:** 146 static functions of 91 units have other arguments than their C (`alp-5.args.tsv`) and stand as `NAME.isra.0`, 10 as `NAME.rust.0`.
- **Not for an IBT processor**, as before: no boot ran on one.
- **Not done for it:** the comparison with the C kernel by calls. alp-4's paragraph on assertions was not repeated over the new texts either; what was looked at in each is that no trap is left in its object.
- **Counting the entries** no longer starts a disassembler for each function whose first instruction the kernel rewrites (`bin/lib/boot_batch.py`): on alp-4 the two ways name the same places for all 2,777 functions.

## alp-6: 1,138 units, more than half of the kernel's C

`results/k4/alp-6.*`, `results/k4/build-alp-6.edn`, `results/k4/boots/alp-6` (2026-12-27). alp-5's units, lots 13 to 17 of the bulk print and what was printed again since. 20,393 of the image's functions are rustc's own under their C names. The ladder's boot and the five others
pass the judge, 7 lines in classes in each, 0 problems; the controls on their transcripts are refused.

- **Entered: 5,233 of its 20,645 Rust functions with a symbol**, by one of the six boots, in 700 units of 1,089 that have such a function (`boots/alp-6/entered.tsv`). **Of 15,412 the boots say nothing.** By where the units are from:

  | from | Rust functions with a symbol | entered by the ladder's boot | by any of the six | units entered |
  |---|---|---|---|---|
  | alp-4 | 2,839 | 602 | 1,211 | 99 of 118 |
  | lot 1 | 2,322 | 388 | 920 | 95 of 95 |
  | lot 13 | 2,704 | 433 | 1,158 | 96 of 96 |
  | lot 14 | 958 | 4 | 4 | 3 of 93 |
  | lot 15 | 897 | 2 | 2 | 1 of 93 |
  | lot 16 | 2,189 | 278 | 664 | 102 of 102 |
  | lot 17 | 1,899 | 144 | 466 | 102 of 102 |
  | lot 18 | 2,316 | 165 | 459 | 102 of 102 |
  | lot 19 | 1,610 | 184 | 349 | 100 of 100 |
  | lot 20 | 1,406 | 0 | 0 | 0 of 95 |
  | lot 21 | 1,505 | 0 | 0 | 0 of 93 |

  Lots 14, 15, 20 and 21 are units that no boot of the C kernel enters, but for four: 4,766 functions, of which it is known here only that the kernel links and boots with them, beside the checks on their objects.
- **Whole and in part:** 1,099 units are whole. 5 keep 8 functions in C, by name in `alp-6.left.tsv`. 35, one of those 5 among them, make a run-time size check fewer than gcc's (`alp-6.less.tsv`, `plan/checks-less.tsv`).
- **Printed and not in it:** `net/core/sock` and `net/xdp/xsk` ask `__check_object_size` of a constant where gcc doesn't, for `copy_from_sockptr` and `copy_to_sockptr` are plain `inline` and c2r answers `__builtin_constant_p` in their own bodies, gcc after it has made them part of a
  caller that hands over a constant. `kernel/bpf/cgroup`, `arch/x86/coco/sev/vc-handle` and `drivers/rtc/interface` keep a trap where an assertion's call was left out and rustc can't prove the place dead. `arch/x86/kernel/irq_64` is as it was in alp-5. All stay in C.
- **One call goes to another function than in C:** `mm/vmscan` draws its random numbers below a constant by `__get_random_u32_below`, gcc's object by `get_random_u8`, for the same cause as `net/core/sock`'s. The range is the same, and the chance of each value.
- **Size checks that the Rust alone makes:** 77 functions (`alp-6.checks.tsv`, `more`). Not each was read.
- **C's names:** 448 static functions of 258 units have other arguments than their C or leave one unread (`alp-6.args.tsv`); 250 stand as `NAME.isra.0`, 16 as `NAME.rust.0`. The 218 static functions that kept a name of c2r's in alp-5 have C's now.
- **Programs of our own on it**, those of alp-5 and one for the display (`vkms`, a module of C), each held to the C kernel's transcript line by line: 4,679, 341, 502, 518, 144 and 84 lines, no place differs but for what two starts of the C kernel differ in
  (one checksum over a number drawn at random, the order of the rows of `/proc/net/raw6`, the console's lines on dropped messages). They enter 464 functions that the six boots don't, 232 of them the network one alone; with them 712 units are entered.
- **No trap of a left-out assertion is found reached by a call of the Rust:** a tool apart from c2r (`bin/lib/trapcheck.py`, of the arm64 side, its second version) worked out the condition of each over the 1,138 texts by the values that the calls can hand over: 1,101 traps, all of them judged; 2,722
  calls that don't come to one, none that does, 5 it can't tell and 5 traps in functions that nothing in the Rust calls (4 in `pnpacpi/rsparser`, one in `mm/ksm`). The 5 were read, each copies no more than there is room for: `efi/tpm` (0 or 2 bytes of 2), `hv/hv_common` (one page of one),
  `iommufd/vfio_compat` (at most 24 of 24), two in `mei/bus-fixup` (13 of 13). It follows no call from the shim's C. `hv/hv_common`'s holds for this configuration alone: with `CONFIG_MSHV_ROOT` the size could be two pages. (The first version, by which this paragraph had other numbers for an hour,
  called some calls certain that it had only tried with sample values.) From the next kernel on a unit whose object keeps such a trap may be linked when the tool finds no call to it and `plan/traps-kept.tsv` has its line.
- **Not for an IBT processor**, as before: no boot ran on one.
- **Not done for it:** the comparison with the C kernel by calls.

## alp-7: 1,334 units, three in five

`results/k4/alp-7.*`, `results/k4/build-alp-7.edn`, `results/k4/boots/alp-7` (2026-12-28). alp-6's units, lots 10 and 12 of the bulk print, `mm/slub` and others printed again, among them `kernel/bpf/cgroup`, `arch/x86/coco/sev/vc-handle` and `drivers/rtc/interface`, which stayed out of alp-6 for a trap.
25,515 of the image's functions are rustc's own under their C names. The ladder's boot and the five others pass the judge, 0 problems (of the ladder's 288 lines 281 are C's byte for byte, 7 in classes); the 16 controls on the transcripts are refused.

- **Entered: 7,382 of its 25,867 Rust functions with a symbol**, by one of the six boots, in 895 units of 1,285 that have such a function (`boots/alp-7/entered.tsv`), 3,166 by the ladder's boot alone. **Of 18,485 the boots say nothing.** By where the units are from:

  | from | Rust functions with a symbol | entered by the ladder's boot | by any of the six | units entered |
  |---|---|---|---|---|
  | alp-4 | 2,839 | 600 | 1,211 | 99 of 118 |
  | lot 1 | 2,324 | 388 | 921 | 95 of 95 |
  | lot 10 | 2,250 | 500 | 982 | 92 of 92 |
  | lot 12 | 2,691 | 457 | 1,140 | 99 of 99 |
  | lot 13 | 2,767 | 437 | 1,177 | 97 of 97 |
  | lot 14 | 958 | 4 | 4 | 3 of 93 |
  | lot 15 | 918 | 2 | 2 | 1 of 94 |
  | lot 16 | 2,272 | 283 | 669 | 103 of 103 |
  | lot 17 | 1,899 | 144 | 466 | 102 of 102 |
  | lot 18 | 2,360 | 166 | 460 | 103 of 103 |
  | lot 19 | 1,678 | 185 | 350 | 101 of 101 |
  | lot 20 | 1,406 | 0 | 0 | 0 of 95 |
  | lot 21 | 1,505 | 0 | 0 | 0 of 93 |

  Lots 14, 15, 20 and 21, 4,787 functions, are units that no boot of the C kernel enters, but for four.
- **Whole and in part:** 1,314 units are whole. 2 keep 6 functions in C, by name in `alp-7.left.tsv`. 18 others make a run-time size check fewer than gcc's (`alp-7.less.tsv`, `plan/checks-less.tsv`). Where a count of calls says fewer, the branches that lead to a call are counted too: gcc and rustc share one call between checks,
  each in its own way, so fewer calls alone don't say that a check is missing.
- **Printed and not in it:** `net/core/sock` and `net/xdp/xsk` as in alp-6, `io_uring/openclose` and `io_uring/rsrc` for the same cause (`__check_object_size` asked of a size that gcc sees to be a constant), `arch/x86/kernel/irq_64` as before. All stay in C, and so does `kernel/sched/core`, which is to be a rung by itself.
- **One call goes to another function than in C:** `mm/vmscan`'s random numbers, as in alp-6.
- **Size checks that the Rust alone makes:** 105 functions (`alp-7.checks.tsv`, `more`). Not each was read.
- **C's names:** 349 static functions have other arguments than their C and 240 leave one unread, in 332 units (`alp-7.args.tsv`); 349 stand as `NAME.isra.0`, 18 as `NAME.rust.0`.
- **Sizes that c2r lost on the way**, where gcc could have checked: 440 in 117 units (`alp-7.lost.tsv`), a lower bound.
- **Programs of our own on it**, those of alp-6, each held to the C kernel's transcript line by line. In five of six no place differs but for what two starts of the C kernel differ in. In the sixth, on signals, faults and states, **two lines come in the other order in two of its four runs**:
  the kernel's own line on a request by `/proc/sysrq-trigger` and the line that the program writes to the console right after. Two writers meet at one serial line, the console's printer and the terminal. The C kernel has that order as well, in 1 of 14 starts, and alp-6 in 4 of 6 further ones: the order is no result of a function.
  That it comes more often with Rust in the kernel was seen; why was not looked for. The programs enter 638 functions that the six boots don't; with them 907 units are entered.
- **No trap of a left-out assertion is found reached by a call of the Rust** (`bin/lib/trapcheck.py`, its third version, over exactly the texts linked): 1,408 traps, 3,474 calls that don't come to one, none that does, 6 it can't tell, 5 traps in functions that nothing in the Rust calls. (The count has
  `io_uring/openclose` and `io_uring/rsrc` in it, which are not linked.) The 6 were read, each copies no more than there is room for: alp-6's five, and one in `fs/notify/inotify/inotify_user` (16 bytes of 16). It follows no call from the shim's C. Four units whose object keeps such a trap are linked by a line of `plan/traps-kept.tsv`:
  `drivers/rtc/interface`, `kernel/bpf/cgroup`, `net/mptcp/ctrl` and `net/ipv6/ip6mr`.
- **Not for an IBT processor**, as before: no boot ran on one.
- **Not done for it yet:** the comparison with the C kernel by calls.

## alp-8: 2,227 units, all but two

`results/k4/alp-8.*`, `results/k4/build-alp-8.edn`, `results/k4/boots/alp-8` (2026-12-28). Every C unit of this configuration but `kernel/sched/core` and `arch/x86/boot/startup/sev-startup`: alp-7's and 893 more, the scheduler's other files, the memory management, the entry from user space, the network's core among them. A first link
of 2,226 units booted at the first try, and so did this one. 52,648 functions (13,143,701 bytes) of the image are rustc's, 42 are compiled from C beside them. The ladder's boot and the five others pass the judge, 0 problems (of the ladder's 288 lines 281 are C's byte for byte, 7 in classes); the 26 controls on the transcripts are refused.
The driver's whole set of controls was run once with this driver: 21 of 21 as they must be.

**What it is not:** most of its Rust has never run. It says that the kernel boots and does what these six boots ask, not that 2,227 units are right.

**Its link's intermediates are gone** (`vmlinux.o`, the exports' object, the version's stamp, the BTF objects; deleted on 2026-12-28 and not made again, for alp-9 has taken its place). Its image, `System.map` and `vmlinux` stay. The way to make them again, not tried: in a checkout of its own, so that `results/base-alp.tsv` here stays alp-9's, `bin/ladder --ref alp base results/k4/build-alp-8.edn` sets the 2,227 texts of its record as the base, and `bin/ladder --ref alp batch NAME --base --accepted --no-search` links and boots just these; 6 GiB of memory for each trial.

- **Entered: 17,276 of its 49,748 Rust functions with a symbol**, a little over a third, by one of the six boots, in 1,785 units of 2,175 that have such a function (`boots/alp-8/entered.tsv`), 7,476 by the ladder's boot alone. **Of 32,472 the boots say nothing.** By where the units are from:

  | from | Rust functions with a symbol | entered by the ladder's boot | by any of the six | units entered |
  |---|---|---|---|---|
  | alp-4 | 2,839 | 600 | 1,211 | 99 of 118 |
  | lot 1 | 2,419 | 420 | 962 | 99 of 99 |
  | lot 2 | 2,697 | 542 | 1,205 | 99 of 99 |
  | lot 3 | 2,923 | 661 | 1,349 | 100 of 100 |
  | lot 4 | 2,295 | 410 | 966 | 96 of 96 |
  | lot 5 | 2,347 | 363 | 929 | 95 of 95 |
  | lot 6 | 2,526 | 496 | 1,019 | 98 of 98 |
  | lot 7 | 2,810 | 405 | 1,083 | 98 of 98 |
  | lot 8 | 2,305 | 358 | 865 | 97 of 97 |
  | lot 9 | 2,595 | 628 | 1,301 | 99 of 99 |
  | lot 10 | 2,418 | 533 | 1,052 | 95 of 95 |
  | lot 11 | 2,842 | 331 | 934 | 97 of 97 |
  | lot 12 | 2,691 | 457 | 1,139 | 99 of 99 |
  | lot 13 | 2,950 | 460 | 1,265 | 99 of 99 |
  | lot 14 | 958 | 4 | 6 | 4 of 93 |
  | lot 15 | 918 | 2 | 2 | 1 of 94 |
  | lot 16 | 2,272 | 283 | 669 | 103 of 103 |
  | lot 17 | 1,899 | 144 | 466 | 102 of 102 |
  | lot 18 | 2,360 | 166 | 460 | 103 of 103 |
  | lot 19 | 1,765 | 213 | 393 | 102 of 102 |
  | lot 20 | 1,406 | 0 | 0 | 0 of 95 |
  | lot 21 | 1,513 | 0 | 0 | 0 of 94 |

  Lots 14, 15, 20 and 21, 4,795 functions, are units that no boot of the C kernel enters, but for five. The number moves by a few from boot to boot: the first link's entered 16 more, slow ways of locks and a watchdog's timer that are taken only when two things meet.
- **22 functions are not in Rust, in 6 units** (`alp-8.left.tsv`; they are compiled from C beside the Rust):
  - *by a symbol, a name or a form that c2r has no Rust for* (7): `memcmp` as `drivers/pnp/pnpacpi/rsparser` has it; `copy_workqueue_attrs`, `wq_calc_pod_cpumask`, `apply_wqattrs_prepare`, `init_cpu_worker_pool` in `kernel/workqueue`; `fortify_memset_chk`, `fortify_memcpy_chk` in `lib/string_helpers`;
  - *by an array of variable length* (4): `do_int80_emulation`, `fred_int80_emulation`, `__do_fast_syscall_32` in `arch/x86/entry/syscall_32`; `do_syscall_64` in `arch/x86/entry/syscall_64`. **So each system call of a 64-bit program still passes one function in C**;
  - *by variable arguments* (3): `btf_show`, `btf_type_seq_show_flags`, `btf_type_snprintf_show` in `kernel/bpf/btf`;
  - *not yet* (8): `vendor_resource_matches`, `pnpacpi_parse_allocated_vendor` in `rsparser`; `apply_workqueue_attrs_locked`, `workqueue_apply_unbound_cpumask`, `workqueue_unbound_housekeeping_update`, `workqueue_set_unbound_cpumask`, `cpumask_store` in `kernel/workqueue`; `memcpy_and_pad` in `lib/string_helpers`.
- **Whole and in part:** 2,161 units are whole. The 6 above keep functions in C. 38 others make a run-time size check fewer than gcc's, each with its function and the size that is missing in `alp-8.less.tsv` (`plan/checks-less.tsv`): `arch/x86/kernel/apic/vector`, `arch/x86/kernel/cpu/mtrr/generic`, `arch/x86/kernel/head64`, `arch/x86/xen/enlighten_pvh`, `drivers/acpi/acpica/utids`, `drivers/base/devres`, `drivers/cpufreq/cpufreq`, `drivers/iommu/iommufd/main`, `drivers/misc/mei/client`, `drivers/net/hyperv/netvsc_drv`, `drivers/net/netkit`, `drivers/rtc/sysfs`, `drivers/xen/events/events_base`, `drivers/xen/xenbus/xenbus_comms`, `fs/kernfs/symlink`, `fs/select`, `kernel/auditsc`, `kernel/bpf/bpf_insn_array`, `kernel/bpf/cfg`, `kernel/bpf/hashtab`, `kernel/bpf/mprog`, `kernel/params`, `kernel/power/main`, `kernel/printk/printk`, `kernel/trace/ring_buffer`, `kernel/trace/trace`, `kernel/trace/trace_kprobe`, `lib/dim/net_dim`, `lib/maple_tree`, `lib/xxhash`, `mm/vmalloc`, `net/bpf/bpf_dummy_struct_ops`, `net/core/gro`, `net/core/skbuff`, `net/devlink/param`, `net/ipv4/devinet`, `net/ipv4/fib_semantics`, `net/ipv4/ip_tunnel_core`.
- **A check of a copy more than gcc's, in 22 other units** (60 functions, `plan/copies-kept.tsv`), which don't count as whole either: `fs/file_attr`, `fs/namespace`, `fs/nsfs`, `fs/open`, `fs/xattr`, `io_uring/openclose`, `io_uring/rsrc`, `kernel/bpf/check_btf`, `kernel/bpf/syscall`, `kernel/nstree`, `kernel/seccomp`, `kernel/sys`, `mm/mempolicy`, `net/core/sock`, `net/ipv4/ip_sockglue`, `net/ipv4/ping`, `net/ipv4/raw`, `net/ipv4/tcp`, `net/ipv6/ipv6_sockglue`, `net/ipv6/raw`, `net/mptcp/sockopt`, `net/socket`. `__check_object_size` is asked where gcc's object doesn't ask, and could refuse a copy that C lets pass. For each function it was read
  where the kernel's side of the copy lies and why the check lets it pass; a line holds for one text only. **The boots, our programs and QEMU's machines enter 35 of the 60** (the six boots alone 14), and in none does the kernel refuse a copy; the judges look for its message in every start. For the other 25 there is the reading alone. The rule is the project's own and **waits for a decision**.
- **Read before the link:** each name that gcc's object asks for and the Rust's doesn't, and the other way round (`alp-8.names.tsv`, `plan/names-known.tsv`): 5,919 in 1,721 units and 4,107 in 1,527, each of a known cause, 0 open. One known cause sends a call elsewhere than in C: `mm/vmscan`'s random numbers, as in alp-6.
- **No trap of a left-out assertion is found reached by a call of the Rust** (`bin/lib/trapcheck.py`, its third version, over exactly the 2,227 texts linked): 2,919 traps, 7,994 calls that don't come to one, none that does, 16 it can't tell, each read (alp-7's six, the others by their lines in `plan/traps-kept.tsv`), 12 traps in functions that nothing in the Rust calls.
  It follows no call from the C beside the Rust. 16 units whose object keeps such a trap are linked by a line of `plan/traps-kept.tsv`.
- **Less hardened than the C:** 9,480 functions have no stack protector where gcc's have one, and no unit's Rust clears the registers at a return (`alp-8.unhardened.tsv`): stable rustc has neither option (`plan/ROAD.md`).
- **Size checks that the Rust alone makes:** 233 rows (`alp-8.checks.tsv`, `more`, those of a copy not counted). Not each was read.
- **C's names:** 842 static functions have other arguments than their C and 502 leave one unread (`alp-8.args.tsv`); 843 stand as `NAME.isra.0`, 43 as `NAME.rust.0`.
- **Sizes that c2r lost on the way**, where gcc could have checked: 1,141 in 265 units (`alp-8.lost.tsv`), a lower bound: 103 units were printed before c2r told of it.
- **Programs of our own on it**, those of alp-6 and alp-7, each held to the C kernel's transcript line by line. In five of six no place differs but for what two starts of the C kernel differ in. In the sixth, on signals, faults and states, the two lines at `/proc/sysrq-trigger` come in the other order in two of its four runs, as in alp-7 and, at times, in C
  (above, "alp-7"); the lines are the same. The programs enter **2,110 functions that the six boots don't**; with them 1,796 units are entered.
- **On QEMU's thirteen machines with real devices** (`plan/Q35.md`, `ref/q35/alp-8`), with one processor and with two, it says what C's kernel says there: 26 of 26 transcripts equal beyond the classes. They bring the reach to **21,822 of 49,677 functions, in 1,911 of 2,175 units**. **27,855 functions, more than half, and 264 units have not run once.**
- **A difference that a program can see: 1,972 names more in the kernel's own table**, `NAME.c2r_weak` beside the weak `NAME` (520 system calls, 611 other functions or data, 841 of the `__pfx_` places before functions; 206 of these places have the long name alone). It is our printer's helper, left in the object, not the C's.
  Tried in a guest (`init/names.c`, `results/k4/boots/alp-8/names.txt`): `/proc/kallsyms` lists them, 173,226 names against 163,867 (by kind below), and **the kernel calls such an address by the long name**: a kprobe set on the address of `__x64_sys_sysfs` stands as `__x64_sys_sysfs+0x4` in the C kernel's list and as
  `__x64_sys_sysfs.c2r_weak+0x4` in ours. A search by the usual name still finds it. That stack traces show the long name too follows from the same lookup; none was made. Mended for the next kernel: the driver takes the helper out of the object and refuses a unit that keeps one (`k3.two_names`).
- **28,304 names in its table are not C's** (`System.map`, 173,230 names against 163,871; 15,197 of C's are missing in ours). 11,634 are string constants (`c2r_str_N`, which gcc doesn't name), 4,496 variables local to a function under c2r's name for them, 1,972 the weak helpers above, 953 other names in rustc's own spelling, most of them parts of a
  variable that LLVM split. 6,384 are C's own names, with their `__pfx_`, of functions that gcc inlined everywhere and rustc did not. 1,381 are `NAME.isra.0` and `NAME.rust.0`, 1,322 functions that c2r makes beside the C's, the rest a hundred and more of other kinds.
- **The order of some tables is not C's**, a difference that a program can see in part. The entries are the same in each. Elsewhere than in C's image stand 293 of 359 of `__setup` and `early_param`, 219 of 294 module parameters, 1,617 of 1,669 trace events, 702 of 716 of their enumerations, 353 of 443 system calls' trace records, 770 of 788 raw tracepoints for BPF,
  153 of 210 names closed to kprobes, 7 of 11 early consoles. In C's order stand all initcalls, PCI fixups, tracepoints' pointers, `__modver`, processor vendors, APIC drivers and security modules. Within a unit rustc sorts by the mangled names (for `__setup` seen in 69 of 69 units); and it marks these sections "retain", so that the linker puts the part of the unit still in C, `kernel/sched/core`, at the end.
  *Read, not run:* no parameter of the command line is taken by another function for it. Where one string begins another and the two have changed places (19 pairs), the function itself refuses the longer word (`ro`, `rootwait`, `tp_printk`), or the match is exact. `earlycon=uart` takes the entry with an empty "compatible" in both; a search of that table by "compatible", as a device tree makes it, was not looked at.
  What a program sees (`init/tables.c`, `results/k4/boots/alp-8/tables.txt`): `available_events`, `printk_formats` and the list of dynamic debug lines (`__dyndbg`, in another order in 198 of 304 units) hold C's lines in another order, so an event has another id. The list of names closed to kprobes has 712 names against 707: five are places that only ours has.
  **For the next kernel the driver puts each unit's part of a table into the order of C's object** (`bin/lib/tables_in_order.py`), and refuses a unit whose entries are not C's. Tried with all of alp-8's units in a test kernel: it boots, the judge passes, in the image no entry of any of these tables stands elsewhere than in C's, and the three files are C's line for line. The names of the string constants, of functions' own variables and the weak helpers are mended there too: 11,692 names that are not C's are left of the 28,304.
- **Where gcc knows an argument for constant and our Rust does not, another function is called**, in 562 units at least (`alp-8.names.tsv`; what differs without a call isn't seen there). The result is the same, the way isn't: another allocator's entry, another count of random bits.

  | what gcc knows | gcc calls | ours calls | units |
  |---|---|---|---|
  | the size of a `kmalloc` | `__kmalloc_cache_noprof` | the way for a size known only when it runs | 516 |
  | the length of a string for `seq_puts` | `seq_write` | the length counted when it runs, then the same | 82 |
  | the ceiling of a random number | `get_random_u8`, `_u16`, `_u32` | `__get_random_u32_below` | 5 (10 functions) |
  | family and hook of a question to netfilter | nothing for an empty list | the list is asked | 2 |
  | a delay | `__const_udelay` | `__udelay` | 1 |
- **No place left empty where an assertion's call stood is found reached** (the arm64 host's `emptycheck`, over exactly the 2,227 texts): of 840 texts with a table of such places 55 have one that hangs on a size handed down; none comes, two are unsaid, both in `kernel/workqueue`, where the condition contradicts itself (read). 1,387 texts have no table; 1,293 take no such size, for 94 the table was made from the text: 20 places, two reached, the outer `if` whose checks are gone (read).
- **Not for an IBT processor**, as before: no boot ran on one.
- **The comparison with the C kernel by calls has begun and does not pass** (`results/compare/alp-8.tsv`): every eighth unit, 300 million instructions of a boot of some 2,541 million. It was made with the older judge, which doesn't see control instructions, such as `invlpg` or a write to CR3, nor the interrupt flag (`plan/COMPARE.md`, "What the older comparison doesn't see"); the stricter one has not been run on this configuration. 21,995 calls of 284 functions were judged, with **6,781 differences**, and the order of events differs in 796 places. By cause:
  - 4,627 hold an address on the kernel's heap, all after one place. A random number for the reclaim's lists is drawn with 32 bits where C draws 8 (`mm/vmscan`, above), so all later ones are others. **That explains only a part:** with `mm/vmscan` in C, a kernel made for this test alone, 3,074 remain.
    The next place found is the list of names closed to kprobes. It takes one object of the heap for each name, 403 in ours and 398 in C, for ours has other names there. That the 3,074 come from it is not shown.
  - 1,906 are of the image itself: 992 of functions that decode the kernel's own code, 914 of the kernel's own names and their sizes.
  - 246 are of the clock, one step ahead in ours. The same list is the cause: with it switched off in copies of both test images they ask the machine the same 22,534 things in the same order.
  - 2 single ones, read: the place of a page beside the per-CPU data, and an instruction patched in another place of a function.

  **No wrong behaviour is found so far, and most of the boot and seven eighths of the units are not compared.**

## alp-9: 2,229 units, every C unit of this configuration

`results/k4/alp-9.*`, `results/k4/build-alp-9.edn`, `results/k4/boots/alp-9` (2026-12-28). **Every C unit of Alpine's configuration is in Rust here**, but for ten functions of four units; `kernel/sched/core` and `arch/x86/boot/startup/sev-startup` are the two that alp-8 had in C. It booted at the first try. 52,135 functions (13,224,906 bytes) of the image are rustc's, 32 are compiled from C beside them.
The ladder's boot and the five others pass the judge, 0 problems (of the ladder's 288 lines 281 are C's byte for byte, 7 in classes); the controls on the transcripts are refused. The assembly files of the kernel and the text of its `asm` statements are the kernel's own.

**What it is not:** as with alp-8, most of its Rust has never run, and no comparison with the C kernel by calls is made yet. What isn't said here is as in alp-8.

- **New against alp-8:** the two units, and 33 others with another text: 27 of the 38 that made a size check fewer, `kernel/workqueue` and `lib/string_helpers` (now without a function in C), and `mm/slub`, `mm/vmscan`, `net/ipv6/addrconf`, `net/netlink/af_netlink`. **`mm/vmscan` still draws its random number with 32 bits where C draws 8**, as in alp-8: that isn't mended here. The other 2,194 have alp-8's very texts. All 2,229 were printed from `gcc -E`'s text (each print's own record).
- **Entered: 17,416 of its 49,599 Rust functions with a symbol** by one of the six boots, in 1,786 of 2,176 units that have such a function (`boots/alp-9/entered.tsv`), 7,589 by the ladder's boot alone. **Of 32,183 the boots say nothing.** By where the units are from:

  | from | Rust functions with a symbol | entered by the ladder's boot | by any of the six | units entered |
  |---|---|---|---|---|
  | alp-4 | 2,834 | 601 | 1,212 | 99 of 118 |
  | lot 1 | 2,415 | 420 | 963 | 99 of 99 |
  | lot 2 | 3,165 | 651 | 1,329 | 100 of 100 |
  | lot 3 | 2,914 | 661 | 1,350 | 100 of 100 |
  | lot 4 | 2,295 | 411 | 967 | 96 of 96 |
  | lot 5 | 2,339 | 363 | 929 | 95 of 95 |
  | lot 6 | 2,523 | 496 | 1,020 | 98 of 98 |
  | lot 7 | 2,796 | 405 | 1,084 | 98 of 98 |
  | lot 8 | 2,300 | 358 | 869 | 97 of 97 |
  | lot 9 | 2,593 | 629 | 1,302 | 99 of 99 |
  | lot 10 | 2,415 | 534 | 1,052 | 95 of 95 |
  | lot 11 | 2,346 | 331 | 934 | 97 of 97 |
  | lot 12 | 2,684 | 457 | 1,140 | 99 of 99 |
  | lot 13 | 2,942 | 460 | 1,269 | 99 of 99 |
  | lot 14 | 958 | 4 | 6 | 4 of 93 |
  | lot 15 | 917 | 2 | 2 | 1 of 94 |
  | lot 16 | 2,261 | 283 | 669 | 103 of 103 |
  | lot 17 | 1,892 | 144 | 466 | 102 of 102 |
  | lot 18 | 2,356 | 166 | 460 | 103 of 103 |
  | lot 19 | 1,759 | 213 | 393 | 102 of 102 |
  | lot 20 | 1,382 | 0 | 0 | 0 of 95 |
  | lot 21 | 1,513 | 0 | 0 | 0 of 94 |

  `kernel/sched/core`, new here, stands in lot 2: 125 of its 480 functions are entered. `sev-startup` has none that the count can stop at.
- **Ten functions are not in Rust, in 4 units** (`alp-9.left.tsv`):
  - *by an array of variable length* (4): `do_int80_emulation`, `fred_int80_emulation`, `__do_fast_syscall_32` in `arch/x86/entry/syscall_32`; `do_syscall_64` in `arch/x86/entry/syscall_64`. **So each system call of a 64-bit program still passes one function in C**;
  - *by variable arguments* (3): `btf_show`, `btf_type_seq_show_flags`, `btf_type_snprintf_show` in `kernel/bpf/btf`;
  - *by a symbol* (1): `memcmp` as `drivers/pnp/pnpacpi/rsparser` has it; *not yet* (2): `vendor_resource_matches`, `pnpacpi_parse_allocated_vendor` there.
- **Whole and in part:** 2,176 units are whole (2,180 until 13:23 UTC on 2026-12-28: four checks were found too weak, below). The 4 above keep functions in C. 23 others make a run-time size check fewer than gcc's (`alp-9.less.tsv`, each with its function and the size that is missing): `arch/x86/kernel/cpu/mtrr/generic`, `drivers/acpi/acpica/utids`, `drivers/base/devres`, `drivers/cpufreq/cpufreq`, `drivers/iommu/iommufd/main`, `drivers/misc/mei/client`, `drivers/net/hyperv/netvsc_drv`, `drivers/net/netkit`, `drivers/rtc/sysfs`, `drivers/xen/xenbus/xenbus_comms`, `fs/select`, `kernel/bpf/cfg`, `kernel/params`, `kernel/trace/ring_buffer`, `kernel/trace/trace`, `kernel/trace/trace_kprobe`, `lib/maple_tree`, `mm/vmalloc`, `net/core/skbuff`, `net/devlink/param`, `net/ipv4/devinet`, `net/ipv4/fib_semantics`, `net/ipv4/ip_tunnel_core`. The other 15 of alp-8's 38 have all of gcc's checks now. 22 others make a check of a copy more than gcc's (`plan/copies-kept.tsv`), the same as in alp-8; that rule still waits for a decision.
- **Four units make a size check that is weaker than gcc's** (`alp-9.less.tsv`, "weaker"; found by reading, the driver counts places and can't see it): with a negative number C stops the kernel, the Rust goes on. `lib/kobject_uevent` (`init_uevent_argv`, `buflen`), `kernel/auditsc`, `kernel/power/main`, `kernel/trace/trace_events`; in the last three the code can't make the number negative. Past the end of the buffer all four stop as C's do. c2r is cured since; the units are to be printed again.
- **Two units stand with an older text by choice:** `kernel/trace/trace`, because the newer print left five of its functions in C, and `net/core/skbuff`, whose newer print was not ready. Both are among the 23.
- **The linker's tables are C's**, entry by entry and in C's order, in the image: options, initcalls, PCI fixups, parameters, trace events and their enumerations, system calls' trace records, tracepoints, names closed to kprobes, consoles, exported names. In a guest (`init/tables.c`, `boots/alp-9/tables.txt`) `available_events`, the trace events' numbers, `printk_formats` and `dynamic_debug/control` are C's line for line. `kprobes/blacklist` has 712 names against C's 707: five are places that only ours has. `/proc/kallsyms` lists 159,816 names against 163,867.
- **11,776 names in its table are not C's**, of 159,820 (alp-8: 28,304). 5,322 are C's own names of functions that gcc inlined everywhere and rustc did not, with 3,175 `__pfx_` places before them; 1,328 are helper functions that c2r makes, in rustc's spelling, 1,299 for `NAME.isra.0`, 86 for `NAME.rust.0`; 372 are names of C that stand here oftener. No string constant and no weak helper is left in it.
- **Read before the link:** gcc's objects ask for 5,902 names that the Rust of 1,723 units doesn't, the Rust of 1,529 units for 4,106 that gcc's don't, each of a known cause, 0 open (`alp-9.names.tsv`).
- **No trap of a left-out assertion is found reached by a call of the Rust** (`bin/lib/trapcheck.py`, over exactly the 2,229 texts linked): 2,924 traps, 8,017 calls that don't come to one, none that does, 19 it can't tell, in 13 units, each read, 12 in functions that nothing in the Rust calls. Of the 35 new texts none has an empty place that is found reached.
- **Less hardened than the C:** 9,569 functions have no stack protector where gcc's have one, and no unit's Rust clears the registers at a return (`alp-9.unhardened.tsv`). 1,150 sizes that c2r lost are named, in 260 units (`alp-9.lost.tsv`), a lower bound: 103 units were printed before c2r told of it.
- **Functions declared to stop the compile, or to warn, when a call of them is left:** asked of the preprocessed texts of all 2,229 units (2,097 and 132, two runs of one program). 15 such names were found; three have a body in the unit that defines them (`__read_overflow2_field` and `__write_overflow_field` in `lib/string_helpers`, empty; `__warn_flushing_systemwide_wq` in `kernel/workqueue`, whole in the Rust and called nowhere there). None is a name of a gcc builtin; none is `const` or `pure`, read in one declaration of each.
- **C's names:** 844 static functions have other arguments than their C and 506 leave one unread (`alp-9.args.tsv`).
- **Programs of our own on it**, each held to the C kernel's transcript line by line: six starts, those of alp-8. In five no place differs. In the sixth the two lines at `/proc/sysrq-trigger` come in the other order, as in alp-7, alp-8 and, at times, in C; the lines are the same. The programs enter **2,109 functions that the six boots don't**; with them 1,797 units are entered. **Of 30,038 functions, three in five, neither says anything.**
- **Where gcc knows an argument for constant and our Rust doesn't, another function is called**, as in alp-8 (the table there); only the units printed anew take gcc's way. Tried over all 2,229 units with the next printer: in three the call stays another one, because gcc kept a function of its own between (`kernel/workqueue`'s `alloc_workqueue_attrs_noprof` and `workqueue_sysfs_register`, `arch/x86/events/intel/core`'s `intel_pmu_init`, `drivers/tty/hvc/hvc_xen`'s `xencons_probe`).
  No check is more or less there: ours calls the general `__kmalloc_noprof` with the same size and flags, where gcc's takes the size's cache, or in `intel_pmu_init` the large allocator at one place, directly.
- **Not for an IBT processor**, as before: no boot ran on one. **Not done for it yet:** QEMU's machines and the comparison by calls; the numbers in `plan/Q35.md`, `plan/NET.md`, `plan/DEVICES.md` and of the Lisp machine are alp-8's.

### Which of Alpine's hardening options alp-9's Rust has

Read in the 2,229 objects that were linked, the Rust's beside gcc's, 2026-12-28, where a count is given; else from the options the two compilers get (`bin/rust-sysroot`) and its probe.

**It lacks:**

- `STACKPROTECTOR_STRONG`, a guard word before the return address: none in the Rust; gcc puts it into 9,847 functions of the same units.
- `ZERO_CALL_USED_REGS`, registers cleared at a return: none in the Rust, all of gcc's units have it. rustc has no option for it (LLVM has a way: `plan/HARDENING.md`).

**It has it in part:**

- `FORTIFY_SOURCE`, sizes checked as the kernel runs: there, but 23 units make a check fewer than gcc's and four a weaker one (named above). How many sizes c2r lost beside these is known only as a lower bound (`alp-9.lost.tsv`).
- `BUG()` and `WARN()`, the kernel's own assertions: there, but seven checks of a pointer's alignment in six units are gone, because rustc takes the pointer for aligned (`plan/bugs-less.tsv`, "promise"). Counted again on 2026-12-30 in the objects of
  alp-11: the six of the kernel itself are there, in the same functions as gcc's; the seventh, in the module dm-io, is still gone.

**It has it:**

- `MITIGATION_RETHUNK`, returns through a thunk: every return but one, which is bare in gcc's too (`__static_call_return`).
- `MITIGATION_RETPOLINE`, no plain call through a pointer: none but those through `pv_ops`, which gcc's has too.
- `X86_KERNEL_IBT`, a mark where a call through a pointer may land: 25,953 of 28,400 global functions in the Rust, 25,954 of 28,405 in gcc's. Never tried on a processor that checks it.
- `CALL_PADDING` and `MITIGATION_CALL_DEPTH_TRACKING`: 16 bytes before each function, as gcc's; asked of the probe, not counted here. Whether the kernel used it in a boot was not looked at.
- `INIT_STACK_ALL_ZERO`, local variables begin as zero: c2r writes the zeros into the Rust.
- `RANDOMIZE_KSTACK_OFFSET`, a random step of the stack at a system call: it is in the functions of `arch/x86/entry` that are still C, for this very reason.
- `HARDENED_USERCOPY`, `LIST_HARDENED`, `INIT_ON_ALLOC_DEFAULT_ON`, `SLAB_FREELIST_RANDOM`, `VMAP_STACK`: the kernel's own code, translated with it. That each acts as in C was not tried one by one.
- The other mitigations for processors (`MITIGATION_...`): the kernel's own code and assembler; the messages at the start name the same ones as C's.

**Off in the C reference too:**

- `GCC_PLUGIN_LATENT_ENTROPY`: on in the kernel that Alpine ships, off here on both sides (above).
- `RANDOMIZE_BASE` and `RANDOMIZE_MEMORY`, the kernel at a random address: built in on both sides, switched off by `nokaslr` in every boot of the ladder. No boot of the ladder has tried it with units in Rust.

## alp-9b: alp-9 with 101 units printed anew

**It boots, 2026-12-28, and passes the same six boots:** 281 of 288 lines of the ladder's boot byte for byte, 7 in classes; the five others as the C kernel's; the controls are refused. It is a step on the way to the next kernel, so that 101 texts of the newest c2r meet a boot before several hundred more are printed by it.

- **What is new:** 94 of the 101 units have another text than in alp-9, seven came out the same. The new ones take gcc's answer where gcc knows an argument for a constant, where that can be proved from gcc's object. `mm/vmscan` draws 8 random bits as C does.
- **What each such answer rests on** is in `alp-9b.proofs.tsv`, a line for each call: 1,188 in 96 of the units. For 942 the only proof is that gcc's object holds no copy of the function called, so gcc put it into each caller and saw the constant (`copy`); for 23 the names speak for it too, but not for this one call (`alike`); for 223 gcc's object also names what only that way leads to (`names`). Both kinds count as proof (the user, 2026-12-28).
- **Whole and in part:** 2,177 units are whole. The same 4 keep ten functions in C; 22 make a run-time size check fewer than gcc's and 4 a weaker one (`alp-9b.less.tsv`); 22 make a check of a copy more. `kernel/trace/trace` makes all of gcc's checks now and has no function in C. In that count `kernel/bpf/cgroup` stood as whole although one name in it was marked as not read; so 2,176 was right on the day. It is read since: `__write_overflow_field`, a function of the kernel that does nothing, behind a comparison that no caller makes true (`plan/names-known.tsv`).
- **Panics of Rust's library called from `.noinstr.text` and its like,** where C calls nothing: 14 places in 6 units (`drivers/cpuidle/cpuidle` 8, `arch/x86/kernel/cpu/mce/core` 2, `kernel/entry/common`, `arch/x86/mm/cpu_entry_area`, `arch/x86/kernel/nmi`, `arch/x86/entry/entry_fred` 1 each), counted on 2026-12-28 in the newest object of each unit, which for some is newer than this kernel's. The kernel ends there, so they are let pass (not ruled); from the next kernel on the driver names each in the unit's line with its count (`checks.panics`). Any other call out of such a section to what the translation added stops the unit.
- **What the boots enter:** 17,405 of the 49,600 Rust functions with a symbol, in 1,785 of 2,176 units; the ladder's boot alone 7,590. The other two thirds this can't judge.
- **Traps of left-out assertions**, over exactly the 2,229 texts: 2,941, none that a call is found to come to, 19 it can't tell, in the same 13 units as in alp-9, each read.
- **The linker's tables are C's**, entry by entry and in C's order, in the image.
- **Read again for the new texts:** 21 lines on copies in five units (in 19 of the functions the Rust is the one read before, in two only constant answers differ), five units' kept traps, four size checks that share a call or come second.
- **Its 101 texts were printed while c2r had a fault, and none of them has a place that it hits.** It was in c2r since 2026-12-28, 07:58 UTC, and was found after this kernel had booted: where a run-time check asks how much is left behind a place that was reached by a step back, c2r says 0 and gcc knows the rest. This concerns a structure's last array reached through a pointer, and a row of a member at a fixed index. **A check could stop a sound kernel there.** Looked for in all 101 texts, by a script and by reading what it found, not in gcc's objects: every place where such a size is reckoned steps forward or not at all. alp-9 has no text from after that commit.
- **Not done on it:** programs of our own, the tables in a guest, QEMU's machines, the comparison by calls. No boot ran on an IBT processor.

## alp-10: no function in C

`results/k4/alp-10.*`, `results/k4/build-alp-10.edn`, `results/k4/boots/alp-10` (2026-12-29). **Every function of the 2,229 C units is in Rust**; alp-9 had ten in C. It booted at the first try. The ladder's boot and the five others pass the judge, 0 problems (of the ladder's 288 lines 281 are C's byte for byte, 7 in classes); the controls on the transcripts are refused.
Beside alp-9b no line of the six logs is new; those that differ are the clock's, the image's size (1 KiB of code more) and where one line cuts into another.

**What is in C still: 31 statics in 21 units, 16 asm statements in 5.** The statics are tables and variables whose first value c2r couldn't write (16 of the 31 have a number turned about by `__builtin_bswap`, six are tables of processors); the statements are all `rep; vmmcall`, a call to the hypervisor of an AMD machine; none of the 12 that the count can stop at was entered. The kernel's assembly files and the text of its `asm` statements are its own, as before.

**What it is not:** two thirds of its Rust have not run in the boots, and no comparison with the C kernel by calls is made yet. No boot ran on an IBT processor.

- **New against alp-9:** 779 units have another text, 733 against alp-9b; the other 1,450 have alp-9's very text.
- **gcc's answers for constant arguments** are in `alp-10.proofs.tsv`, a line for each call: 3,907 in 597 units. For 2,613 the only proof is that gcc's object holds no copy of the function called (`copy`); for 74 the names speak for it too, but not for that call alone (`alike`). 1,118 have a second proof by what gcc's object names (`names`), 54 by what it does not name (`lacks`). 48 are `open`: one letter given to `seq_puts`. Each was read; gcc's object calls `seq_putc` or `seq_write` there, and the text written is the same.
- **Size checks as the kernel runs:** 2,206 units make all of gcc's. 22 make one fewer in some place (`alp-10.less.tsv`, each with its function and the size that is missing): `drivers/acpi/acpica/utids`, `drivers/base/devres`, `drivers/cpufreq/cpufreq`, `drivers/misc/mei/client`, `drivers/net/netkit`, `drivers/rtc/sysfs`, `drivers/xen/xenbus/xenbus_comms`, `fs/select`, `kernel/bpf/cfg`, `kernel/params`, `kernel/trace/ring_buffer`, `kernel/trace/trace_kprobe`, `lib/maple_tree`, `mm/vmalloc`, `net/core/skbuff`, `net/devlink/param`, `net/ethtool/netlink`, `net/ipv4/devinet`, `net/ipv4/fib_semantics`, `net/ipv4/ip_tunnel_core`, `net/ipv6/addrconf`, `net/netlink/genetlink`. One asks with a wider bound, `drivers/dma-buf/sync_file`. The four units that asked more weakly in alp-9 are printed anew by a c2r without that fault.
  Of the 22, `net/ipv6/addrconf`, `net/netlink/genetlink` and `net/ethtool/netlink` lost theirs in the newer print only. c2r is cured since; the cure goes into the next kernel.
- **A check of a copy more than gcc's:** 17 units, each read (`plan/copies-kept.tsv`).
- So **2,180 units are whole**: no part in C, no size check fewer or wider. The 17 that check a copy more are counted in.
- **Traps of left-out assertions**, over exactly the 2,229 texts: 2,920; 8,064 calls that don't come to one, none that does, 15 it can't tell, in 12 units, each read.
- **Entered:** 17,409 of the 49,615 Rust functions with a symbol by one of the six boots, in 1,785 of 2,176 units that have such a function; 7,589 by the ladder's boot alone (`boots/alp-10/entered.tsv`).
- **Programs of our own**, seven in six starts, those of alp-9, each held to the C kernel's transcript. With one processor (`kdvmm`) three starts are C's line for line; in one the two lines at `/proc/sysrq-trigger` come in the other order, as in alp-7 to alp-9 and, at times, in C; one start lost 25 lines of the log that the kernel dropped, as C's do, and is the same but for them.
  The last differed in two of five starts: a queue's counters said 5 frames and 254 bytes, C's record 4 and 184. The frame more is an IPv6 router solicitation, 70 bytes, which goes by a timer with a random wait. Asked for with 400 rounds of the same four frames and the interface's own count of solicitations beside them, **C's kernel gives the same 5 and 254, in two rounds, both of them ones in which it sent one**; with solicitations switched off neither kernel does in 400 rounds. So it was the program's race. The program now switches them off there (`init/net/more.c` has the same part and the same cure); since then five starts of alp-10 and five of C say what C's record says. They enter 2,121 functions that the six boots don't, and with them 1,797 units are entered. Of some 30,000 functions neither says anything.
- **With two processors**, on QEMU's q35 under `/dev/kvm`: the same six starts, each held to two starts of C (`bin/lib/judge_deep.py`: what C says alike twice must be ours). No complaint of the kernel in any. Three are the same. In two only the first line is cut at another place by the kernel's own. In the sixth, a state of the clock is read while a second is left out: 5, 4, 5 where C's two starts said 5. The program asks every 20 ms, and the kernel says 4 only until the next tick, a millisecond at most. Asked without a pause, both kernels say 5, 4, 5 there, twice each, and 5, 3, 5, 4, 5 where a second is put in.
- **With the 25 modules in Rust** (`plan/MODULES-ALP.md`) in the places of C's: `bin/boot-ko`'s five boots (`openrc`, `units`, `modules`, `more`, `ko`) pass, 0 problems (`boots/ko-25-alp-10`). ext4's `extents` and `super` have functions in C there. Since then all 123 units are in Rust alone, and the five boots pass again (`boots/ko-25-rust`).
- **The programs for the network, the devices and the rest of the kernel** (`init/net`, `init/devs`, `init/deep`) are not run here; their results on this kernel stand in `plan/NET.md`, `plan/DEVICES.md` and `plan/DEEP.md` when they are there.
- **The linker's tables are C's**, entry by entry and in C's order, in the image; not looked at in a guest. **Names:** 49,554 functions stand under C's names, 872 of them as `NAME.isra.0`, 43 as `NAME.rust.0`; 11,801 names of 159,818 are not C's.
- **Less hardened than the C**, as alp-9: no stack protector and no cleared registers in the Rust (`alp-10.unhardened.tsv`). 1,966 sizes that c2r lost are named, in 347 units (`alp-10.lost.tsv`), more than before because more units were printed since c2r tells of them.
- **New here, `c2r_down`:** `arch/x86/entry/syscall_64` and `syscall_32` move the stack by a random step at each system call, in a small naked helper of c2r's in `.noinstr.text`. It has no 16 bytes of padding in front. (Corrected on 29 December: nor has any function that c2r writes as assembly alone, 667 in 134 units: the wrappers that hand on a return address or a frame too. The driver had not told c2r of `-fpatchable-function-entry`; alp-11 has them.) By memory of the kernel's code only its counting of call depth (`retbleed=stuff`) would write there; that is neither looked up nor tried, and no boot here used it.

**For the next kernel:** the padding of `c2r_down`, together with the hardening; the statics and the `asm` statements; the three units above.

## alp-11: no part of the C units in C

`results/k4/alp-11.*`, `results/k4/build-alp-11.edn`, `results/k4/boots/alp-11` (2026-12-29). **In the 2,229 C units of vmlinux nothing is C any more: no function, no variable, no `asm` statement.** alp-10 had 31 variables in 21 units and 16 statements in 5. It booted at the first try. The ladder's boot and the five others pass the judge, 0 problems (of the ladder's 288 lines 281 are C's byte for byte, 7 in classes); the controls on the transcripts are refused.

**What isn't Rust in this kernel, and what is open:**

- **vmlinux's 55 assembler files** are assembler, and the text of the `asm` statements in the C units is the kernel's own, in Rust's `asm!`. Two C files that the build writes or stamps at the link have no function (the exported symbols, the version).
- **What is built apart and packed in or around it is C by gcc and assembler:** the setup code (20 C files, 4 assembler files), the unpacker (16 and 6) with EFI's stub (21 C files), the real-mode trampoline (6 and 7), the vDSO that programs run (7 and 5, for 64 and 32 bits).
- **12 units make one run-time size check fewer than gcc's** in some place; they are named below.
- **15 traps of left-out assertions can't be told** by the checker, in 12 units: each read, none comes.
- **Not hardened:** no stack protector and no cleared registers in the Rust (`alp-11.unhardened.tsv`); the same texts compiled hardened are a kernel of their own, `alp-11h`, below. Two thirds of its Rust have not run in the boots. No boot ran on an IBT processor.

**At a prompt:** the sessions `run` and `words` of the Lisp machine (https://github.com/arbace/lisp-machine) on alp-11 say what Alpine's kernel in C says, line for line, 43 and 169; its other sessions were not run on it.

- **New against alp-10:** 174 units have another text: the 26 with a part in C, those with a size check fewer that c2r has learned, and 134 with entries that c2r writes as assembly. The other 2,055 have alp-10's very text.
- **Room before each function:** C's kernel is built with `-fpatchable-function-entry=16,16`: 16 bytes before each function, and a row that names them in `__patchable_function_entries`, from which objtool makes the name `__pfx_NAME`. In alp-10 c2r's own entries had neither, 667 functions in 134 units. Now they have both. In the linked kernel, of the 44,605 functions that have the room in C and stand once in both kernels, none lacks it (alp-10: 646), and no `__pfx_` name of C's is missing (alp-10: 646).
- **113 of the texts are completed by a script.** c2r wrote the room first and the row later (which c2r made which text: `results/k4/build-alp-11.edn`). For the units printed between the two, 517 entries, a script put in the row and its label, and nothing else. `alp-11.completed.tsv` has c2r's head, and the sums of c2r's text and of the linked one. Twelve units and 32 texts of Arbace's own fixtures were printed by both ways: the same, byte for byte. In 21 more units the rows are c2r's own.
- **`net/ipv6/mcast`** was printed with answers c2r had kept from an earlier print, before the last fault of that keeping was cured. The arm64 host printed it twice more with the cured c2r, with the keeping and without: the same text, byte for byte, as in this kernel.
- **Weak functions:** eight have no `__pfx_` name in their own object though gcc's has it: `crash_smp_send_stop`, `panic_smp_redirect_cpu`, `panic_smp_self_stop`, `nmi_panic_self_stop`, `arch_contended_release_trace_reg`, `arch_irq_work_raise`, `stop_machine_yield`, `execmem_arch_setup`. A weak function stands under two names at one address there, and objtool gives the name to one of them. The linked kernel has every one that C's has.
- **Size checks as the kernel runs:** 2,216 units make all of gcc's, each with gcc's bound; `drivers/dma-buf/sync_file` makes them all too, one with a wider bound. 12 make one fewer in some place, alp-10's 22 without ten; none is new (`alp-11.less.tsv`, each with its function and the size that is missing): `drivers/acpi/acpica/utids`, `drivers/base/devres`, `drivers/cpufreq/cpufreq`, `drivers/misc/mei/client`, `drivers/xen/xenbus/xenbus_comms`, `kernel/trace/ring_buffer`, `kernel/trace/trace_kprobe`, `lib/maple_tree`, `net/core/skbuff`, `net/ipv4/devinet`, `net/ipv4/fib_semantics`, `net/ipv4/ip_tunnel_core`. **A check of a copy more than gcc's:** 17 units, each read (`plan/copies-kept.tsv`); they are counted as whole.
- **gcc's answers for constant arguments** are in `alp-11.proofs.tsv`, a line for each call: 4,098 in 617 units; `copy` 2,789, `names` 1,130, `lacks` 57, `alike` 74, `open` 48, the words as for alp-10.
- **Traps of left-out assertions**, over exactly the 2,229 texts: 2,941; 8,152 calls that don't come to one, none that does, 15 it can't tell. Where c2r left an empty branch in the place of a compile-time check, 10 more can't be told, in `kernel/bpf/verifier`, `kernel/cgroup/cpuset` and `mm/khugepaged`; the branch does nothing either way.
- **Entered:** 17,419 of the 49,615 Rust functions with a symbol by one of the six boots, in 1,786 of 2,176 units that have such a function; 7,594 by the ladder's boot alone (`boots/alp-11/entered.tsv`).
- **Programs of our own**, alp-10's seven in six starts. With one processor (`kdvmm`) all six say what C's kernel says, line for line; in one the kernel dropped 23 lines of its log, as C's does at times. They enter 2,120 functions that the six boots don't, and with them 1,797 units are entered. With two processors, on QEMU's q35 under `/dev/kvm`, each held to two starts of C (`bin/lib/judge_deep.py`): four are the same. In the two that write to `/proc/sysrq-trigger` the kernel's lines are cut into the program's at other places, as C's two starts are between themselves, and the judge says so. With those lines, the counts of dropped messages and the line ends taken out, one is C's letter for letter, and the other differs from C's first start only where C's second does. No complaint of the kernel in any.
- **The 25 modules in Rust, and the programs for the network, the devices and the rest of the kernel**, are not run on it here.
- **Names:** 49,553 functions stand under C's names, 872 of them as `NAME.isra.0`, 43 as `NAME.rust.0`. 1,983 sizes that c2r lost are named, in 349 units (`alp-11.lost.tsv`).
- **The same by both linkers** (2026-12-29): its final link again, from its own `vmlinux.o` and types, with the options and the script on record and the table of names made anew from its System.map: GNU ld 2.45.1 and Arbace's linker give the same file of 99,945,552 bytes, relocations included. Behind the build's last steps GNU ld's is alp-11's `vmlinux` (`7c85b879a0bf...`). `ld -r` for `vmlinux.o` and the vDSOs' links were not tried here.


## alp-11h: alp-11's texts, hardened

`results/k4/build-alp-11h.edn`, `results/k4/alp-11h.*`, `results/k4/boots/alp-11h` (2026-12-29), made by `bin/hardened-kernel` (`plan/HARDENING.md`) from alp-11's list. **All 2,229 units compiled with the stack protector and the cleared registers**, as the C is; the texts are alp-11's, every one, and every object was made anew. What isn't Rust in it, and its open points but for the hardening, are alp-11's. The one command stopped at its last check but one here, and the steps after it were run one by one; it has since run from start to end on a small kernel (`plan/HARDENING.md`).

Function by function beside gcc's objects: `plan/HARDENING.md`.

- **Boots:** the ladder's at the first try, 0 problems; that run's transcript wasn't kept, so `alp-11h.txt` is a second start of the same image, with the same answer. The five others pass too, 0 problems, and the controls are refused. In three of them the memory line says 1,008 K less available than C's: 252 free pages that lie on the processor's own list and that this line doesn't count. The judge refused that at first; it now knows this one amount in this one line. C's kernel has the same step between two of its own boots (`plan/K0.md`). Entered: 17,421 of the 49,615 functions.
- **No return clears a result:** 6,545 returns in the image go by a piece that clears registers, each held to the type of gcc's function (`bin/lib/results_kept.py`); a planted one is told.
- **Registers left behind a return where gcc clears them:** none in the 2,229 units (`harden.py left`). The check named 74 at first, all in c2r's own entries: they clear the register and then give their frame back, and it looked only at the last instructions. Each of the 74 was read in the linked image and is cleared; the check now steps over those lines.
- **A smashed stack** (`bin/boot-smash --image`) is caught by name, in a module of C and in one of Rust, and no register is left behind the function; the same two modules without the hardenings crash and leave six, as they must.
- **Room and names:** of the 44,605 functions with 16 bytes before them in C none lacks them.
- **Size:** `bzImage` 13,574,656 bytes, alp-11's 13,242,880, C's 13,169,152; `.text` 16,737,640, 5.0 % more than alp-11 and 5.9 % more than C.
- **`init/deep`**, its ten sets once with one processor and once with two: all 20 starts came to their end, and no difference from C is the hardening's (`plan/DEEP.md`).
- **Not compared call by call** (`plan/HARDENING.md` says why).
- **Programs of our own**, those of alp-11: with one processor all six starts say what C's kernel says, line for line; in one 12 lines of the log were dropped. With two processors two are the same. In the other four, lines of the kernel and of the program stand cut into each other, or one before the other, at other places, as C's own starts have it between themselves; the judge says so. With those lines taken out, all that the programs say is what one of C's two starts says too. No complaint of the kernel in any.

**What rests of both kernels:** 12 units with one size check fewer than gcc's, 11 with the text that is printed for `drivers/acpi/acpica/utids` since (a later c2r has the rule for its three checks); and `bin/hardened-kernel`, which has not run whole on all units, only on a small kernel. The kernel after them, over the shared crate, is the next section.

## alp-12: over one crate for the headers, and alp-12h, hardened

`results/k4/alp-12.*`, `results/k4/build-alp-12.edn`, `results/k4/boots/alp-12`, and the same of `alp-12h` (2027-01-01), made by `bin/shared-print` (`plan/CRATE.md`). **All 2,229 C units of vmlinux are in Rust, with no part of them in C.** What isn't Rust in it is what isn't in `alp-11`. The Rust was printed anew by Arbace: 2,223 units by `b0cd468ad0`, five by `6bfa4c360f` (`kernel/sched/fair`, `lib/generic-radix-tree`, `lib/list_debug`, `net/core/net-sysfs`, `net/sched/cls_api`), which cures three faults of the first: it left to C a function whose call of an assertion stands in an arm of a switch that no run comes to; it ended on a number that no long holds; it gave up a question that takes more than two million steps, seven functions left to C, one by `082d4a9ad6` (`drivers/acpi/acpica/dsmthdat`), which cures one fault of the first: it read a string's first byte where C reads four bytes of it as one number, so the names of a method's arguments and locals were wrong.

- **The six boots pass on both.** They enter 17,285 of the 49,311 Rust functions of `alp-12` that have a symbol, and 17,289 of 49,337 of `alp-12h`.
- **Three of the wide program's 992 lines depend on time**, with gcc's kernel as with ours: repeated alone, they strayed in 10 of 1,396 passes with gcc's kernel and in 5 of 1,246 with ours. Two of 120 whole boots of `alp-12`, as it was before one unit was printed again (below), were refused: one for such a line, the other for a line we didn't keep. None of 98 boots of gcc's kernel was. The recorded boot has every line (`plan/WIDE.md`).
- **Not hardened, the plain one:** 9,572 functions have no stack protector where gcc's have one, so a function that writes past its own stack isn't noticed there, and no unit's Rust clears the registers at a return (`alp-12.unhardened.tsv`).
- **The crate:** each unit was compiled from its whole text too, and no unit's code differs. The crate is made by `5a8622ecb5`: a function whose local has the name of an object that stands beside it in the crate stays in its own unit, six functions in two units do; so does one that names an object through a wrapper which only that unit has around it, nine functions; and of a helper of the translator's with two texts the crate has the one that most units have, two helpers. Its machine code is compared by `f0c4f66406`: it pairs the room before a function by that function and not by an assembler's label, looks at every section of a name and not at the last alone, and takes an address that is one object's end and another's begin for either.
- **Hardened by one command**, `bin/hardened-kernel --crate`: its judgements all hold, the smashed stack among them. Of `alp-12h` as it was before one unit was printed again (below) it ran twice: after the first call two of the judgements refused the kernel, and both times the judge was wrong, not the kernel. It didn't know the names of five functions, and took a register for left behind that is 0 there. Both were cured, with controls, and the second call made the same image, byte for byte. Of this image it ran once, and nothing was refused.
- **Size checks as the kernel runs:** 13 units make one fewer than gcc's in some place (`alp-12.less.tsv`): `drivers/base/devres`, `drivers/cpufreq/cpufreq`, `drivers/misc/mei/client`, `drivers/rtc/sysfs`, `drivers/xen/xenbus/xenbus_comms`, `kernel/cgroup/cgroup-v1`, `kernel/trace/ring_buffer`, `kernel/trace/trace_kprobe`, `lib/maple_tree`, `net/core/skbuff`, `net/ipv4/devinet`, `net/ipv4/fib_semantics`, `net/ipv4/ip_tunnel_core`.
- **One debug record more than gcc's:** `drivers/acpi/processor_driver` keeps the record of a debug message that this configuration never prints; gcc drops it with the message. It is one more line in `dynamic_debug/control` (`plan/tables-kept.tsv`).
- **The 25 modules**, the files of `alp-11` as they are, not hardened: five boots pass on each of the two (`boots/ko-25-alp-12`, `ko-25-alp-12h`).
- **Short of memory**, no difference from gcc's kernel was seen (`results/pressure/alp-12.tsv`). Three lists of reads on a machine of 256 MiB, ten starts of each kernel at the same moment and with the same memory to give out: a disk read past the room there is, hot pages among cold ones, and pages mapped as code and as data. How many pages come back from the disk differs up to tenfold from start to start with either kernel, so this tells a large difference and not a small one. At first `alp-12` seemed to read more; that was its image, 2 MiB larger, and too few starts. And one pair of 3.3 GB machines that linked a kernel and compiled a file by Arbace: in both, the session's own watcher ended the same step, because pages were read again too fast. Not tried: swap, several processors, limits of a control group. All of this ran on `alp-12` as it was before one unit was printed again, below.
- **A fault of the translator's that no boot showed.** It was found after all boots and sessions had passed, by running the functions of both images on the same memory; that comparison is newer than these records and isn't described here yet. In `drivers/acpi/acpica/dsmthdat` C reads a string's four bytes as one number, twice, and our Rust read the first byte alone. So the 15 names that ACPI gives a method's arguments and locals had one letter of four. The wrong name reaches only diagnostic text; no lookup, comparison or path uses it. The same text stood in `alp-6` to `alp-11`, whose records stay as they were. It is cured in Arbace's `082d4a9ad6`; the unit was printed again by it, and both kernels were linked, booted and judged anew. The new `alp-12` also ran once on QEMU's q35 beside gcc's kernel, where the kernel calls an ACPI method with four arguments: no difference beyond the known classes of lines.
- **Not done with it:** programs of our own, other devices, several processors, the test on drawn inputs, the comparison call by call. All of these were done with earlier kernels, whose Rust is an earlier print. Whether a function's code is the same as in `alp-11` has not been counted.

## Not reachable here

Code that no boot on these machines enters, though Alpine's configuration has it: it is read and compiled, and links; nothing here has run it.

- **AMD's memory encryption** (`arch/x86/coco/sev/svsm`, `arch/x86/coco/sev/vc-handle`, and the way in `arch/x86/boot/startup/gdt_idt` that is taken when a handler is given): no machine here has it. In the last one `startup_64_load_idt` makes two calls that K0's and B4's kernels, built without it, don't have on that way. They run at physical
  addresses, on the page tables the kernel was entered with; by the boot rules those map the whole image, and the calls are relative. Read by the ladder's side (2026-12-28), not run. `gdt_idt` is in Rust since alp-8.
