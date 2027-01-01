# The road from B4c to Alpine's own configuration

The aim (the user, 2026-12-25, `plan/DECISIONS.md`): Alpine's own kernel, as identical as possible, reached in steps. B4c (`plan/B4C.md`) boots Alpine's
busybox and OpenRC with a disk and sockets. This is what lies between it and Alpine's `linux-virt` 7.3.11: 2,227 C units in vmlinux and 2,894 in modules, against
1,003 in B4c. The order and every choice are recommendations, **not ruled**.

## In short

**Where it stands, 2026-12-28.** The road below was drawn when no unit of Alpine's kernel was in Rust. The C kernel of Alpine's whole configuration is now a recorded reference, `alp`, with six boots (`plan/ALP.md`); one option is off by decision, gcc's plugin
`latent_entropy`, which weakens the randomness early in the startup. All its 2,229 C units are in Rust in one kernel, `alp-10`, 2,180 of them whole; it passes the six boots, which enter a little over a third of its Rust functions. In C: no function, 31 statics in 21 units, 16 `asm` statements in 5 (`plan/ALP.md`).

**The end is already in sight in C.** On 2026-12-26 a kernel of Alpine's whole configuration (7.3.11-0-virt, built here) was booted on kdvmm with 1 GiB and B4's disk: a small initramfs loads
three modules (mbcache, ext2, virtio_blk), mounts the disk and hands over to Alpine's busybox and OpenRC, which run to the halt in 9.2 s, without PCI and without ACPI. That first boot was from a scratch directory, not recorded or judged; the recorded ones are `plan/ALP.md`'s. So the steps
below are not needed to see Alpine run. They are there to judge each group of units on its own, and for the Rust that has to stand in them; the devices of steps 7 to 10 are what such a machine still lacks.

1. **Everything is reachable, and nothing found so far stops it.** The machine needs four things it lacks: a PCI bus, ACPI's tables, an I/O APIC's use, more processors.
2. **The largest cost is not the new units but the old ones read again.** An option that changes a common header changes the text of nearly every unit: from B2 to B3 9 of 599
   units kept theirs, from B3 to B4 80 of 703, from B4 to B4c 62 of 773. So the options that change all units come first, before many units are printed in Rust, and a
   ladder of the whole kernel is climbed once, on the last configuration, not once a step.
3. **Hardening comes last, and needs rustc's unstable options** (allowed: KDS8, 2026-12-29): four of its compiler options exist in rustc under `-Z` alone, two not at all.
4. **Vmlinux first, modules after**: Alpine ships 889 module files, most of them drivers and file systems that a machine of ours never loads; it uses about a dozen.

## Turned round on 2026-12-26: one configuration, not a row of them

The order below was made to have the options that change every unit first. Measured since: **every step does that**. A sample of K0's units was preprocessed as each step's options were added to those
before it; how many kept their whole text, the key by which the ladder knows a print:

| the step's options | texts kept |
|---|---|
| 1 the core's shape | 0 of 106 |
| 2 modules | 2 of 27 |
| 3 ext4 | 6 of 27 |
| 4 control groups, memory | 2 of 27 |
| 5 security, keys, io_uring | 2 of 27 |
| 6 tracing, BPF | 0 of 27 |
| 7 PCI, block, virtio | 3 of 27 |
| 8 ACPI | 2 of 27 |

11 to 13 aren't measured; 9 and 10 change no option of vmlinux. (Every fifth, then every twentieth unit in vmlinux.a's order; `make prepare` at each configuration, no build; the control, one configuration read twice, gives the same texts.)
The references before it say the same: K0 to B2 35 of 539 kept, B2 to B3 9 of 599, B3 to B4 80 of 703, B4 to B4c 62 of 773.

