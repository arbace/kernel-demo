# All of Alpine's units as Rust: the bulk print

**Done: all 2,229 units are printed, and stand in Rust in one kernel since 2026-12-28 (`alp-9`, `plan/ALP.md`).** This page is how the print was planned and run.

Prepared on 2026-12-27; gcc's object stands beside each text (`--accepted`).

**Heads.** Lots 1, 19, 20 and 21 are printed by one state of Arbace, every other lot by a later one (`heads.tsv` names both). The later head has the cures of two faults that the first has silently: an array of no size lost a last element
written as empty braces, and an initializer that reads its own variable read zeroes. Both are searched for in every print of the first head, in the objects by size and in the texts.

**Two hosts.** Lots 14 to 21 are printed on another machine, an arm64, and taken in with `adopt`, which holds each unit to the text and gcc's object it was sent with. Three control units come first, equal byte for byte on both. `bin/ladder` sets
`C2R_LEAVE=1`; lots 19 to 21 were printed without it by an oversight, so a unit with a refused function was refused whole there: those seven are printed again. A unit without one has the same Rust either way (checked on the three controls).

**The sizes lost** (a column of `table.tsv`): before a later change of c2r the count can be too low. c2r wrote no row where a block of a known size comes into memory by another way than the asking function's own plain
store. The Rust is right until a length really overflows. The units that ask for a size are printed again after that join, by a list.
`bin/print-bulk` (its header has the verbs and options) prints every C unit of a reference, a lot at a time, into `bin/ladder`'s cache, where the batches find the prints with `--any-print`.

**The units.** The driver knows 2,227 units of C of the reference `alp`. 104 are left out: those that `alp-3` has with no function in C. The remaining 2,123 stand in 21 lots of 99 to 108, in this order (`ref/reach-alp.tsv`: which
functions some boot of the C kernel enters):

| lots | units | kind |
|---|---|---|
| 1 to 13 | 1,291 | a boot enters it |
| 14, 15 | 215 | no boot enters it |
| 16 to 19 | 411 | a driver that a boot enters |
| 20, 21 | 206 | a driver |

Each lot has large and small units alike, the small ones first. Units that `alp-3` has in part are in the lots; so are those of later kernels.

**What a lot leaves.** `table.tsv`: whole, part or refused, the functions in C and why, the sizes lost, the options that are not in it, the Rust's digest; beside them the two sums the arm64 side asks for: of the
unit's text (`gcc -E`) and of gcc's object of that text. The object is the reference's own, objtool's work in it, read in its build and never copied (`objects.tsv` has its path). All sums are taken.

**A run-time size check fewer than gcc's** makes a unit `part`, not whole, though all its functions are Rust: gcc knows an object's size when the kernel runs and c2r does not. `compile` finds them (`checks.fewer`: the checks by their
kind, the warnings by their field's line), `plan/checks-less.tsv` has each one read, with the function and the size that is missing. By it 20 of the 506 units printed at 2026-12-27 18:25 UTC are in part. The sizes that c2r says it lost are fewer.

**Disk.** A print is 0.38 MB on average (721 prints: the Rust 0.34, the shim's C 0.04), so a lot takes about 40 MB, all of them 0.85 GB. The objects made from them would be about as much again. The run stops by itself
below 27 GiB free.

**Time.** Measured in the trial of 2026-12-27 on eight small units, a light process of one thread and at most 2 GiB, the host busy: one unit a process 56 to 145 s, 114 s on average; four units in one
process 246 s, 62 s a unit. Larger units take longer: for all of them the estimate is 45 h on one thread, +-40 %, and 58 s for each start of a process. So the light way takes about three hours a lot, some 65 h
in all, which is too long. What shortens it:

1. Several processes of one thread under a ticket, not several threads: measured with GOMAXPROCS=2, three units each alone in a process, 2, 3 and 4 GiB of GOMEMLIMIT: 187, 123, 111 s of processor time for
   block/blk-stat, 434, 197, 194 s for bpf/bpf_iter, 613, 309, 272 s for core/neighbour; the collector took 11 to 22 % with 2 GiB, 5 to 7 % with 3. So 3 GiB a process. Eight threads in one process of 8 GiB printed 7 units
   in 15 minutes. `--once --prints 2 --chunk 5 --threads 1 --gib 4 --seconds 540` in a ticket of 8 GiB: the first ten units of
   lot 1 took 7.7 minutes, 2 to 188 s each, and neither process went over 3.5 GiB. A unit that uses up half of the 9 minutes and is still not finished is listed (`slow.tsv`) and printed alone by a run with `--slow`.
2. c2r compiled (`bin/core-kernel c2r-exe`; when this was written it had never run): expected 2 to 3 times faster again. Its build needs 28 GiB of memory and 28 GB of disk.

**To start it**, with `ARBACE` a checkout at the head SHA and `KERNEL_DEMO_HEAVY` the wrapper of a light run:

    bin/print-bulk run --ref alp --head SHA --lots 1 --chunk 4

A file `stop` beside the table ends it between two processes; started again it goes on where it was. What a light process can't do in 2 GiB or 570 s is in the table as `no row`, for a ticket later.

## Decisions, not ruled

- **BP-D1** 27 GiB of disk stay free.
- **BP-D2** gcc's objects are named by path and sum, not copied.
- **BP-D3** units that a kernel has in part are printed again; only whole ones are left out.
