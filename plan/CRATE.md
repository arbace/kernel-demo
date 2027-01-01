# One crate for the headers: the run over the minimal kernel, its controls, and Alpine's kernel

Written 2026-12-28, 21:53 UTC, before the run; the run was on 2026-12-29 and is the next section. How the crate is made and what an object depends on: `plan/LADDER.md`, "One crate for the headers", and Arbace's
`doc/core/KERNEL-IDIOM-SURVEY.md` §11. The plan below it stands as it was written, its reckoned times beside the measured ones.

## The run (2026-12-29, 03:31 to 11:45 UTC)

**The minimal kernel with all 541 C units in Rust over one crate boots at both command lines, and its machine code is that of the whole texts.** Records: `results/k4/c-one.*`, `build-c-one.edn`, `results/compare/c-one.tsv`.

| | whole texts | over the crate |
|---|---|---|
| lines, all units | 3,017,110 | 845,377 in the units, 86,570 in the crate |
| of them what the headers gave | 2,171,733 | 86,570 |
| rustc, user and system | 744.1 s | 325.8 s, and 10.5 s for the crate |
| functions compared | 12,789 | 12,777 the same; 12 are copies that nothing calls, in one of the two alone |
| units whose code differs | - | 0 |

- **The 12 copies**: all in the whole texts' objects alone, each the end of a guard of c2r's runtime (`Cleanup`'s `drop`) that LLVM has put into its callers: two in `arch/x86/mm/tlb` (of `invlpgb_flush_all` and
  `invlpgb_flush_all_nonglobals`), two in `drivers/base/platform` (`device_match_driver_override`), one in `fs/file_table` (`file_ref_put`), five in `kernel/locking/mutex` (`get_task_blocked_on` and `clear_task_blocked_on` two each,
  `raw_spin_unlock_irqrestore_wake`), two in `kernel/sched/fair` (`attach_one_task`).
- **The boots**: the judge passes both, 127 of 134 and 131 of 138 lines byte for byte, 7 in classes each, as with b-one. 2,404 of 12,658 functions of the Rust were entered, in 330 of 524 units.
- **The comparison with C**: 303,733 calls of 1,476 functions, no difference in what they are given, give back and store. It was made with the older judge, which doesn't see control instructions, such as `invlpg` or a write to CR3, nor the interrupt flag (`plan/COMPARE.md`, "What the older comparison doesn't see"). The stricter judge has compared the same two kernels since (`results/compare/c-one-strict.tsv`): 90,470 such instructions, the same, and 3 stores told as moved, each put to a cause; what that doesn't see is on that page, too. The order of the calls: three functions that one compiler calls and the other has inline
  (`__runtime_fixup_ptr`, `__runtime_fixup_shift`, `rhashtable_jhash2`) are passed over now by lines of `plan/compare-told.tsv` (not ruled). With them 553,422 functions entered
  and bytes sent stand in the same order.
