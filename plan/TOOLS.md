# Arbace's own tools for the kernel's build

The kernels that `bin/demo check` holds are built by the usual tools: gcc, GNU as and ld, make, the kernel's own objtool. This page says how far Arbace can stand in
for them. **None of it is held by this repository's checks.** The numbers are from Arbace's documents named beside them, in the commit that
`plan/RUN.md` names ("Which Arbace"). The judge is always the same: the bytes that the usual tool wrote for the very same build.

## The minimal kernel, with nothing of binutils

On 2026-12-26 the minimal kernel (K0) was built with a `PATH` that held no `as`, `ld`, `ar`, `objcopy`, `nm`, make, python or perl. `vmlinux` before and after stripping, the setup part,
the wrapper and the bzImage came out **byte for byte as the usual build's**. It took 20 minutes with two jobs, in three pieces, each going on where the last was stopped
(Arbace's `doc/core/KERNEL-HOST-SURVEY.md`, §6). Of its 619 object files 570 are equal byte for byte too, 28 have the same contents in another layout, and 21 list their symbols in another order.

| a usual build runs | here |
|---|---|
| make | Arbace's driver, **after a first build by make was recorded**; 15 files, the configuration among them, are taken from that build. Since then it needs no recorded build: next section |
| as | Arbace's assembler |
| ld, ar, objcopy, nm | Arbace's linker and its companions |
| objtool | Arbace's passes. objtool's checks, which only warn, are not among them |
| four C programs that the build compiles and runs (`mkcpustr`, `vdso2c`, `modpost`, `mkpiggy`) | the same sources, run by Arbace's C interpreter |
| xz | Arbace's compressor |
| gcc's preprocessor for the assembler files and the linker scripts | Arbace's |
| **gcc's compiler proper** | **gcc's**: 574 C units |
| **the shell**, and `sed`, `awk`, `sort` and the like in five of the kernel's scripts | **the host's** |

## From the configuration file alone

On 2026-12-27 Arbace built the minimal kernel with no recorded build beside it: it read the kernel's makefiles itself, wrote the files that make writes, and called gcc for the C. It was given the configuration and the usual build's identifying number, which stands in the image. `vmlinux`, the setup part and the bzImage are again byte for byte the usual build's.
Of the commands that make would run, 1,111 of 1,112 are the same text; the other holds a size that is filled in while building. For Alpine's image and its three modules all 3,158 commands are the same.
(Arbace's `doc/core/KERNEL-HOST-SURVEY.md`, §6.)

**Alpine's bzImage and three modules**, the same day, from the configuration too, but **not from the C**: the objects of its C units are gcc's, copied from the usual build. 2,365 files were copied so, 807 made by Arbace, 6 by programs that the build itself compiles,
2 by the configuration's own program, 9 by another tool. No file was refused.

- **The same byte for byte:** `System.map`, the image before it is packed (`compressed/vmlinux.bin`) and its relocations, the table of exported symbols, and the three modules.
- **Not the same:** `vmlinux`, where the debugging sections are left out; and `setup.bin`, `vmlinux.bin` and `bzImage`, by the packing. Both packed images unpack to the same bytes.
- **Taken from the usual build besides the objects:** the kernel's table of types (BTF), and the build numbers of the two vDSO images.
- **Booted** the same day in two of the boots of `bin/boot-units` (the plain machine, and the one with ACPI's tables): `bin/judge-boot` finds no problem against the usual build's transcripts, 373 of 380 and 275 of 282 lines byte for byte, 7 each in its classes (times and the like). The other two boots weren't run.

These builds are reported, from their logs; this repository holds no record of them.

A kernel whose C is Arbace's own compiler's too is `native-7` (`native-6` but for the 20 units of 16-bit code); they have records here (`plan/KN.md`).

## Whose bytes they are

The linker can say what each byte of the image came from (the same document, §5). Of the 3,181,885 bytes that the minimal kernel loads from its file, **85 % are gcc's**, compiled from C. 13.90 % come from Arbace's
assembler and linker. With six C units compiled by Arbace's own back end, not by rustc or gcc, it is 14.77 %, and that image boots to K0's transcript. Most of what the
assembler makes are page tables full of zeros: of the bytes that are not zero the two shares are 2.41 % and 3.86 %.

## Alpine's configuration

No whole bzImage of it has been made by Arbace's tools. What has been compared, piece by piece (§7 of the same document, and `doc/asm/KERNEL-OBJTOOL-SURVEY.md`):

| piece | state |
|---|---|
| the last link, from the `vmlinux.o` and the type information of the usual build | equal: `vmlinux.bin`, the list of places that relocation changes, 201,147 symbols |
| the table of symbol names | equal, 163,871 names |
| the setup part, the wrapper, the bzImage, from the usual build's `vmlinux` | equal |
| objtool's passes | equal on its 2,284 units one by one; over the whole `vmlinux.o` its stack-unwinding table too, 396,250 rows, but in 412 s and 4.6 GB where the kernel's own tool takes 7.6 s |
| joining all objects into `vmlinux.o` | **not equal yet**: refused, by name, for a kind of note it cannot merge |
| type information (BTF) from the C text, without debugging data | tried on 28 units and merged into a kernel that boots; not joined to the build |
| the C files, 2,304 | gcc's |

## A stack through Rust

When the kernel prints how it came to a place, it walks the stack by tables that objtool adds to the objects. A Rust unit needs them as a C unit does. **Tried apart on 2026-12-26**
(`doc/asm/KERNEL-OBJTOOL-SURVEY.md`, §5.4): Alpine's kernel with ten units of `lib/` in Rust (the ladder's `alp-1`), its tables written by Arbace's passes instead of the kernel's tool.

- The linked kernel is the same byte for byte as with the tool's object, and it boots.
- A module of ours made the kernel print four stacks: from the middle of a Rust function's work, at its end where it has left by a jump, at a warning that Rust code gives, and at a fault inside a Rust function. Each has the same frames in the same order as with the C kernel, 9 to 12 of them.
- Control: with 17 rows of one function's table made wrong, the first stack breaks off after 3 frames.
- One stack is shorter than C's: a probe at the first instruction of a Rust function that begins with a one-byte instruction. A C function that begins so is cut the same way in the C kernel.

## The controls

Each tool has a small test of its own in Arbace, with planted faults that the test must find (`bin/repr-asm gld-check`, `ldr-check`, `recorded-check`, `make-check`). They need no kernel.

## What is missing

- A compiler for all of the kernel's C in place of gcc: the minimal kernel has one since `native-7` (`plan/KN.md`), Alpine's hasn't. Either c2r and rustc (the ladder, `plan/LADDER.md`), or Arbace's own back end (`plan/KN.md`).
- The five scripts, and with them the shell.
- **Done since: the 20 units of 16-bit code in a kernel** (`native-7`; it booted through QEMU's BIOS, `results/k3/native-7-bios.txt`). Before that, reported on 2026-12-27: Arbace's compiler takes all of them, and the setup part linked from them ran in a small test machine up to its jump into the kernel, with the same calls to the BIOS as gcc's for 11 command lines and video modes.
  Its code is 1.30 times gcc's in size.
- Alpine's kernel from its configuration with its C compiled in the same run, and its table of types made and not taken over.
- A record in this repository, with a check that `bin/demo check` runs. Until then this page is a report.