So a ladder that follows the steps prints everything several times, whatever the order. Instead there is **one configuration, Alpine's whole one**: the reference `alp` (`plan/ALP.md`), in which units turn to Rust set by set.
The steps stay as what they also are, sets of units and what each asks of the machine. K0, B2 and B3 stay where c2r's faults are found soonest. This order is a working choice, **not ruled**.

## The steps, in the order recommended

Units and lines: C units that the step adds to vmlinux beyond B4c, and as modules (`+m`); lines of their .c files as they stand. The configuration's options are resolved group by group from Alpine's own;
how, is at the end.

| | step | options | vmlinux | modules | what it is seen by |
|---|---|---|---|---|---|
| 1 | **the core's shape**: SMP (one processor in the machine), PREEMPT_DYNAMIC, NUMA, jump labels, IA32 | SMP, NR_CPUS=256, PREEMPT_*, JUMP_LABEL | 79 units, 68 k | 3 | the same programs, the same lines |
| 2 | **modules** | MODULES, their signing, gzip, MODVERSIONS, the keys | 83, 38 k | | `modprobe` of ext2 and packet, which B4 builds in |
| 3 | **ext4** | ext4, jbd2, quota, NLS, encryption, verity | 26, 15 k | 102, 135 k | the root as `setup-alpine` makes it; a disk cut off in the middle of a write is mended |
| 4 | **the core's own, no device**: control groups, huge pages | CGROUPS, MEMCG, THP, HUGETLBFS, KSM, PSI | 52, 73 k | | OpenRC's `cgroups`; a memory limit that holds |
| 5 | security, keys, crypto; io_uring, seccomp, kprobes, power | AUDIT, APPARMOR, KEYS, SECCOMP, IO_URING, SUSPEND | 148, 110 k | 159, 66 k | a seccomp filter, an audit line, a profile |
| 6 | tracing, BPF, BTF | FTRACE, BPF_SYSCALL and its JIT, DEBUG_INFO_BTF | 133, 175 k | 18 | a trace of one call, a BPF program loaded |
| 7 | **PCI**, the rest of the block layer, virtio over PCI | PCI, PCI_MSI, VIRTIO_PCI, bfq, partitions | 92, 83 k | 20 | the disk found on the bus, not on the command line; partitions |
| 8 | **ACPI**, PnP, DMI | ACPI, RTC_CLASS | 261, 140 k | 10 | the power goes off; the processors come from its tables |
| 9 | **more processors** | none: the machine's | | | `nproc` says 4 |
| 10 | a network card | virtio_net (=m) | | 1 | `eth0` with an address of its own |
| 11 | EFI, relocation, KASLR, kexec | EFI_STUB, RANDOMIZE_BASE | 45, 24 k | 4 | the image started as Alpine's boot loader starts it |
| 12 | guests and hosts; the drivers in vmlinux; what is left | XEN, HYPERV, SCSI, ATA, MD, IOMMU, INPUT, netfilter's core, IPsec | 331, 275 k | 87 | nothing new: they find no device |
| 13 | **hardening, mitigations** | retpolines, return thunks, IBT, call depth, FORTIFY, stack protector, zeroed registers | 7, 3 k | | `/sys/devices/system/cpu/vulnerabilities` as on Alpine |
| 14 | the modules a user needs, then the rest | netfilter, bridge, overlayfs, … | | about 2,500 | nftables, containers |

B4d to B4g of `plan/B4.md` are steps 3, 2, 7 with 8, and the rest; the order there is replaced by this one.

**Why this order.** Steps 1 to 6 need nothing of the machine, and step 1 changes every unit's text, so it is taken before any large batch is printed. With
one processor the boot stays the same at each run; more processors come when ACPI can name them (step 9). Modules before ext4: ext4 is a module in
Alpine, and what is `=m` there can then be `=m` here. Hardening last: it changes no result, only how the code is compiled, and it is where Rust falls short.

## What each step asks of the machine and of Arbace

