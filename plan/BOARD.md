# The board: how far every C unit is

**The table in `results/board/` was made on 2026-12-30 from the records alone.** It shows the 541 units of the minimal kernel; Alpine's other units have no line in it.

2026-12-26. `bin/board` (`bin/lib/board.py`) writes `results/board/board.tsv`, a line a unit, and `board.md`, the totals by subsystem and batch. It runs in
seconds and may be run at any time. It reads records, never what somebody says: an empty cell has no record, and is not a "no".

## What it reads

| what | from | 
|---|---|
| the units, their batch, subsystem | `ref/units-k0.tsv`, `plan/batches.tsv` |
| functions in the C, in the image, entered by a boot | an earlier map of the units (`map.tsv`, `executed.tsv`, outside this repository), `ref/executed.tsv` |
| prints | `results/k4/*.tsv`; in scratch outside this repository the ladder's print caches, K3's `ID.by`, c2r's `objects.tsv`; an earlier survey's `units.tsv` |
| compiled, symbols, rungs, boots | `results/{k3,k4}/`, this checkout's and the other worktrees'; every transcript judged again; the ladder's object caches |
| compare | `results/compare/NAME.tsv`, a line a unit with its Rust's digest; which boot enters most of a unit, `ref/reach.tsv` (`best_boot`). A unit's word there is on its calls. Control instructions, the interrupt flag and the order of the stores are compared only in the records whose name ends in `-strict`, and for the kernel as a whole (`plan/COMPARE.md`) |
| harness; compare without a record | `results/kh/units.tsv`; `bin/compare`'s answers in the scratch (`plan/board-controls.tsv` names the planted controls left out) |

A cell from anything but this checkout's records says `scratch` (`print_at`, `harness_at`, `compare_at`); `bin/board --paths --out DIR` names the places, for work at hand and not to be committed.

## The rules

- Of several prints of a unit the board shows one: no rehearsal before a rehearsal, then the newest c2r, then a record before a scratch.
- **Rehearsal:** the print has an `asm!` and its c2r lacks the asm printer's cures, or its c2r
  lacks a commit of `plan/c2r-needs.tsv` (`bin/lib/cures.py`: of a print made before Arbace was published, `plan/c2r-prints.tsv` says it). A print with an `asm!` of an unknown c2r is one too. Where no Rust text is left, the map says whether the unit has an asm statement. A rehearsal is
  counted apart. `bin/ladder table` is stricter: its `pending` line makes a rehearsal of a print without an asm statement too.
- A comparison is shown for the print the board shows, else for the newest Rust compared, each reference's last run. `not entered` is no verdict: that boot runs none of the unit's functions.
- A committed record that is wrong is refused by name and nothing is written: a unit or state that is none, a "boots" that no transcript of the batch shows, a harness
  row that does not add up. `test/board-test` tampers with a copy in these ways.
- What two records say differently is listed at the end of `board.md`; the board does not choose for the reader.
  Two Rust texts of one c2r commit are such a difference only within one configuration (the build record's `:reference`): configurations give a unit
  different preprocessed C (`ref/units-*.tsv`), and a text for each stands in a list of its own after that one.

## Its bounds

A print in a scratch whose directory names no c2r commit has an unknown translator. A `bin/compare` answer in a scratch does not name its units: they are found by the functions'
names, and its numbers are the whole run's. `symbols` is filled only where a link or a boot shows it.
