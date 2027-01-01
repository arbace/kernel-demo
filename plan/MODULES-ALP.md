# Alpine's x86-64 modules in Rust

The modules that alp's boots load (`plan/ALP.md`; `plan/alp.modules`), printed by Arbace's c2r as the kernel's own units are, joined by Kbuild's steps and loaded in the guest. No module comes near the host's kernel, and nothing is mounted on it.

**The units**: 25 modules, 123 units, all C (`ref/units-alp-modules.tsv`: each unit's text by its own recorded command). ext2 has 15, ext4 37, bridge 24, dm-mod 14; mbcache, virtio_blk and 12 others one each. `bin/ladder --ref alp` takes them by name as vmlinux's (`fs__ext2__super`).

**The join** (`bin/ladder batch NAME --to ko`, `bin/lib/ladder_mod.py`), in a directory of its own, a module at a time:

1. the units' objects under C's names, and one copy of our runtime where a unit asks for something of core (mbcache asks for nothing and goes without): `ld -r` as the module's list has them;
2. objtool over the joined module, with the options C's had: the return thunks, retpolines, ORC, the seals of ENDBR, `__pfx_` before each function. A built-in's object goes through it in vmlinux.o;
3. modpost for this module alone, the others' exports read from C's `Module.symvers`. It writes `__this_module`, `.modinfo` and the versions of the names asked for. The kernel checks these (MODVERSIONS), and a Rust object asks for others than C's (no `__stack_chk_fail`). The versions of what a module *exports* stay C's own, for genksyms reads C;
4. the `.mod.c` by gcc, with its recorded command: that object, and `.module-common.o`, are Kbuild's glue and stay C;
5. the last link with `module.lds`; then the types: `.BTF` is C's module's own, laid over vmlinux's table, which each of our kernels has byte for byte; the numbers in `.BTF_ids` are written by the kernel's own `resolve_btfids`.

No signature: the configuration takes a module without one and marks it (`E`); C's are not signed in these boots either.

**Control of the join** (`bin/ladder --ref alp ko-control`): from C's own objects these steps give the very bytes of each of C's 25 modules, the build id too.

**The boots** (`bin/boot-ko DIR OUT BOOT...`): the reference's archive with these modules in the places of C's, judged against C's transcript. Four lines tell the archive's size; `bin/lib/ko_ref.py` computes them for the new one. `ko` is a boot for this purpose (`init/init-ko.sh`, `init/ko.c`, C's record `ref/alp/ko.txt`, twice): ext2 before mbcache is refused; the three are loaded, used on two disks, refused to go while they are used, taken out with nothing left behind, loaded again.

**Why `ko` exists** (2026-12-28): a fault planted in the Rust of each of the three (`bin/ladder batch NAME --to ko --plant UNIT`, `MUTANTS` in `bin/lib/k3.py`) is found by `ko`, and by OpenRC's boot none of them is.

| the fault | OpenRC | `ko` |
|---|---|---|
| ext2 counts its free blocks from the second group on | passes | 6 lines differ: the free blocks, and what each step takes |
| mbcache never finds an entry by its key | passes | 2 lines: the value that three files share takes 3 blocks, not 1 |
| virtio_blk asks for the even sector below an odd one | passes | 2 lines: what was written is not in its place |

The third shows only because the part reads back from another sector too; a read at the place of the write gives the same bytes with the fault (read, not tried: that comparison alone was never run against it).

**By hand**: `bin/boot-ko tty` starts our own kernel (alp-9: every C file translated, ten functions in four of them still C) at a terminal, with all 25 modules loaded and Alpine's files on an ext4 as the root, made for the start by `mke2fs -d` from the files of alp's disk (nothing is mounted here). The kernel and the modules are in the store's `work/7.3.11/k4/alp-9`; its README says where each file came from (tun and bridge there are from the print before, with 4 and 2 size checks fewer than gcc's). The modules lie in `/tmp/mod` too, for `rmmod` and `insmod` of those the root doesn't hold. `exit` ends it, Ctrl-] pulls the plug; nothing is kept. `BOOT_KO_KERNEL=alp-11-ko bin/boot-ko tty` starts the kernel whose 2,229 C units are all Rust (alp-11) with the 25 modules that have nothing of gcc's in their units, from the store's `work/7.3.11/k4/alp-11-ko`; `alp-10-ko` is the pair before it.

**The 25** (2026-12-29; `results/k4/m-alp-11.tsv`, and `m-alp-11h-h.tsv` for the hardened ones: each unit with c2r's commit): **all 123 units are in Rust, and nothing in them is gcc's: no function, no variable.** The one C file left in a module is its `.mod.c`, which modpost writes (the module's own structure, versions and exports) and gcc compiles.
That was read three ways: no print has a part in C, the join says 123 units in Rust and 0 in C for the 25, and the joined object of each module, before its `.mod.o`, names rustc 1.99.1 alone as its compiler. ext4 has 37 units, bridge 24.

- **On `alp-11`, one processor** (`results/k4/boots/ko-25-own`), the kernel that has nothing of its 2,229 C units in C: `bin/boot-ko`'s five boots, `openrc`, `units`, `modules` (it loads all 25), `more` and `ko`, pass with 0 problems, and the disks are clean. **ext4 on its six disks and as the root**, each through a power cut: line for line C's.
- **On `alp-12` and `alp-12h`** (`boots/ko-25-alp-12`, `ko-25-alp-12h`, 2027-01-01), the kernels over one crate: the same files, none of them hardened, pass the same five boots, the disks and the root.
- **Hardened, on `alp-11h`** (`boots/ko-25-own-h`): the same units compiled with the C's stack protector and cleared registers pass the same five boots, the disks and the root. In `units`, `modules` and `more` the judge takes the step of 1,008 KiB that `plan/K0.md` explains.
- **Two processors**, under QEMU without KVM (`two/` in both folders): `modules` and `more`, twice with C's modules (`c1`, `c2`) and twice with ours (`r1`, `r2`). No complaint of the kernel in any, each disk clean. What differs is clocks, the archive's size, lines cut by the kernel's own, and "a narrow way" of `more`: a socket is told of a smaller width at once or not yet, and with C's modules too it comes both ways.
- **What the Rust checks less or more than gcc's objects**, each read: a size check fewer in bridge's `br_netlink`; the warning that a copy runs past its field fewer at one place in `virtio_blk` and at four in `xfrm_user`, where no copy can (`plan/checks-less.tsv`); a check more in `af_alg` and `tun` (`plan/copies-kept.tsv`). `esp4` and `esp6` keep a call of `__put_netmem` on a branch that is never taken.

Before it, with 39 variables of gcc's in 19 units (pointers to `init_module` and `cleanup_module`, and `llc_packet_type`), which a new print by a later c2r took away:

- **One processor** (`results/k4/boots/ko-25-rust`), the kernel `alp-10`, which has no function in C either: `bin/boot-ko`'s five boots, `openrc`, `units`, `modules` (it loads all 25), `more` and `ko`, pass with 0 problems, and the disks are clean.
- **Two processors** (`boots/ko-25-rust/two`), under QEMU without KVM: `modules` and `more`, twice with C's modules (`c1`, `c2`) and twice with ours (`r1`, `r2`). No complaint of the kernel in any, each disk clean. What differs is clocks, the archive's size and lines cut by the kernel's own; C's two starts differ from each other in two lines of the programs in the same way.
- **ext4 alone**: the six disks and the root (below), line for line C's.
- **On `alp-11`** (`boots/ko-25-alp-11`): the same 25 files, byte for byte, pass the same five boots with 0 problems, the six disks and the root with C's lines, and `modules` and `more` with two processors beside C's, as above.
- Earlier records, with parts in C: `boots/ko-25` on alp-9 and `boots/ko-25-alp-10`, where extents and super were gcc's and bridge had `__br_forward` in C.

**The last three units** (2026-12-29): extents, super and br_forward were printed last, on the arm64 host. extents was printed with kept answers of c2r's search, before the last fault there was cured. **It has been printed again since, with the cure, and no line differs but its one entry in assembly:** the fault never touched it. The change of c2r that br_forward needed was reviewed and joined, and prints the same text. None of their traps is one that a run comes to.

- extents makes every size check of gcc's object: that has none, no call of `__fortify_panic` and no warning of a write past a field. So this text can't have lost one. The warnings and BUGs stand at the same 34 lines in both.
- super makes four of gcc's five calls. The fifth, in `ext4_fill_super`, asks whether 63-n bytes fit into 64-(n+1), which is one number; the Rust text asks it too, and LLVM folds it (`plan/checks-less.tsv`).
- br_forward has the jump table that gcc's object has: `br_mst_used` three times, `nf_hooks_needed` once, for the hook whose number is known, and no entry for the call whose number isn't.

**On another kernel of ours, one command:** `bin/modules-on [--hardened | --as DIR] KERNEL OUT` makes the 25 from the prints there are, holds what the loader reads of each to C's module, and runs the five boots, the six disks and the root. What a new kernel needs of it:

- **The vermagic, the sums of the names (`MODVERSIONS`) and the types** need no step. A module is made against C's build and never against our kernel, and our kernels keep C's sums: the same files run on alp-9 and alp-10. So plain modules go on to the next kernel as they are (`--as`).
- **A hardened kernel** takes plain modules too, but then their functions have no guard and leave registers behind. `--hardened` compiles all 123 units again with both, from the same prints, and gives each module its own pieces, since no piece of the kernel is exported (`plan/HARDENING.md`). The thunks for returns and indirect jumps are in the plain ones already.
  All 123 units compile so and objtool says nothing; 404 returns in 17 modules go by a piece, and none clears a result (`bin/lib/results_kept.py modules`, by gcc's own types, with a planted fault told). They pass on `alp-11h` (above), and the boot `modules` of an earlier set passed on C's kernel, alp-10 and alp-11 too, none of them hardened.
- **Six units had to be printed again** for it: `ext2/trace`, `jbd2/journal`, `ext4/ext4_jbd2`, `extents`, `inode` and `super`. They have entries of c2r's own in assembly (most are `perf_trace_...`), made before c2r was told of the room in front of a function and of the registers to clear there. All six are in the 25 above.

**ext4 on a day's work** (`bin/boot-fs`, `init/fs.c`, `init/init-fs.sh`; `results/k4/boots/fs`): directories of thousands of names, renames, links, extended attributes, ACLs, holes and every kind of fallocate, files in their inodes, many small files with fsync, four processes at once, a file larger than the guest's memory, mapped and past the cache, marks and ioctls, a resize while mounted, remounts; the sums of all of it, a power cut, a second start that replays the journal, the sums again, much of it deleted. Six disks:

| disk | what it is |
|---|---|
| `day` | as mke2fs makes an ext4 today, with inline data; at the end the disk is full but for a deleted directory's blocks, a file takes these, and the power goes |
| `old` | blocks of 1 KiB, no extents, the data through the journal |
| `wide` | clusters of 64 KiB, values in inodes of their own |
| `fast` | fast commits: 280 steps, each synced, all there after the cut |
| `odd` | the guard against two mounts, verity, encryption, file handles, a swap file, three kinds of shutdown |
| `bare` | the same without a journal; unmounted, no power cut |

C's modules and ours on the same kernel (alp-9, and since 2026-12-29 alp-10) say the same, line for line, and the host's `e2fsck -fn` finds each disk clean.

**That it finds a fault** was tried with three, one at a time (`MUTANTS` in `bin/lib/k3.py`):

| the fault | found |
|---|---|
| an ACL read from the disk loses the right to write | `odd`, first start: the rights read back |
| fsync waits for nothing | `fast`, second start: the last files are gone or empty. The first start shows nothing |
| the replay writes a revoked block again | `day`, second start: the file in the directory's old blocks. `old` and an earlier `day` let it pass; `day` ends as it does because of this |

`bin/boot-fs DIR OUT root 2` is Alpine's OpenRC with its root on an ext4: the same 69 lines with C's modules and with ours.

**How much of it that enters**, by C's modules (`--count`: a probe at each function, by address; tracing's own stubs left out): 663 of ext4's 767 functions and 127 of jbd2's 148. The rest by name: `results/k4/boots/fs/not-entered.txt`. A function entered is not a function tried in every way.

**Less than C's** (the plain modules; the hardened ones, `ko-25-own-h`, have the first of these too):

- the stack protector: 812 functions of C's 25 modules have it, and in ours none has: the plain modules are compiled without it, as the plain kernels are;
- size checks that gcc makes and ours don't (`plan/checks-less.tsv`): br_netlink 1, of a length that the device carries (`priv_len`). (xfrm_user has six calls of a check fewer than gcc's object and loses none: places that ask for the same share a call);
- warnings that a copy runs past its field: 4 in xfrm_user, 1 in virtio_blk;
- c2r says of seven ext4 units (dir, fast_commit, inline, mballoc, namei, verity, xattr), and of br_ioctl, that it lost a size somewhere; the count of the checks in both objects shows none missing.

**More than C's**: one check of a copy in af_alg and one in tun_do_read (`plan/copies-kept.tsv`), each of a variable on the stack with a constant length.

**A fault of c2r that none of these texts meets**: since 2026-12-28, 07:58 UTC c2r said that nothing is left behind a place reached by a step back, and a check could stop a sound kernel there (`plan/ALP.md`). Of our units, 43 functions reckon such a size when they run. In each the place lies at or behind the start it is measured from (looked for by a script and read, not in gcc's objects).

**What comes next** (written 2026-12-28):

1. Done 2026-12-29: ext4's extents and super in Rust, and every check above once more with them.
2. The functions of ext4 (104) and jbd2 (21) that the six disks don't enter, sorted by their names and not yet each by its code:

| how many | what they need |
|---|---|
| 28 | they run when the module is loaded or taken out, where no probe stands: every boot runs the first half of them, unseen by the count |
| 16 | a damaged disk, or one that fails while it is used |
| 12 | quotas: more modules in the archive |
| 9 | clusters with delayed allocation; `wide` is mounted without |
| 8 | a disk of another make: the Hurd's, small inodes, the first revision |
| 5 | a disk that takes a discard, which the monitor's doesn't |
| 47 | not looked at yet: whether each can be reached at all |

3. br_netlink by the cured c2r, for its one check. The three of xfrm_user need a rule of c2r's for a block that kmemdup made: a print by a later Arbace gives the same module, byte for byte.
4. The modules that `bin/boot-ko tty` loads, moved to the later prints; the command stays the same.

## arm64's 38 modules (2026-12-29)

**All 38 load and do what C's do, on C's kernel and on `m2n`** (`m2` of `plan/ARM64.md`, every C unit that has code in Rust but one, with 654 static functions named as gcc names such parts)**.** Their 169 C units are in Rust, with nothing of gcc's in them; `libsha3` has an assembler file of the kernel's (`sha3-ce-core`), and each module its `.mod.c` by modpost. `ref/arm64-modules/modules.tsv` has a row a module.

- **How they are made** (`bin/lib/modules_arm64.py`): the units by rustc 1.99.1, plain (no guard, no signed returns), linked by Arbace's own arm64 linker in the order of C's build. 20 of the 38 ask for Rust's own checks (an empty Option, an index past its end), which the kernel has but doesn't export, so each has them itself: a line of the log and a BUG. `__versions` is written anew for the names each asks for.
- **What the loader reads is C's in all 38**: exports, versions, vermagic, parameters, the module's structure, types. They have **no signature**, for the key is the C build's alone: the kernel says so once and marks itself tainted, and that is the first class of the judge.
- **The boots** (`ref/arm64-modules/`, `bin/judge-arm64-modules`): a program of 15 parts loads all 38 and works with them, in five boots each with C's modules and with ours: C's kernel twice and `m2n` on one processor, both on two. All 15 parts come through in each, and no line differs but the classes: the taint, the modules' bytes in whole pages, the start's own figures, the order of two printers, and a word on a read-only array that comes once or twice with C's modules too. Nine altered transcripts are refused. On two processors the line on the freed archive came 37 lines later with ours; with C's it moved by one in 15 boots, and ours is one boot.
- **Their tables** were compared with gcc's by `rows.py`: no row lost but two checks that can't fail (`plan/bugs-less.tsv`).
- **Linked twice:** the files in `modules.tsv` and the two boots on `m2n` are of the second link. Against the first, 26 files are the same, and in 12 only the names of 50 functions (`NAME.isra.0`) and the build id differ: code, data and relocations are equal. The three boots on C's kernel were made with the first; it passed on `m1` too.
- **Not shown:** which of their functions ran. The program loads `crc16`, the two `nf_defrag`, `failover` and `net_failover`, and little of them runs.
