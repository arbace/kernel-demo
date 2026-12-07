# kernel-demo

A minimal Linux kernel, read into forms by Arbace (https://github.com/arbace/arbace) and translated to Rust, so that the Rust
version, compiled by rustc, boots in KVM exactly as the C version does: to "Kernel panic - not syncing: No working init
found." Deterministic, automated translation, with every step judged by the boot.

- **The subject.** Linux 7.3.8, kernel.org's latest stable on 2026-12-07, under the GPL version 2. It is pinned by its
  tarball (162,697,748 bytes, SHA-256 `92e118f3…0e22eec`, `pin/linux.edn`) and fetched, never forked or edited. No kernel
  source, no kernel build product and no translation of the kernel is committed here.
- **The kernel.** `make ARCH=x86_64 tinyconfig` plus a 16-line fragment (`plan/k0.config`): 64-bit, printk, the TTY layer and
  the 8250 UART as the only console, the KVM guest; no modules, no block layer, no network, no initramfs. 539 C translation
  units and 27 assembler files make vmlinux; the bzImage is 918,528 bytes and boots in about half a second.
- **The translation.** Arbace's repr/c reads each translation unit into C forms, its checker types them, and c2r (a new
  Arbace translator, the analogue of its Java-to-Go j2g) turns them into Rust forms that repr/rust prints. The pinned rustc
  compiles each to an object linked in place of the C one, one unit at a time, the kernel's own build doing the rest.
- **The proof.** The C kernel's boot is recorded once (the reference, `ref/`). Every step's boot is judged against it, byte for
  byte, but four recorded classes of lines whose numbers are each checked against their own source (the clock, the image's
  symbols, the host). Each judge has negative controls that must fail: a crossed configuration, a tampered transcript, a
  seeded mutant.

## The rules

- **The subject is pinned and never edited.** A change the kernel seems to need is either the demo's own glue (the build
  driver, the VMM, the judges) or an Arbace gap.
- **Only general machinery goes into Arbace.** A change enters Arbace only if it would serve another C program unchanged,
  tested by Arbace's own fixtures (repr/c's gaps, c2r, the asm crops' linker-script reader, the box's Linux boot). Everything
  specific to the kernel stays here: the pins, the configuration, the plans, the references, the results and the judges.
  Results are reported here, not in Arbace's own records.
- **Nothing of the kernel is committed.** The kernel is GPL-2.0: it is pinned and fetched into the store, and its build
  products and translations stay there (`LICENSE.md`).

## The milestones

Each milestone has its plan, `plan/K*.md`; the status page is `plan/STATUS.md`. Estimates are working days of agent time,
from the survey (Arbace's `doc/KERNEL-DEMO-SURVEY.md` §8; its decisions KDS1-KDS15, `plan/DECISIONS.md`).

| | milestone | exit criteria | estimate | judged result |
|---|---|---|---|---|
| **K0** | the subject and the reference | the pins, the reference build (twice, two paths, equal images), the VMM, the boots recorded, the judge and its controls, `bin/demo check` | 1-2 | **done** (2026-12-07): 122 of 129 lines byte for byte, 7 classed; controls 10 of 10 (`plan/STATUS.md`) |
| **K1** | read and check every TU (Arbace: repr/c) | repr/c's gaps fixed; extended asm as forms; 539 of 539 TUs read and checked; the kernel built from repr/c's printed C boots to the reference transcript | 4-6 | |
| **K2** | c2r's core (Arbace) | types, layout, integers, pointers, bit-fields, statics, symbols, goto's tiers 1-2, varargs; gcc's torture programs through c2r by their own verdicts | 8-10 | |
| **K3** | the ladder | the per-TU driver, core.o, the executed set; the first 10 leaf TUs in Rust, the transcript identical; the Rust mutant fails | 3-5 | |
| **K4** | goto and asm (Arbace) | goto's tier 3; GCC asm to `asm!` with its refusals; lib/, printk, vsprintf and the 8250 in Rust | 10-15 | |
| **K5** | the whole of vmlinux's C | 539 of 539 TUs in Rust, or each in a recorded class; objtool clean; the transcript identical; Rust built twice byte for byte | 10-15 | |
| **K6** | the assembler and the wrapper | the 27 `.S` files as `global_asm!`; the bzImage wrapper's 30 C files translated | 4-6 | |
| **K7** | Arbace's own tools | the link by Arbace's linker with a `vmlinux.lds` reader; the box boots Linux | 10+ | |
| **K8** | safety | a separate survey: unsafe removed by rule, proven by the same transcript | open | |

K0-K3, the first translated units booting: about 3-4 weeks. K0-K5, the whole minimal kernel in Rust: about 6-9 weeks.

## The demonstration

Three levels, each a superset of the one before. `bin/demo` runs them (`make help` lists the same steps).

### Level 1: check the records

Seconds. No build, no network, no KVM.

```sh
bin/demo check          # or: make check
```

It runs every judge over the committed records with its negative controls, and prints a table: one line a check, with its
verdict and the judge's own line.

### Level 2: rebuild from scratch

On an Alpine Linux edge host on amd64 with `/dev/kvm`, the packages of `pin/toolchain.edn` (gcc, binutils, flex, bison,
elfutils-dev and the rest, at their pinned versions), TamaGo's go1.27.1 (Arbace's pin), about 3 GB of free disk and 1 GB of
memory.