- **Told, not judged: 339 kinds of rows**, so the comparison ends as "told", never as "the same", until they are read. By `bin/lib/told_check.py`: 76 have a reason in B4's table, and for 4 of those (all `endless`) the
  reason doesn't hold here. The other 263: an argument that is an address in the stack 171, a name that several things have 55, places written while the kernel changes its own code 9, a thread's end 9, twelve sums over the whole
  run, and 7 single ones. A task of its own (the same day, later: by a judge that tells more, 413 rows, of which 223 have no reason, all of them pointers into a caller's frame: plan/COMPARE.md). b-one's record of 27 December says no difference and doesn't have these rows: the comparison didn't tell them then.
- **The same prints compiled from their whole texts** (`w-one`, nothing of it recorded but here): linked, booted and compared on the
  same day: both boots with the same lines and classes, the same 303,733 calls and 553,422 entries without a difference, a verdict for each unit as with the crate, and the same 339 kinds of told rows. The two kernels' symbols are the same
  but for the 12 copies; `.text` is 192 bytes shorter over the crate.

What the run asked for on the way:

- **A unit may name a local as an object of the crate's.** rustc refused two units (`arch/x86/events/intel/lbr`, `arch/x86/platform/pvh/enlighten`), where a structure and an object have one name. A unit now takes the type alone
  (`type N = kernel::N;`) where only the type is asked for; a local with the name of an object that the unit does take is refused by name (Arbace's survey §11.8; two faults, `share-name-twice` and `share-shadow`).
- **A print's key leaves the crate's factoring out** (`arbace.kernel.c2r.crate`), which no print runs: else a cure there prints 541 units again. The prints made until then were given their new keys, and one unit printed anew was
  byte for byte the same.
- **A datum that a section apart reads is no call** (paravirt's `verw`; `bin/lib/checks.py`, with a control in `bin/ladder control`).
- Four lines in `plan/names-known.tsv`, each read in both objects. No line of `plan/copies-kept.tsv` or `plan/traps-kept.tsv` was asked for.

**Time and memory, measured**: the prints 27,261 s in all for 531 of them, 6.8 GiB at most, four and a half hours on the clock with an hour of waiting; the factoring 1,373 s with three threads from 130 MB of forms, close to its 8 GiB.
The crate's text is 3.4 MB.

**So `--crate` is on without a word for the reference k0** (the user, 2026-12-27: from now on, since the machine code is the same; the default once K0 has booted over it), and `--no-crate` is the whole texts. For the other references it is
asked for by hand, for their prints have no forms (not ruled). The base of k0 is c-one.

## What was missing, read against what c2r has gained since 27 December

In Arbace (survey §11.8), each with a case of forms written by hand and a fault: the names of an assertion, two public types of `c2r_rt`, a type without its members, the spelling of `typeof` in the
shared C shim, a shared shim that c2r refuses. Two of them would have made rustc or gcc refuse the crate, one would have refused a unit, one would have held a structure's twin to another unit's structure without a word.

In the driver:

- **The crate's own C shims are asked for nameless types**, as each unit's shim is (`k3.nameless`): they are compiled with `-w`, and gcc only warns of a type first named in a parameter list.
- **`--any-print` takes only prints that have the forms.** It took the newest of a text, and the batch then stopped.
- **`--crate-check` is kept** beside the crate, by the whole texts and by what compares them, so a batch that was stopped behind it goes on from there; and it is made whenever c2r left traps in a text, not with
  `--accepted` alone, since the traps are read in the whole text's object.
- **`--threads` counts for the crate's tool, too**: ten units, 34 s with one, 20 s with three, the same files (measured, a busy host).
- **`bin/print-bulk --crate`**: the prints with the forms, in lots, resumed, with a plan and a table of their own.
- **Lines of `plan/copies-kept.tsv` and `plan/traps-kept.tsv` hold for one text by its sum.** The texts over the crate are others (an incomplete type has a name of its own), so the units of K0 with such lines, at most 7 and 3, are refused
  until they are read again. That is a step of the run, not a fault of it.
- A function of the crate's that LLVM keeps in a unit stands there as `kernel`'s, and gets its C name all the same: `own_name` answers for `_RNv.._6kernel22___WARN_validate_printf` (an object of 27 December).

Expected, not a fault: c2r gives more functions a parameter for a size or for what gcc knows at a call than it did, so more functions will have another text in one unit than in another, and stay there. On 27 December
they were 379 of 17,596. The run counts them (`items.tsv`, "another text than the crate's").

## The run, in tickets of at most 8 GiB and 35 minutes

**Of b-one's prints nothing can be used again**: they were made without the forms, and none of c2r's other files says them. What is used again: the reference's tree, C's two boots, its side of the comparison, and
b-one's records as the yardstick (539 units whole, 2,368 functions entered, no difference). With `--accepted` no text of Arbace's preprocessor is needed: that saves 80 minutes and 1.3 GB.

Before the first ticket: ARBACE is a checkout of one commit that nobody merges into until the last print is made. A print's key holds every file of c2r's, and one more commit there prints all 541 again.

| ticket | what | declared | time |
|---|---|---|---|
| 0 | ten units, the crate, the check, then the three faults below | 8 GiB | 15 min |
| 1, 2, 3 | prints of the 424 units under 10,000 lines, three threads | 8 GiB | 24 to 30 min each |
| 4, 5, 6, 7 | prints of the 116 larger ones, two threads | 8 GiB | 26 to 34 min each |
| 8 | `kernel/events/core` alone (6.3 GiB once) | 8 GiB | 11 min |
| 9 | the crate from 150 MB of forms, three threads | 8 GiB | 15 to 35 min |
| 10 | rustc on the crate (no ticket of its own in the driver: under 1 GiB) | - | under 1 min |
| 11 .. | the check: whole and short texts, 32 units a ticket, 8 at once; the judge of the two, 2 GiB | 6 GiB | 17 tickets, 10 min in all |
| 28 .. | the objects over the crate, 32 units a ticket | 6 GiB | 17 tickets, 5 min in all |
| - | reading: the copies' checks and traps with another sum than their line's | - | half an hour, by hand |
| 45, 46 | link and the two boots; then the comparison | as b-one's; 1 GiB | 10 min; 15 min |

The times of 1 to 8 are reckoned from the seconds of B4's prints with `--accepted` (0.5 s and 7.85 s for 1,000 lines, single thread) and, the larger number, from 9.8 s for 1,000 lines on K0; that three threads are three times as
fast is not measured, and that three of them stay under 8 GiB only for small units. If ticket 1 says otherwise the others go with two. In all 4 to 5 hours one after another, about 3 with two tickets of prints at once. Disk: 1 GB.

The commands, each of which goes on where it was stopped, when it is given again:

    export ARBACE=... LADDER=... KERNEL_DEMO_STORE=...           # as for every batch
    bin/print-bulk plan --crate --order ORDER                    # lot, unit, a line; 8 lots
    bin/print-bulk run --crate --accepted --head SHA --lots 1-3 --chunk 200 --threads 3 --gib 8 --seconds 2100
    bin/print-bulk run --crate --accepted --head SHA --lots 4-7 --chunk 200 --threads 2 --gib 8 --seconds 2100
    bin/print-bulk run --crate --accepted --head SHA --lots 8 --gib 8 --seconds 2100
    bin/ladder batch c-one --crate --accepted --threads 3 --to obj @UNITS        # crate, check, objects; what is refused is read
    bin/ladder batch c-one --crate --accepted --threads 3 @UNITS                 # link, boots, comparison, record

There is no option `--resume`: every step is kept by its key, and the same command finds what is done. What a ticket's end cuts is the one to three units at work in it. The step 9 alone starts from the beginning.

**When it is the default.** The record `results/k4/c-one.*` and `results/compare/c-one.tsv` stand, both boots pass, no difference, and the three faults were found. Then `--crate` is on without being asked for, `--no-crate` is what
turns it off, and base-k0 is c-one.

## Three faults, one at a time (`--crate-plant`)

Over ten units (ticket 0); nothing is linked or recorded. The fault is made by Arbace's `test/core/kernel/share/plant.py`.

| fault | what must see it |
|---|---|
| `field`: two neighbouring members of one size in a structure of the crate's change places | rustc refuses the crate, by the structure's assertion |
| `told`: the same, and the assertion says so, too | `--crate-check`: the code of the units that read them differs |
| `helper`: one operator of a header's function changed in one unit's forms alone, the first unit whose code the change alters | the function stays in that unit; `--crate-check` names that unit and no other |

On Arbace's own fixture of three small units all three are seen, with the pinned rustc (2026-12-28, 21:46 UTC; the fixture's prints of 27 December): `field` by the assertion, `told` in two units of three, `helper` in the one. Over ten units of
the kernel's (ticket 0, 2026-12-29): `field` refused by rustc at the assertion; `told` seen in `lib/klist`, `mm/mempool` and `mm/mmap_lock`; `helper` in `lib/scatterlist` alone.

**Over seven units of Alpine's configuration** (2026-12-31, printed by the compiled c2r): the first check found three functions of `net/ipv4/igmp` other code over the crate, and two causes, neither of them a difference of meaning.

- `ip_mc_source` and `ip_mc_msfilter`: rustc's MIR inliner puts no function of the same crate into a caller whose calls go deeper than the recursion limit, 128 ("call graph cycle detection bailed due to recursion limit"), not even one marked `inline(always)`; LLVM does it later, and other
  code comes out. Over the crate `size_mul`, `size_add`, `atomic_sub`, `sock_net` and three more are another crate's, and the limit isn't asked. The minimal kernel is compiled at another level, where that inliner doesn't do this work. Every unit and the crate now have a limit of 4096 (`DEEP` in
  `bin/lib/k3.py`); 256 was enough here, 64 made it five functions instead of three; rustc's time is the same. Not ruled.
- `igmp_mc_seq_start`: the same instructions. Its last one is `cs jmp` to the return thunk and ends on a multiple of 16; objdump then names the next label there, `.Ltmp22` or `.Ltmp23`, and Arbace's judge read a jump's target from its relocation only without the prefix `cs`. A cure for the judge is handed to Arbace.

With both, 7 units and 388 functions: none differs. The three faults: `field` refused by rustc, `told` seen in `net/ipv4/igmp`, `helper` in `drivers/rtc/interface`.
`helper` had been planted in the first unit, `arch/x86/boot/startup/map_kernel`, and the check saw nothing: rightly, for that unit has `constant_test_bit` and keeps no code of it (its object is the same, byte for byte, with the operator changed in its whole text). The control now
compiles the unit with the fault and without, compares the bytes of the sections of code itself, without the judge, and goes on to the next unit where they are equal; where no unit is left it ends with status 1 and says that nothing was asked.

## Does it hold for Alpine's 2,229 units?

Measured on 2026-12-28 by reading the texts of both kernels (a script over the prints; an item is counted by its text, temporaries' numbers taken out):

| | K0, 541 units | Alpine, 2,229 units |
|---|---|---|
| whole texts | 3.31 million lines, 146 MB | 22.6 million lines, 1,111 MB |
| structures with their assertions, in the units | 1.85 million lines | 16.2 million lines |
| the same, once, where two units or more have them | 29,700 lines | 116,700 lines |
| functions that two units or more have: in the units, once | 600,700; 29,300 | 1,115,600; 98,300 |

- **The crate's text.** K0's was 97,240 lines and 3.8 MB on 27 December, 1.65 times what is counted here (declarations, and what one unit alone uses). By the same measure Alpine's is about 350,000 lines and 14 MB, and the short texts about 5 to 6
  million lines, a quarter of today's.
- **rustc can compile it whole.** A text of our own of the same shape (structures, assertions, small functions; none of the kernel's) takes 276, 412 and 662 MB and 1.9, 3.8 and 7.7 s for 14,000, 28,000 and 56,000 lines: a straight line.
  The kernel's own text took nearly twice that time (3.5 s for 14,163 lines). So about 2 to 3 GiB and one to two minutes for Alpine's, one thread. The crate need not be cut for rustc.
- **The factoring is what doesn't hold** (as it was on 28 December; it has been made anew since, below). 13.6 s for a MB of forms on one thread: over 4 hours, about 2 with three threads, and in memory a digest and the names of each of some two million items, which may pass 8 GiB (not measured; K0's run will say).
  It begins anew whenever one unit's print changes.
- **A changed header.** The units that reach it are printed again, as without the crate, and that is nearly all of the time: 7.85 s for 1,000 lines. Then the whole factoring, the crate (two minutes, one thread), and the units whose
  key changed. rustc's part gets shorter (the ten units: 8.0 s instead of 15.7 s), c2r's gets longer. For the crate to save time there the tool must first keep each unit's digests, so that only a changed unit is read again.
- **What it would cost once**: all 2,229 prints anew, with the forms, about 50 hours of threads; 1.2 GB of forms.

**If it had to be cut**: not by the kernel's directories of headers alone. Crates can't name each other in a circle, and the kernel's structures do, across every directory. A cut that works is one crate of all structures and declarations and, over
it, the functions by directory (`include/linux`, `include/net`, the machine's, the rest), as far as those don't call each other in a circle. Nobody has counted the circles.

**What it would take, with K0's run behind it** (2026-12-29; the texts of 2,352 units read by a script: Alpine's 2,229 and those of the 25 modules).

- *The headers' texts.* Names that two units or more have, and their different texts:

  | | K0, 541 units | Alpine, 2,352 units |
  |---|---|---|
  | structures and unions: names, texts | 1,758; 1,919 | 5,565; 6,551 |
  | of them with one text everywhere | 1,597 | 5,168 |
  | functions: names, texts | 2,665; 3,263 | 10,394; 13,527 |
  | of them with one text everywhere | 2,427 | 9,231 |

- *What differs between units.* The options hardly do: 2,049 of Alpine's 2,403 compile commands have one and the same set of `-D`, `-m` and `-f` options, 24 sets in all (K0: 533 of 617, 11 sets). A name with several texts is a structure that one
  unit sees without its members, two files' own things of one name, or a function that c2r gave a parameter for what gcc knows at one call. Not counted apart. As with K0, the crate would have one text and the units keep the others.
- *The hours*: the table below. The tool as it was could not have done it, in memory: it kept something of every item of every unit. It keeps a line an item now, equal lines once, and on disk what it read of each unit (Arbace's
  `doc/core/KERNEL-IDIOM-SURVEY.md` §11.9): K0's 541 units give the same files byte for byte in 899 s and 4.1 GiB where it took 1,373 s and nearly 8, and with one unit changed 87 s and 1.9 GiB. Each unit eight
  times under as many names, 4,328 units, stays within 6.6 GiB (the different lines are K0's there; Alpine's are more, by a gigabyte or so at a guess).

**Decided** (the user, 2026-12-29): Alpine's kernel gets the shared crate, after Arbace's kernel work is in its main branch, by the translator's rules as they are then. Done on 2027-01-01: `alp-12`, the next section.

### Alpine's kernel over one crate: the run (2027-01-01)

**All 2,229 units boot over one crate, `alp-12`, and no unit's machine code differs from its whole text's.** Records: `results/k4/alp-12.*`, `build-alp-12.edn`; what the kernel is and what its boots say: `plan/ALP.md`, "alp-12".

| | whole texts | over the crate |
|---|---|---|
| lines, all units | 23,663,850 | 5,594,380 in the units, 387,760 in the crate |
| units whose code differs | - | 0 |

Printed by Arbace: 2,223 units by `b0cd468ad0`, five by `6bfa4c360f` (`kernel/sched/fair`, `lib/generic-radix-tree`, `lib/list_debug`, `net/core/net-sysfs`, `net/sched/cls_api`), which cures three faults of the first: it left to C a function whose call of an assertion stands in an arm of a switch that no run comes to; it ended on a number that no long holds; it gave up a question that takes more than two million steps, seven functions left to C, one by `082d4a9ad6` (`drivers/acpi/acpica/dsmthdat`), which cures one fault of the first: it read a string's first byte where C reads four bytes of it as one number, so the names of a method's arguments and locals were wrong. Time on the clock, a shared host: the prints 3 h 23 min, several at once, the crate with its check 27 min, the link and the first boot 25 min, the hardened kernel 30 min.

### Alpine's kernel over one crate: the plan in tickets, as it was before the run

2,229 units, 1,111 MB of whole texts. Reckoned for a run of twelve hours and a half. Before the first ticket: one commit of Arbace in a checkout that nobody merges into; the reference `alp`; **35 GB free, and 26.5 at every ticket**;
the three faults of `--crate-plant` over ten of its units.

| step | tickets | memory, each | time | what is checked before the next |
|---|---|---|---|---|
| 0. ten units of every size, the crate, the check, the three faults | 1 | 8 GiB | 60 min | 0 differ; each fault seen as on K0; seconds a MB and the peak, against this table |
| 1. prints of the 1,264 units under 0.5 MB, three threads | 5 | 8 GiB | 80 min each | each print whole (`bin/print-bulk table --crate`), its forms beside it |
| 2. prints of the 939 units from 0.5 to 1.5 MB, two threads | 17 | 8 GiB | 80 min each | the same |
| 3. prints of the 26 units over 1.5 MB, one thread, the largest (5.8 MB) by itself first | 3 | 8 GiB | 80 min each | the same; a unit that passes 8 GiB is reported, not tried again |
| 4. the factoring, three threads, each ticket going on where the last one stopped | 2 | 8 GiB | 75 min each | every unit put back (`units.tsv`: `same`) |
| 5. rustc on the crate's text, some 14 MB | 1 | 4 GiB | 2 min | its object is empty |
| 6. the check: whole and short texts compiled, 260 units a ticket, 8 at once; then the judge | 9 and 1 | 6 GiB; 2 GiB | 5 min each; 15 min | 0 units differ, copies that nothing calls by name |
| 7. the objects | 9 | 6 GiB | 3 min each | nothing that the kernel lacks; copies' checks and traps with another sum than their line's are read by hand |
| 8. link, the boots of `alp`, its wider boots | as alp-11's | as alp-11's | 1 to 2 h | the judge; the same classes as alp-11 |
| 9. the comparison with C, the first stretch | 1 | 8 GiB | as alp-11's | the same verdicts as the kernel of whole texts |

- **Order.** Steps 1 and 3 first, then 2: a unit that fails is known early, and the large ones are where the memory may not do. Steps 4 to 9 are one after another.
- **The time.** Prints: 64 hours of threads at K0's 207 s for a MB of text (183 s for 181 units of Alpine's, one thread), 31 hours on the clock with one ticket at a time, about 16 with two side by side (16 GiB). The rest is 5 to 6 hours. **So two
  nights with two tickets of prints side by side, three with one.** Not measured: whether two threads stay under 8 GiB for the units near 1.5 MB, and the largest unit's peak.
- **Disk.** Prints with their forms 3 GB (K0: 0.35 GB for 134 MB of texts), what the factoring keeps 1.1 GB, the check's objects 2 GB, taken away behind it, the link as alp-11's.
- **Where it can be stopped**: behind any ticket; the same command goes on. A changed translator prints all again, so its last commit comes first.
- **The modules' 123 units** aren't in it: each module would need the crate's C shims once more. They stay whole texts; a module over the crate has not been tried.
- The commands are those of "The run" above, with `--ref alp`; `--crate` must be said there, for it is the default of k0 alone.

### The run, as it is started

One command, `bin/shared-print run NAME`; its header says each step. It is the table above in the order it is done, and the same command goes on after a stop, a signal or a full disk.

    export ARBACE=... LADDER=... ARBACE_HOST_EXE=... HARDENED_OBJDUMP=... KERNEL_DEMO_HEAVY=...      # LADDER: an empty folder, this run's alone
    export MODULES=... LISPM=...                                                                     # the 25 modules as they are; a checkout of the Lisp machine. Without them these two steps are left out, and the end says so
    bin/shared-print check alp-12                     # seconds: is everything there
    bin/shared-print run alp-12 --head SHA --floor 8  # what it prints is kept in LADDER/shared-alp-12/log/run
    bin/shared-print status alp-12                    # seconds a MB so far, hours left by them, the disk
    bin/shared-print stop alp-12                      # behind the tickets at work

| step | tickets | memory, each | what ends it |
|---|---|---|---|
| plan | 1 | 2 GiB | 2,229 units in 74 lots, 43 where c2r is compiled; gcc's text of each held to its recorded sum |
| prints: the 40 units with a line in `copies-kept.tsv` or `traps-kept.tsv`, then two that need more memory, the 25 others over 1.5 MB one by one, 905 to 0.5 MB, 1,257 below | 74 or 43, three at once | 8 GiB; 12 for those two | each lot: a word on each unit; compiled at once. All: whole in Rust, by one commit, no C shim, nothing left to read |
| crate: the factoring, rustc, the check, the objects | 1 to 3; 1; 9 and 1; 9 | 8; 4; 6 and 2; 6 GiB | 0 of 2,229 units differ from their whole texts; what was taken put back gives each unit again |
| boot | 1 | 6 GiB | the judge |
| boots, hardboots | 3 each | 2 GiB | five wider boots, their controls, their record |
| hard | 3 lots, the link, the smash | 6, 6, 4 GiB | `bin/hardened-kernel`'s six judgements |
| modules, sessions | 2; 12 | 3; 3 and 4 GiB | C's transcripts; the Lisp machine's records |
| judge | - | - | all of it again from the records; what `alp-11` did not have is named |

- **What is read by hand comes first.** A line of `copies-kept.tsv` or `traps-kept.tsv` holds for one text, and every text is new. So these units are the first two lots, and each lot is compiled as soon as it is printed. The run names them behind their lot and prints on, and ends
  with status 5 before the crate; `to-read.tsv` has the units, their sums, and the lines that earlier texts had. With the new lines written the same command goes on.
- **Why several lots at once.** One ticket at a time takes 29 to 38 hours for the prints alone by K0's rate and by the rates below. So three at once are the default (`--side`): 24 GiB declared, 28 while one of the two that need 12 is among them, never both of those.
- **Seconds a MB of text and thread**, c2r evaluated (31 December, a trial of 20 units on a busy host): 183 for 14 units of 0.5 to 1.5 MB, 182 for `net/core/sock` and `security/security` (5.8 MB in 1,004 s), 380 for three of 0.2 to 0.5 MB, 460 for three smaller ones.
- **The same, c2r compiled** (31 December, one of the units of the trial at a time or two): 57 for four units of 0.05 to 0.6 MB, 84 for seven of 0.02 to 1.1 MB at two threads, 100 for `net/core/sock`; by the clock 2.3 times as fast as evaluated, and the same bytes (8 units, 77 files). So 8.5 hours of one
  ticket, three with three at once, reckoned at 84 and, for the large ones, 100. `kernel/events/core` had not ended after 1,782 s, when it was stopped (one thread, 8 GiB): the time went into the walk that
  finds the sites. With that walk cured (`arbace/kernel/c2r/sites.ae`, 31 December) it ends, evaluated, after 1,793 s on the arm64 host, 1,048 functions, nothing left to C; compiled it isn't timed yet.
- **Units at once, c2r compiled** (`AT_ONCE` in `bin/lib/shared_print.py`): 0.3 GB are alive before a unit, some 0.9 more for one near 1 MB, and two at once had at most 2.1. So three from 0.5 to 1.5 MB, six below, one above. Three and six at once are reckoned, not measured.
- **Memory**, evaluated. A lot of two units at once had at most 2.5 GB alive, `net/core/sock` 1.6; the process stays under 6.7 GiB of its ticket's 8. `kernel/events/core` and `drivers/md/md` needed 9 GiB on the arm64 host (with 6 the collector took 809 s of the processor), so each has a
  ticket of 12 by itself (`VAST` in `bin/lib/shared_print.py`).
- **c2r compiled ahead of time**: `--program compiled`, or a path (Arbace's `bin/core-kernel kernel-exe`). A program that isn't made of the checkout's very files is refused by name, and the run is of the program it began with. `bin/shared-print same NAME OTHER` holds its prints to those
  of an evaluated run, every file the same bytes, and says of which commits both are.
- **Disk.** 5.8 GB stay in LADDER, by K0's proportions: prints with their forms 2.4 times the texts, what the factoring keeps, the crate, the objects. The check's objects are 2 GB for its time, a link's tree 6 GB. So the highest point is the link of the
  hardened kernel, 12 GB above the start; with a floor of 8, 20 GB free are enough. Before each ticket the run asks for the floor and what the step writes, waits up to three hours where it isn't there (others write on the same disk), and then stops with status 3.
- **What is deleted**: by the steps themselves gcc's texts and objects behind each lot, the check's objects, the first trial's tree before the second, that one behind the boot; by the run the folders of its own processes that a stop left. Never a print.
- **At 07:00** it goes on by day: it has no hour of its own unless `--until HH:MM` gives it one. If the host is wanted by day: `stop`, which ends behind the lots at work (half an hour), and the same command with `--side 1`, one ticket of 8 GiB; in the evening once more
  with three. Nothing is printed twice, and the number of lots at once is in no print's key.
- **What a stop costs**: `stop` nothing. A signal or a restart of the host costs what the lots at work had printed, up to half an hour each, or the crate's check, which is kept only as a whole.
- **The functions whose code changed** aren't run on drawn inputs by it. `bin/run-kh code -r -o LADDER/rungs/NAME/objects.tsv CACHE` finds them, and CACHE is LADDER/shared-NAME/objects, the plain kernel's objects alone, which the boot's step lays out: in
  LADDER's own cache the hardened ones of the same texts stand beside them, and functions would drop out of those that hold.
- **Not part of it**: the comparison with C by Arbace's machine. No kernel of Alpine's configuration has come out of it the same (`alp-8` differs in 6,781 places, `results/compare/alp-8.tsv`), so it can't judge this one; `bin/compare` runs by itself.
- **The Lisp machine's ten sessions**: a kernel from elsewhere can run six of them, `run`, `words`, `control`, `module`, `kexec`, `next`. `kernel`, `look` and `made` hold the image to the objects of gcc's own build, `serve` is refused.
- **arm64's 169 units of modules**, hardened: `bin/shared-print arm TEXTS KIT OUT`, when their texts are there; one ticket of 8 GiB.

- **Commits beside the run's own.** `plan/prints-by.tsv` names the units that another commit printed, `plan/crate-by.tsv` the one commit that makes the crate (`CRATE_ARBACE` is a checkout of it). Each comes right behind the run's commit or the one before it, and changes c2r's cures or the crate's builder alone; anything else is refused. A line of `plan/crate-by.tsv` may name one commit more, right behind the crate's, that changes the judge of the crate's code and its cases alone: that judge is the one that is asked.

`test/shared-print-test` holds the order, the stops and the judgement, with stand-ins for every command: 60 rows and more. `test/print-bulk-test` holds which prints count for a run: those of its text, its commit, its options and switches.
