# CLAUDE.md

Guidance for Claude Code working in this repository.

## What this is

Linux 7.3.11, a minimal kernel first and then Alpine's whole configuration, read into forms by Arbace (https://github.com/arbace/arbace) and
translated to Rust, judged by its boots against the C kernel's, byte for byte but recorded classes (README.md). Three rules hold everything else:

- **The subject is pinned and never edited.** Linux is fetched by its pin (`pin/linux.edn`, `bin/fetch`) into the store. No
  kernel source is committed, forked or patched. A change the kernel seems to need is either the demo's own glue (the build
  driver, the VMM, the judges) or an Arbace gap. The seeded mutant (`bin/ref-k0 controls`) edits a copy in the store, never
  the pinned tree.
- **Nothing of the kernel is committed.** It is GPL-2.0. No source, no `.config`, no object, `vmlinux`, `System.map` or
  `bzImage`, and no translation (Arbace's C forms, printed C, Rust) enters this repository: they stay in the store. The
  records hold digests, sizes, symbols' values and the boot transcripts (LICENSE.md says what they are).
- **Only general machinery goes into Arbace.** A change enters Arbace only if it would serve another C program unchanged,
  tested by Arbace's own fixtures (repr/c, c2r, the asm crops, the box). The kernel's specifics (pins, configuration, plans,
  references, results, judges) stay here, and its results are not Arbace's records.

## How it fits

- **Milestones** K0-K8 (`plan/K*.md`; the overview `plan/STATUS.md`; the decisions KDS1-KDS15 `plan/DECISIONS.md`).
- **References** (`ref/`): the C kernel built by Arbace's pinned gcc 15.2.0 and the host's binutils (`pin/toolchain.edn`, checked before every
  build) and booted by the demo's VMM (`vmm/`, `bin/kdvmm`), recorded by the oracle tier's `bin/ref-kN`, by hand. Each
  reference has controls: a second boot, a build at another path (the images must be equal), a crossed configuration, a
  seeded mutant.
  The second, B2 (`plan/B2.md`: `bin/ref-b2`, `init/`), runs a first program of ours; a kernel is judged against both.
  The third, B3 (`plan/B3.md`), adds the rest of a small kernel; B4 (`plan/B4.md`) a disk, and Alpine's busybox and OpenRC on it; B4c (`plan/B4C.md`) sockets; `alp` (`plan/ALP.md`, `bin/ref-alp`) Alpine's whole configuration, in which the units turn to Rust set by set (`plan/ROAD.md` says why there).
- **Results** (`results/`, from K1): Arbace's builds' boots, written by the drivers in the references' shape, each naming the
  Arbace commit that made it.
- **Judges** compare results with references. `bin/judge-boot` is the boot judge: byte for byte but `test/classes-k0.edn`'s
  classes, each classed number checked against its own source (the clock, the image's symbols, the host); `bin/judge-arm64` the same for `ref/arm64/`. Every judge has
  **negative controls** that must fail; a control that passes fails the judge.
- **Every non-pass is in a recorded class**, with its reason. A class is added only after the difference is shown not to be
  a translation fault. A record whose check is not run says so; it never claims a pass.

## The store

`KERNEL_DEMO_STORE` (resolved in `bin/lib/store.bash`; by default Arbace's `.tmp/kernel-demo`): `src/` the pinned tarball and
tree, `vmm-bin/` the VMM built, `gocache/` its Go cache, `work/` each build and boot (`work/7.3.11/k0/{a,b,crossed,mutant}`), `demo/`
`bin/demo`'s marks and logs. Never committed. `ARBACE` names Arbace's checkout (default: an Arbace checkout above this
clone, else `../arbace`); `KERNEL_DEMO_GO` the Go that builds the VMM (TamaGo's go1.27.1, never the host's go). No script
hard-codes a host path.

## Commands

- `bin/demo check` (`make check`): every judge over the committed records, with its controls. Light; run it after any
  change to a judge, a record, a class or `bin/lib/`.
- `bin/numbers`: the tables of README.md and `plan/STATUS.md` whose numbers move, from the records; run it after any new record in `results/` or `ref/`
  (`--check`: fail when stale). Such a number stands in those tables alone, not in prose.
  **Whoever joins a branch into the common one runs `bin/numbers`, then `bin/demo check`, and commits the tables with the join.**
- `bin/demo fetch | k0 | all | status`: Level 2's steps (plan/RUN.md), resumable.
- `bin/ref-k0 STEP...`: the reference, the oracle tier, by hand only. A kernel build takes 1.5-2.5 minutes and about 213 MB;
  it runs under Arbace's `bin/heavy-lock` with `HEAVY_MEM_GIB=4`.
- Each script's header lists its steps and environment; `make help` lists the targets.

## House rules (from Arbace's)

- Scratch goes in `.tmp/` (gitignored), never `/tmp`. Set `TMPDIR` there; `bin/lib/store.bash` sets it to the store's
  `tmp/` when unset.
- Records are reproducible: each is written by a script from pinned inputs, names its inputs, and is rewritten only by that
  script, never by hand. Transcripts are kept byte for byte (CR LF line ends; `.gitattributes` marks `ref/` binary).
- Data files target the Clojure reader (`read`), not strict EDN.
- The plans and `plan/STATUS.md` say where things stand. Correct a plan with a new dated note; don't rewrite the history
  of a decision.
- `LICENSE.md` holds every license; extend it when vendoring from a new source.
- Go is built by TamaGo's go with `CGO_ENABLED=0`, never the host's go.
