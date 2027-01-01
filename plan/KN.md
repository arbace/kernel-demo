# KN: units of the kernel by Arbace's own native back end

A third compiler for the ladder's units beside gcc and rustc: Arbace reads the unit's preprocessed C, builds its functions, writes machine code by
its own templates and the relocatable object by its own assembler (`bin/core-kernel native-obj`; Arbace's doc/core/KERNEL-NATIVE-SURVEY.md, whose
decisions KN-D1 to KN-D9 are recommendations, not ruled). gcc's preprocessor, objtool, Kbuild and binutils' ld still stand on either side.

    bin/run-k3 pp ID...              the unit's text, by its digest
    bin/run-k3 native ID...          WORK/n/ID.o, objtool's step run on it, and its record
    bin/run-k3 native-compare ID...  its names and sections beside gcc's
    bin/run-k3 native-harness ID...  harness/ with this unit's object against C's; ID=MUTANT plants a fault, which must be refused
    bin/run-kh native [-r] ID...     the third voice: the generated harness (KHARNESS.md) with this unit's object in the place of rustc's, on the Rust's own cases
                                     and seed, its statics too; ID=MUTANT must be refused; results/kh/native.tsv
    bin/run-k3 native-rung NAME ID...   then boot NAME and judge NAME, as any rung
    bin/run-k3 native-mutant NAME ID MUTANT   a rung with a planted fault, which the judge must refuse

`K3_REGS=body` asks the back end's register allocator (KN7); each object's record and the build's say so.