1. `bin/demo fetch` (`bin/fetch`): the kernel's tarball by its pin into the store, every byte checked, and extracted.
2. `bin/demo k0`: the reference built (`bin/ref-k0 config build`, about 1.5-2.5 minutes), booted twice by the reference VMM
   (`bin/kdvmm`, built from `vmm/`), and judged against the committed reference; then the controls' three builds and boots.
   The work stays in the store: the committed `ref/` is not rewritten.

Later milestones add Arbace's steps (its stage 0, repr/c, c2r) and the pinned rustc.

### Level 3: re-record the reference

`bin/ref-k0 all` and `bin/ref-k0 controls` (the oracle tier, by hand) rewrite `ref/`. `git diff ref/` must show only the
classed lines' numbers, the boots' timings and the records' dates; the images' digests stay (the build is reproducible:
tree b, built at another path, gives the same vmlinux and bzImage).

## Layout

- `pin/`: the subject's pin (`linux.edn`) and the reference build's toolchain (`toolchain.edn`: the host's packages by
  version, checked before every build).
- `plan/`: the milestones' plans (`K0.md`, `K1.md`, ...), `STATUS.md`, `DECISIONS.md` (KDS1-KDS15), and the configuration
  fragment `k0.config`.
- `vmm/`: kdvmm, the demo's reference VMM (Go on `/dev/kvm`: the in-kernel irqchip and PIT, the 32-bit boot protocol, a
  16550A at 0x3f8, e820), built by TamaGo's go (`bin/kdvmm`). At K7 its parts move into Arbace's box.
- `ref/`: the references: `boot-k0.txt` (the transcript, byte for byte, CR LF included), `boot-k0.edn` (its boot record),
  `build-k0.edn` (the build's record: digests, sizes, the banner, the symbols the judge checks against), and `k0/` (the
  second boot, the build at another path, the controls' builds and boots).
- `test/classes-k0.edn`: the transcript's recorded classes, each with its rule and reason.
- `bin/`: `fetch`, `ref-k0` (the oracle tier: by hand), `kdvmm`, `judge-boot`, `demo`; `bin/lib/` their shared parts.
- The store, never committed: `KERNEL_DEMO_STORE`, by default Arbace's `.tmp/kernel-demo` (`bin/lib/store.bash`). It holds
  `src/` (the tarball and its tree), `vmm-bin/` (kdvmm built), `work/` (each build and boot), `demo/` (`bin/demo`'s logs).

## License

The demo's own content is Copyright (c) the Arbace authors, under the Eclipse Public License 1.0, like Arbace and
ghidra-demo. `LICENSE.md` holds its text and says what the records hold. Linux itself (GPL-2.0) is fetched by its pin and
not included.
