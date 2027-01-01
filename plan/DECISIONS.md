# The decisions KDS1-KDS15

"The user", here and on the other pages, is the person who orders this work and decides. "Not ruled" on a page means: a choice made while working, which the user hasn't decided.

Proposed by the survey (Arbace's `doc/KERNEL-DEMO-SURVEY.md` §11), **all taken as
recommended by the user on 2026-12-07**. Each line gives the choice and where it shows in this repository. A later change is a
new dated note under the decision, not an edit of it.

| | decision | taken (2026-12-07) | where |
|---|---|---|---|
| KDS1 | the repo | (a) a bare repository beside ghidra-demo, public as `github.com/arbace/kernel-demo` on the user's word; EPL 1.0 for the demo's own content; the kernel only pinned, nothing of it committed; the transcripts' status noted in LICENSE.md | this repository; LICENSE.md |
| KDS2 | the pin | (a) Linux 7.3.8's tarball by SHA-256, frozen for the quest, a re-pin only between milestones by decision; plus kernel.org's signature by a pinned keyring. Until the keyring is approved: the SHA-256 alone, (b) | `pin/linux.edn` (`:signature {:checked false}`): **the keyring is not done** |
| KDS3 | the build's host packages | (b) fetched as apks into the store now, (a) in Arbace's doc/ALPINE.md when the line is approved. *Note, 2026-12-07 (the user):* flex, bison and elfutils-dev were installed on the host (`apk add`), so the reference build uses the host's packages, pinned by version in `pin/toolchain.edn` and checked by `bin/ref-k0`; the store's apks are not used. doc/ALPINE.md gains them later | `pin/toolchain.edn` |
| KDS4 | the VMM | (c) kdvmm, a small reference VMM in this repository, for K0-K6; (a) Arbace's box at K7; (b) a pinned QEMU as a second witness when an install is approved | `vmm/`, `bin/kdvmm` |
| KDS5 | the endpoint | (a) "Kernel panic - not syncing: No working init found." with `CONFIG_BLOCK=n` and `console=ttyS0`; the VMM stops at the end marker | `plan/k0.config`, `vmm/main.go` |
| KDS6 | "exactly as the original" | (a) every line byte for byte but four classes, each class's numbers checked against their own source | `test/classes-k0.edn`, `bin/judge-boot` |
| KDS7 | unsafe now, safety later | (a) mechanical unsafe Rust for K0-K7; safety a separate survey (K8), judged by the same transcript | the plans |
| KDS8 | nightly features | (a) no unstable language **feature** in a translated file; unstable compiler **options** (`-Z ...`, by `RUSTC_BOOTSTRAP=1`) are allowed for them, as for core and compiler_builtins: which, and what each is for, in `plan/HARDENING.md` (the user, 2026-12-29; until then the text said stable Rust for every translated file, which the options never kept) | K2-K5's plans |
| KDS9 | the ladder's mechanics | (a) one Rust object per C TU, swapped into the kernel's build tree after a C build, the link steps rerun by the demo's driver; core.o and compiler_builtins.o once | K3's plan |
| KDS10 | c2r's place | (a) in Arbace (`arbace/c2r/`, `bin/c2r`, its spec and fixtures), out of the crops' records and of REAP, like j2g | Arbace |
| KDS11 | asm that `asm!` cannot express | (a) the survey's map with rewrites by rule; a statement left over keeps its function in a C shim TU, counted and classed | K4's plan |
| KDS12 | repr/c's input and its asm | (a) gcc's `-E` output, recorded per TU by digest, and extended asm structured in the converter (doc/c/SPEC.md §7.9) for K1-K5; (b) the port's own preprocessor later | `plan/K1.md` |
| KDS13 | the Rust side's reproducibility | (a) `codegen-units=1`, a fixed `-C metadata`, `--remap-path-prefix`, rustc pinned, each object's digest recorded, built twice at every milestone | K3-K5's plans |
| KDS14 | the link | (a) the host's ld with the kernel's `vmlinux.lds` until K7, then Arbace's linker with a linker-script reader | K7's plan |
| KDS15 | the boot path | (a) the bzImage by the 32-bit boot protocol, the wrapper staying C until K6; (b) PVH as a cheap second path for K3's debugging | `vmm/main.go` |

## Notes added later

- **KDS2, 2026-12-25 (the user):** "yes, move the demo to Linux 7.3.11". The re-pin is taken between milestones: K0 to K2 and K3's first 23 units stand on 7.3.8 and are
  made again on 7.3.11 (the reference first, then the 23 units printed again). `pin/linux.edn`, `pin/alpine.edn`. kernel.org's latest stable on that day was 7.4 (2026-12-20);
  7.3.11 is what Alpine ships, and the aim is Alpine's kernel.
- **The configuration, 2026-12-25 (the user):** the minimal configuration was for simplicity; the aim is Alpine's own kernel, as identical as possible, reached in steps:
  the minimal's units; what lets programs run; PCI, ACPI, virtio, block, ext4, modules, the network; the rest. The second reference boot with a small first program is part of step two.
- **Alpine's plugin latent_entropy, 2026-12-27 (the user):** it stays off in the reference `alp` and in the kernels with Rust held to it, and the pages say what that costs: the randomness early in the startup is weaker than in the kernel Alpine ships (`plan/ALP.md`, ALP-D2). This is x86-64's reference; the C kernel of arm64 was built with the plugin (`plan/ARM64.md`).
- **One shared crate, 2026-12-27 (the user):** what the kernel's headers give the units stands in one Rust crate from now on, not in a copy in each unit, since the machine code is the same. `bin/ladder` does so when asked (`--crate`); it becomes the default once the
  minimal kernel has booted over it, which it has not yet (`plan/LADDER.md`, "One crate for the headers"). *Note, 2026-12-29:* it has booted so, `c-one` (`plan/CRATE.md`).