| rung | units | the boot |
|---|---|---|
| `native-1` | `lib/ctype.c`, `sort.c`, `hexdump.c`, `cmdline.c`, `kstrtox.c`: 64 functions, 27,254 bytes in vmlinux, each found there with our object's bytes | the reference's transcript at both command lines, 0 problems (`results/k3/native-1.txt`, `native-1-options.txt`) |
| `native-2` | those and `string.c`, `bitmap.c`, `find_bit.c`, `llist.c`, `refcount.c`, `rbtree.c`, `list_sort.c`, `ratelimit.c`: 306 functions, 83,614 bytes, inline assembler among them | both command lines, 0 problems |
| `native-3` | the same thirteen with the register allocator, `K3_REGS=body`: 306 functions, 69,724 bytes | both command lines, 0 problems (`results/k3/native-3.txt`, `native-3-options.txt`) |
| `native-4` | 482 of the 541, and 12 of the 15 outside them (the wrapper's, the vDSO's, the build's tables), the register allocator off: 29,871 functions, 6,227,618 bytes; linked and packed by Arbace's own `kernel-build` after the recorded commands, no gcc, make or binutils called; what stands in it from the recorded build are gcc's objects of 59 units of C and those of the assembly files | both command lines, 0 problems (`results/k3/native-4.txt`, `native-4-options.txt`) |
| `native-5` | all 541 (540 given to the build as objects, the vDSO's image compiled by it), and the wrapper's eight, the vDSO's three and the build's table outside them: every unit of C of 64 bits in the image, 487 of the 552 with the register allocator (`--regs body`), 65 without; 41,019 functions, 8,169,489 bytes; of the image's code 8,467,778 bytes are our compiler's (the space between functions counted), 24,206 assembly, none gcc's; linked and packed by Arbace's own `kernel-build`. From the recorded build are gcc's: the setup part's 20 units of 16 bits, the texts of assembly that three units of constants are read off, and the table of exports (`.vmlinux.export.c`) | both command lines, 0 problems (`results/k3/native-5.txt`, `native-5-options.txt`) |
| `native-6` | the same units, all 552 with the register allocator, and each static call seen by objtool: a call through a function's own address (`(&f)(x)`) is a direct call now. `native-5` had no entry in `.static_call_sites` where gcc's kernel has 208, so every static call went through its trampoline; `native-6` has 91, for the same 50 keys (gcc's others are copies of functions put in place). 40,101 functions, 7,767,654 bytes; `_text` to `_etext` 7,493,536 bytes (`native-5` 7,888,208). Nothing of the size work is in it: it is the base line for that | both command lines, 0 problems (`results/k3/native-6.txt`, `native-6-options.txt`) |
| `native-7` | the same units, all compiled anew: with the register allocator, and static functions put in the place of their calls (`--place`); and the setup part's 20 units of 16 bits, gcc's until now. **No C unit in the image is gcc's**: of the 1,126 files of the build none is copied from the recorded one; the `.S` files are assembled by Arbace's assembler, everything is linked by Arbace's linker, and the build's five helper programs are made and run by Arbace too. 17,517 functions, 6,162,047 bytes; `_text` to `_etext` 5,810,640 bytes (`native-6` 7,493,536, gcc 1,490,688). One unit, `kernel/events/core.c`, and the setup part come from a later commit of Arbace than the other 551; `:units` and `:beside` in the build's record name it for each | both command lines, 0 problems (`results/k3/native-7.txt`, `native-7-options.txt`). `kdvmm` enters behind the setup part, so that part has a boot of its own: under QEMU 11.1.4 with its BIOS (emulated, `-m 128`) the transcript (`native-7-bios.txt`) is that of gcc's K0 there (`native-7-bios-gcc.txt`), 14 lines of the BIOS's memory map among it, but for clocks and the kernel's own sizes. Control: with the setup's `main` halted nothing is printed. |
| `native-7-sort-mutant` | `native-7` with one branch of `lib/sort.c` turned (`branch:__sort_r:1`) | refused by the judge at both command lines: nothing is printed, the boot stands until its time is up (`results/k3/native-7-sort-mutant.txt`). The rung differs from `native-7` in that one object |
| `native-sort-mutant` | `lib/sort.c` with one branch turned (`branch:__sort_r:1`) | refused by the judge, 70 problems (`results/k3/native-sort-mutant.txt`): the memory map's gap and a processor's id come out of a wrong order |

**Was the planted object in the kernel?** Arbace's `kernel-build` passed over an object with a planted fault at first and took gcc's in its place, without a word, so every
earlier control was gone through on 2026-12-27. None went that way: `native-sort-mutant` and `mutant-string` were linked by Kbuild, which has the object laid into its tree, and are refused
by the judge, today again (70 problems; no line printed); `bin/ladder --plant` lays the object there itself and refuses a link in which Kbuild compiled the C again; the sixteen faults in
`native-5` were linked from a list of members in which the unit must stand, and each image's bytes were compared with the unchanged one's. The first `native-7-sort-mutant` was such an empty
control, and was thrown away. The good kernels were asked the same: every function of the objects as Arbace's compiler wrote them stands in the image, 40,159 of `native-6` and 17,575 of
`native-7` (its 541 units; `native-5`'s image is gone, its log names what was copied: the units its row names). The planted `__sort_r` is in the control's image and not in `native-7`'s.

**The stack of `native-7`.** Its frames together are 1,256,528 bytes (`native-6` 2,198,360; gcc 361,928). In the two boots the deepest task used 5,272 of its 16,384 bytes
and the interrupt stack 2,928; every stack's end word stood. On paper two paths of calls pass 16,384 bytes: `do_syscall_64` 18,744 (`native-6` 22,184, gcc 9,704) and
`start_kernel` 17,384 (gcc 8,496). No boot came near them. `results/k3/native-7.paths.tsv` lists both, function by function, with what each frame holds (kept registers, slots,
C memory) and gcc's frame of the function of the same name: the list to cut from.

The harness calls each unit the same as gcc's (100 functions, 0 differ) and refuses each with a planted fault: a byte of `ctype`'s table (2 functions and the
table differ), one branch of `sort` (4 functions differ), of `cmdline` (2), of `hexdump` (1), of `kstrtox` (26).

`lib/ctype.c` is data alone, its table and its export byte for byte gcc's. A unit is whole or has no object: one function the back end refuses refuses
it, by name. The thirteen objects' text is 72,001 bytes, 5.0 times gcc -Os's 14,392 (6.0 times without the register allocator).

## How fast the prompt answers on each kernel

On 2026-12-29 the Lisp machine (https://github.com/arbace/lisp-machine) was seen to answer much faster on its own kernel, `b4-own` (B4 compiled by Arbace's own back end), than on `alp-11`, Alpine's configuration in Rust. The same short session on four kernels (`bin/prompt-speed`: 24 short lines, three
times a start; three starts of each kernel in turn; one processor, 1,536 MiB, fresh disks) says why: **it was the monitor, neither a kernel nor its configuration.** After each byte on the serial line
`kdvmm` searched all that the guest had ever sent for the line that ends a machine. That took up to 90 % of the instructions of an answer, more the longer the text was, and Alpine's configuration has said
twice as much by the first prompt (17 kB, B4 9 kB). Now each line is asked once, when it ends (`vmm/ends.go`).

From Enter to the next prompt, the 24 lines together, medians in ms:

| the monitor | B4 by gcc | `b4-own` | Alpine's by gcc | `alp-11` | ours / gcc, B4 | Rust / gcc, Alpine's | the configuration alone, by gcc |
|---|---|---|---|---|---|---|---|
| before (`results/speed/prompt-1229-before.tsv`) | 943 | 937 | 1,065 | 1,129 | 0.99 | 1.06 | 1.13 |
| now (`results/speed/prompt-1229.tsv`) | 548 | 660 | 553 | 559 | 1.20 | 1.01 | 1.01 |
| now, million instructions in kernel mode, the host's in them | 75 | 137 | 84 | 84 | 1.84 | 1.00 | 1.13 |

- **Rust against gcc** makes no difference here, in time or in instructions.
- **Our compiler against gcc** does: about 1.2 in time. The host was busy, and single rounds gave from 1.1 to 1.4; the instructions are steadier. A program started, `(run "/arbace" ...)`, takes 4.9 times the
  instructions in kernel mode. Its time moves too much here to compare: medians of 0.5 to 1.3 s, following the host's page faults.
- **Where they go**, by looking each millisecond where the guest stands: for the short lines both B4 kernels stand mostly at the same few places, the timer's and the serial line's registers, where each
  access leaves the guest. When a program is started, clearing pages is first in both. What ours has on top is no single function: page faults and mappings go through many small functions that gcc puts in
  their callers and we call (`const_folio_flags`, `ptep_get`, `__pte_offset_map`, `zap_present_ptes`).
- **Start to prompt can't be compared by time on this host**: one kernel took from 7 to 27 s. 98 % of that spread follows the number of exits from the guest, some 70 to 85 microseconds each, most of them the
  host giving memory that is touched for the first time. In instructions: B4 12.8 thousand million by gcc and 15.5 by ours, Alpine's 15.8 by gcc and 14.7 in Rust.

`bin/prompt-speed --judge FILE.tsv A/B` shows it all: also the time of a key's echo (2 ms on each), the processor's time and the exits.

## The Lisp machine's kernel, the trial before

`b4-native-1` is B4 (`plan/B4.md`) with **all 785 of its 64-bit C units** compiled by Arbace's own back end, and the setup part's 20 of 16 bits: 25,700 functions, 9,542,382 bytes in
vmlinux. The assembly is assembled by Arbace's assembler, all links are its linker's; no gcc, make or binutils ran. Of the build's 1,382 files one is taken from gcc's build:
`arch/x86/include/generated/asm/orc_hash.h`, made by a script of the kernel whose text we don't read; what it holds is the SHA-1 of an empty text. Linked on 2026-12-28.

**It is a trial, because of the switches it was made with**: the register allocator (`--regs body`), static functions of every kind put in the place of their calls (`--place`), and no look
at the finished instructions (`--peep none`). The user decided the same day which of these a kernel object may have: the allocator, and functions that C's own word `always_inline` asks to be
put in their callers; the wide `--place` not. So this kernel is not the one to go on with. It was made again that way, from one commit: `b4-own`, 773 units, 40,946 functions, 6,315,146 bytes (`results/k3/b4-own.txt`: it passes the same judge). What follows is about `b4-native-1`. Its objects are of eight commits
(773 units of one state of Arbace, the others compiled again after a rule was added); `results/k3/b4-native-1.made.tsv` says of each file who made it, from which commit and with which switches.

| asked | the answer |
|---|---|
| the boot under `kdvmm`, against `ref/boot-b4.txt` | 124 of 130 lines byte for byte, 6 in classes, 0 problems (`results/k3/b4-native-1.txt`). The kernels with 368 and 773 units in Rust have the same two numbers. The lines in classes are of the same kinds, a clock and the sizes of memory; one line more differs in its size alone, the write-protected part, 12,288k for 6,144k |
| the control | one byte of `lib/sort.o` turned (the second conditional jump of `__sort_r`), all else the same: refused, 0 of 130 lines (`results/k3/b4-native-1-sort-mutant.txt`) |
| the setup part's 20 units | `kdvmm` enters behind them, so the kernel was started under QEMU and KVM through the BIOS too: 152 lines, as gcc's kernel gives there. What differs: the clock, the sizes of the kernel and of what it gives back, and the size of a file system in memory, which follows from the free memory |
| Alpine's own init and OpenRC, to the halt | twice on each kernel, in the same quarter of an hour: 189 lines each; ours beside gcc's 183 the same with the times left out, the six the clock's and the sizes' as above; no warning; `e2fsck` finds the disk clean, with as many files and blocks. Two runs of one kernel differ in the clock's line |
| the Lisp machine (https://github.com/arbace/lisp-machine) with its usual 1,536 MiB | `run`, `words` and `control` of `bin/boot-user` pass against the C kernel's records: 43 and 161 lines, the disk clean. With 768 MiB the prompt answers, but a second Arbace started from it had not come up when the 300 s were over; the second disk was read 9 million times by then. Too little memory for two is the likely cause; gcc's kernel was asked the same on 29 December and doesn't come to the end either |
| the prompt and its own kernel (`kernel`, `look`, `made`) | `kernel` and `look` pass: 746 units' 19,789 functions of the index stand in memory where the symbols say, and the forms, the C and the Rust of own and kernel functions are printed as recorded. `made` differs from the C kernel's record in one kind of place: its table sets each function made in the machine beside the one that runs, and there the sizes are ours (those of vmlinux's symbols), with one more function that gcc puts in its callers. The objects made in the machine are the host's by their digests |
| started by another kernel, and the kept disk (`kexec`, `kept`; 28 December, 14:16 to 14:27 UTC) | both pass against the records. Alpine's kernel of gcc's puts this one in its own place at the prompt: 55 lines the same, the note written before it is there after it, and 746 units' 19,789 functions stand where the symbols say. The kept disk outlives some seventy boots with pulled plugs and killed machines: 34 lines the same, in eleven minutes |
| the deepest stacks, of 16,384 bytes | our init with the disk: 7,880, interrupts 3,424. Alpine: 7,976 and 3,744. The Lisp machine with 768 MiB: 8,712 and 3,912. Every stack's end word stood |

**Made of what the record names?** Six objects were exchanged after the first link and the build taken up again, and a list of finished files can be old by then. `bin/native-held` holds such a
link by digests and bytes: 806 objects given; one compiled by the build itself all the same (the decompressor's `misc.o`); every loaded section of the others is the given object's, the 25,700
functions stand in vmlinux with their bytes, and bzImage's payload unpacked is this vmlinux's. Its two planted faults, an object exchanged after the link and a byte of the payload, are found.
Not held: the C text the objects were compiled from.

## Three voices

`results/kh/units.tsv` says what the Rust of a unit holds against gcc's object, `results/kh/native.tsv` what ours holds, on the same drawn cases: where both
hold a function, gcc, rustc over c2r and Arbace's back end say one thing of it. The two share Arbace's reader of C, so a fault there is seen by gcc's
object alone; from the checked tree on they share nothing but the analysis of object sizes and assertions.

23 units stand there, compiled with the register allocator: 205 functions, 202 held, 0 differ; the other 3 are void, no drawn input on which gcc's object ended. Thirteen are `native-3`'s, `lib/ctype.c` aside (it has no function);
the others are in no rung of this file yet: `lib/math/int_sqrt.c`, `reciprocal_div.c`, `gcd.c`, `lib/plist.c`, `errseq.c`, `siphash.c`, `lockref.c`, `rcuref.c`, `debug_locks.c`, `timerqueue.c` and `lib/crypto/chacha-block-generic.c`.

A planted fault in `lib/bitmap.c` (`branch:__bitmap_equal:0`) is refused: one function of 34 differs, the one it stands in. The two units of `arch/x86/boot/startup` compile too, with `-fPIC -mcmodel=small`; they are linked in no rung here.