| | kdvmm (KVM) | x86m (Arbace's own processor) | c2r and rustc |
|---|---|---|---|
| now | a processor, the serial line, virtio's disk over MMIO; a keyboard and a mouse at an 8042 (`plan/INPUT.md`) | the same but for the keyboard and the mouse (the 8042 about 300 lines, as `vmm/i8042.go`). **Alpine's whole configuration boots there already** from its bzImage, with B4's disk, to the halt (`bin/emulate-alpine`, `results/alpine/`); AVX and AES are hidden from it | the units of B3 to B4c: not yet printed (2026-12-26; B4's are since, `b4-773`) |
| 1 | nothing | `lock` prefixes and `%gs:` are there; compatibility mode only if a 32-bit program is run | SMP's atomics and per-CPU data right by reading; **static keys** in 787 units, **asm goto with outputs** in 19 |
| 2 | nothing | nothing | the loader is ordinary C; the aliases `MODULE_DEVICE_TABLE` makes (24 units of vmlinux, 107 of modules); an own module in Rust is a matter of its own |
| 3 | nothing | the disk | nothing known; NLS is 51 units of tables |
| 4, 5 | nothing | nothing known | `goto` back past a cleanup guard (6 units, the futexes among them); label addresses (56 units) |
| 6 | nothing | the BPF JIT writes code of its own: whatever it emits must be in x86i's families | function plus offset, if the interpreter is built (Alpine leaves it out); BTF is made by pahole from DWARF, which skips Rust: a large piece outside c2r |
| 7 | the configuration space by ports, a bus with a host bridge and a disk, the common, notify, ISR and device regions of virtio over PCI, MSI-X: about 400 lines | the same, about 400 | numbers held as pointers in tables (`driver_data`): 51 units of vmlinux |
| 8 | tables in memory (RSDP, XSDT, FADT, MADT, DSDT), the PM1 registers, an event's interrupt; the DSDT's bytecode written by hand, since `iasl` is not on this host: about 300 lines | the same tables, and an I/O APIC: about 500 | nothing new known; ACPICA is old plain C |
| 9 | a thread a processor; KVM starts them. **The transcript's lines may then come in another order** | a second processor, interrupts between them, a fixed order of turns: large | nothing: the same code |
| 10 | a network device and someone to talk to: an echo of our own inside kdvmm (about 250 lines); the host's own network only on the user's word | the same | nothing known |
| 11 | EFI's firmware, or the kernel's 32-bit and PVH entries as now; `nokaslr`, or the judge learns a random base | 32-bit code for the bzImage's wrapper (KE7 in its survey) | the stub, the wrapper and realmode are 32- and 16-bit or linked apart: they stay C |
| 12 | nothing, if absent devices are enough | nothing | Xen's paravirtual calls in 401 units: right by reading |
| 13 | nothing | IBT's and the shadow stack's state, which x86i lacks | **see below** |
| 14 | a device for each driver that is to be tried | the same | WARN in 2,292 units of modules, FORTIFY in 1,691 |

What c2r refused, or gave to the C shim without a word, is from a reading of Alpine's units of 2026-12-26 (not in this repository). Several rows have been worked on
since (WARN's local flags, `asm goto` with outputs, addresses held as numbers), so each count is an upper bound; none was tried here on a unit of B3 or later.

**Tried on B3 (2026-12-26), a rehearsal and no record.** Ten units in Rust (bsearch, cmdline, ctype, hexdump, bust_spinlocks, llist, int_sqrt, timerqueue, sort, string), printed for B3's configuration, linked
into its kernel and booted: 230 of 244 lines byte for byte, 14 in classes, as the C kernel. `bin/compare` found two calls of
23,112 that differ, and both seem to come from the code's new places, not from the Rust: an entry of the exception table, which holds distances to code, and the length of a symbol's name with its offset. Two more units, kasprintf and reciprocal_div, were refused: from B3 on `BUG` is on, a `WARN` then calls through the static call
`WARN_trap`, and the C shim that c2r writes for it doesn't declare the trampoline (`__SCT__WARN_trap`). So every unit whose WARN goes to the shim waits for that cure, on B3 and on all that follows.

**Hardening in Rust.** Return thunks, IBT's marks, the padding before functions and the stack protector exist in rustc 1.99.1 under `-Z` alone, which needs
`RUSTC_BOOTSTRAP=1`; the kernel's own Rust is built so. KDS8 ruled that out for translated files (it doesn't any more: below). For registers cleared at return and the
latent-entropy plugin rustc has nothing. The plugin is therefore off in the C reference too (decided 2026-12-27, `plan/ALP.md`, ALP-D2). Until then a Rust kernel has these off and is less protected than Alpine's on affected processors.

**Corrected 2026-12-28** (`plan/HARDENING.md`): for the registers there is a way after all, by LLVM's own file of attributes and without `-Z`; and the guard needs a step behind rustc, since rustc alone reads it from the wrong place. The units have been compiled with `RUSTC_BOOTSTRAP=1` since K3.
**Decided 2026-12-29 (the user):** unstable options are allowed for translated files, unstable language features are not (`plan/DECISIONS.md`, KDS8).

## How near "identical" can come

| | |
|---|---|
| the configuration | whole but for `latent_entropy`: 2,227 and 2,894 units by Alpine's own file. Its compiler line says gcc 15.2.0, the version pinned here |
| the C kernel, byte for byte | not tried, and doubtful: Alpine's build has its own paths, user, date and a random seed, and signs modules with a key that is made at the build and that nobody else has |
| Alpine's own module files on a kernel of ours | open. No signature is demanded (`MODULE_SIG_FORCE` is off), but the symbols' checksums must agree, and BTF is made from the very image |
| Alpine's boot, from its initramfs to a login | whole, once steps 1 to 8 stand and the initramfs holds modules of ours |

## Sizes together

| | units | lines |
|---|---|---|
| B4c today | 1,003 | |
| steps 1 to 8, vmlinux | 874 | 703 k |
| steps 11 to 13, vmlinux | 383 | 302 k |
| modules, all | about 2,900 | 2,800 k |

The C kernel builds in minutes at any of these, so the C road is limited by the machine's four new parts and by one judge a step. The Rust road is limited by the ladder: some 2,200 units, a few
minutes each today.

## Decisions, not ruled

- **RD-D1** (replaced 2026-12-26) the order of the steps as configurations. Now: Alpine's whole configuration at once, the steps as sets of units in it.
- **RD-D2** the ladder stays on K0, B2 and B3 for what it teaches, and the count towards Alpine's kernel starts at the reference `alp`.
- **RD-D3** more processors as a boot of its own beside the one-processor reference, judged as a set of lines and not as a sequence.
- **RD-D4** a network that leaves the host: only on the user's word.
- **RD-D5** (ruled 2026-12-29, the user) `RUSTC_BOOTSTRAP=1` for the hardening options: allowed; KDS8's text is corrected to say so.

## How the numbers were made

The groups are the later steps of a survey of 2026-12-25 (not in this repository), which resolves Alpine's options group by group and reads the Makefiles for the units;
its end is Alpine's configuration, option for option. From each group the units of `ref/units-b4c.tsv` are taken off here, so the counts are smaller than its own where B4 has already
taken some, and the groups are put in this order and not in its. A step's true count, when it is built on its own, will differ by the few units that belong to two
groups. B4c's own step was foretold as 258 units and added 232, 279 k lines; the 30 it left (IPsec's core and what only modules use) are in step 12. The sums pass Alpine's 2,227 by 33: some units are built in here that are modules there, and some are in two groups; not looked into further. The lines are `wc -l` of the pinned tree's files, comments and all. The sizes for kdvmm and x86m are estimates by
the size of `vmm/disk.go` (265 lines); nothing of them is built.
