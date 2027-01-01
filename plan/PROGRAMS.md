# Programs for the units that no boot enters

OpenRC's boot of Alpine's whole configuration (`plan/ALP.md`) enters a function in 1,219 of the 2,180 units of vmlinux that have any. A Rust unit among the
other 961 could be linked and never judged. **"Entered", here and in every count below, means that at least one function of the unit ran**: not that all of them did, and not that what they did was judged. The task is a working choice, **not ruled**. Later starts entered many of them, on QEMU's machines and with more programs: `plan/Q35.md`, `plan/DEVICES.md`, `plan/NET.md`, `plan/DEEP.md`. This page is as it stood before those. `plan/unreached-alp.tsv` has a row for each of the 961, with what would enter it.

## Where they lie

Sorted by the units' names and places, read, not run.

| how | what | units | functions |
|---|---|---|---|
| program | a call from a small program, or a file written (3 are left: "The last programs" below) | 294 | 4,062 |
| line | words on the kernel's command line: AppArmor, which Alpine builds and leaves out of its list | 25 | 464 |
| modules | a module that this reference does not build (61 are entered since: "Modules" below) | 98 | 1,307 |
| hardware | ACPI's tables 199, a PCI bus 47, a clock chip, a sensor or a display 38, an IOMMU 26 (four answered a program without one), a disk controller 22, EFI 15, a Management Engine 10, persistent memory 10, an input device 9, a network card or its optical module 10 | 386 | 4,220 |
| cpu | another maker's or an older processor 21, a second processor 8 | 30 | 575 |
| machine | Xen 40, Hyper-V 16, SEV or TDX 7, a guest of its own 5 | 73 | 1,190 |
| trouble | a fault of the kernel, or a debugging option | 11 | 52 |
| unread | no call found by the name alone | 34 | 127 |
| uncalled | nothing in this configuration calls it | 10 | 35 |

So 489 units need hardware, a processor or a machine that kdvmm did not give when this was written. The groups below name 477 of them; the other 12 are single cases, in `plan/unreached-alp.tsv`. By group, what each would need:

| group | units | what it would take |
|---|---|---|
| ACPI's tables | 199 | tables and a few registers in the monitor. **Done for 176**: "ACPI" below |
| a PCI bus | 47 | configuration space (0xcf8, or a table MCFG) and a host bridge that ACPI's DSDT names; a device with a capability list and MSI; a hot-plug port and a root port of PCI Express for 6 of them |
| another maker's or an older processor | 21 | an Intel processor of several generations, a Zhaoxin, a Hygon, a Centaur: this host has an AMD EPYC. Their events' units look at the processor's model first. Arbace's x86-64 machine can claim another model, KVM can't lend its registers |
| Xen | 40 | the hypervisor under the kernel: its CPUID leaves, a page of hypercalls, its event channels and rings; paravirtual ones (mmu_pv, smp_pv, p2m) another entry altogether |
| a clock chip, a sensor, a display, a serial port with DMA | 38 | a device each: a PTP clock, a thermal zone, a frame buffer, a DMA engine, a chip behind regmap. Three (`video/cmdline`, `nomodeset`, `8250_early`) may need no more than a word on the command line: not tried |
| an IOMMU | 26 | Intel's or AMD's remapping unit, by ACPI's DMAR or IVRS and its registers. Four of iommufd's ten answer a program by /dev/iommu without one ("The last programs") |
| a disk controller of SCSI or ATA | 22 | an AHCI controller or a SCSI adapter, both on PCI |
| Hyper-V | 16 | its CPUID leaves, hypercalls, the synthetic interrupts and VMBus |
| EFI's firmware | 15 | a system table, a memory map and runtime services that run in the guest |
| a Management Engine | 10 | Intel's device on PCI, with its firmware's protocol |
| persistent memory | 9 | a region by e820's type or ACPI's NFIT, whose driver is a module |
| an input device | 9 | an 8042 for one (kdvmm has it: `-ps2`), a touch screen for the rest |
| a second processor | 8 | a second vCPU in kdvmm, with its start and its interrupts; the order of two processors' lines would then need classes |
| SEV or TDX | 7 | an encrypted guest: the host's processor and firmware must offer it |
| a network card | 5 | a card with queues of its own, or a virtio one, on PCI or MMIO |
| a guest of its own | 5 | KVM inside the guest: nested virtualisation, and the modules kvm and vhost |

That is the limit of any boot on kdvmm: beyond ACPI each group wants a device or a machine that somebody writes, and some no monitor on this host can give: another maker's processor, SEV and TDX. The sorting is by names and places, and the groups are upper bounds: eight units outside ACPI's group were entered all the same, by the two new boots. **293 of the 477 are left.**

## The order

By units for the work: each part is one process of `init/units.c`, some tens of lines, some tenths of a second. "Entered" counts the units of the part's own rows that the whole boot enters.

| | part | expected | entered | what it does |
|---|---|---|---|---|
| 1 | (archive) | 26 | 24 | no program: the initramfs in eight segments, seven of them compressed, each another way (`init/segments.py`) |
| 2 | (line) | 25 | 18 | `lsm=` with `bpf` and `apparmor`; no policy is loaded |
| 3 | netlink | 46 | 35 | each command of eleven families of generic netlink, asked of the loopback device; queues made and taken away |
| 4 | net | 47 | 39 | TCP, MPTCP, UDP and raw sockets on the loopback device, IPv4 and IPv6; fast open, cookies |
| 5 | uring | 38 | 34 | some fifty operations on one ring |
| 6 | bpf | 46 | 37 | a map of each kind; programs that the verifier takes and refuses |
| 7 | files | 25 | 19 | watches, handles, ranges, quotas, mounts by steps, the scheduler bfq |
| 8 | process | 19 | 15 | futexes, interval timers, ports, a traced child, perf's events |
| 9 | memory | 17 | 11 | each advice; pages compressed, swapped out and brought back |
| 10 | int80 | 13 | 10 | the 32-bit system calls from a 64-bit program |
| 11 | trace | 17 | 10 | probes and events by tracefs's files |
| 12 | keys | 21 | 8 | keys, keyrings, a Diffie-Hellman number |
| 13 | landlock | 7 | 6 | a ruleset and a child inside it |
| 14 | kexec | 4 | 2 | a kernel loaded, never started |
| | sleep | 4 | | not done: suspend to idle |

All are in the first round, since the whole boot is as short as OpenRC's.

## The first round

`bin/boot-units`: alp's kernel, tree a, unchanged, with a first program, a disk and a command line of its own; OpenRC's transcript (`ref/boot-alp.txt`) stays as it is. **It is Alpine's kernel, not Alpine's settings**: two more security modules
on the line, and `kexec_load_disabled=0`, because Alpine's kernel refuses kexec unless told. The record is `ref/alp/units.txt` and `units-2.txt`; `--controls` changes a value or takes out a line and the judge must say which.
The program prints results alone, no time, address or process number. A call that the kernel refuses is there for the refusal, so an error in the transcript is the expected answer, not a fault.
No sources but ours, compiled by the host's gcc (`pin/toolchain.edn`); busybox is Alpine's, from the disk of `ref/boot-alp`.

**Measured, 2026-12-26 11:45 UTC** (`bin/reach alp`; columns `alp_entered`, `units`, `acpi`, `modules`, `more` and `all` of `ref/reach-alp.tsv`):

| | functions that ran, of 48,453 | units with one at least, of 2,180 |
|---|---|---|
| OpenRC's boot | 7,530 | 1,218 |
| this boot | 12,463 | 1,505 |
| the boot with ACPI (below) | 8,295 | 1,430 |
| the boot with modules (below) | 9,415 | 1,345 |
| the last programs (below) | 9,999 | 1,397 |
| any of the five | 15,380 | 1,783 |

**289 units are entered for the first time**, with 1,815 of their functions, by this boot, 183 more by the one with ACPI, 53 more by the one with modules, 40 more by the last programs; **397 are entered by none** ("What stays open"). The boot takes about 8 seconds, as OpenRC's does. Three boots: 373 of 380 lines byte for byte, 7 in the classes that `ref/boot-alp` has; the disk clean after each.
The count of functions is not quite the same at each run: OpenRC's boot entered between 7,520 and 7,540 this day, in 1,218 or 1,219 units. The units that differ are the scheduler's, locks' and memory's, where timing decides the path.
The first try had one line that changed between boots, the swap file's extents: ext2 places a file by its writer's process number. So the host's mke2fs makes that file (`bin/initramfs-units`).

One function of a unit is little. That says a boot can notice a unit that breaks at once; it does not say that its behaviour is judged. The netlink part shows the limit: most of the ethtool units answer the loopback device with "not supported".

## ACPI

`kdvmm -acpi full` (`vmm/acpi.go`; off by default, so no other transcript moves): RSDP, XSDT, FADT, FACS, MADT and a DSDT of our own bytes, with the event, control and general-purpose
registers, the timer and the interrupt 9. The order was the least set first, then the measure, then more:

| | units of the 199 | functions of 1,349 |
|---|---|---|
| the least set, `-acpi reduced`: no registers but the sleep's | 143 | 376 |
| the least set, `-acpi full`; the DSDT 173 bytes: S5, a processor, a serial port, a clock | 148 | 399 |
| the same with a test device in the DSDT, 1.7 KiB | **176** | **568** |

`full` is the one that is recorded: it enters all that `reduced` does, and `reduced` takes the old interrupts away, so the disk (interrupt 5) is not found. `reduced` stays as an option, without a reference.
The test device (`amlTest`) computes with each kind of operation: numbers, loops, strings, buffers, packages, references, fields in memory and ports, a mutex, an event. Its number in sysfs is the text of its results, so there the
interpreter's answers are judged, not only entered; they were compared by hand with what the operations must give. It also raises an event through the interrupt, whose method runs and which sysfs counts.
The boot is `acpi` of `bin/boot-units`: the same archive with `UNITS=acpi`, about 3.5 seconds, `ref/alp/acpi.txt`, 275 of 282 lines byte for byte and 7 in classes. **It ends in a real power-off**, "reboot: Power down", exit "powered off".
B4's kernel has no ACPI in its configuration, so it halts as before.

The 23 that are left: APEI (a table HEST or ERST), libata's part and ACPI's DMA (their hardware), sleep and NVS (a state S3), the wake-up of a second processor, an I/O APIC that is plugged in, PCI's interrupts, and helpers that only an error or a module asks for.

## Modules

`bin/boot-units`' boot `modules` (`init/modules.c`): the same kernel and archive with `UNITS=modules`, about 6 seconds, `ref/alp/modules.txt`, 326 of 333 lines byte for byte and 7 in classes. It loads 22 more of Alpine's modules
(`plan/alp.modules`), built by `bin/ref-alp --tree modules build` in a copy of tree a, which is not written. The disk is an ext4 of its own (`bin/initramfs-units`).

| what they stand on | units | entered | functions that ran |
|---|---|---|---|
| ext4: keys, seals, names without case | 9 | 9 | 50 of 77 |
| a cipher that only a module asks for | 3 | 3 | 26 of 44 |
| zstd's compressor, by zram at eleven settings | 14 | 12 | 117 of 390 |
| device mapper, a group's latency, the block layer's keys | 8 | 6 | 32 of 64 |
| file systems on iomap and unicode | 11 | 7 | 20 of 135 |
| tun, a bridge, IPsec in both families | 41 | 24 | 58 of 546 |
| | **86** | **61** | **303 of 1,256** |

What this boot prints is mostly judged, not only entered. These lines were computed apart from the kernel, or are published, and agree: AES in ECB, CBC and CMAC (NIST SP 800-38A and 38B), MD5 and its HMAC, the digest of the sealed file, the name of
the version 2 key. The compressed sizes are the kernel's own word; that the text comes back is checked at each.
Two things are set as Alpine does not set them, in the guest alone: `af_alg_restrict=0`, since the kernel refuses `ecb(aes-lib)` on its sockets otherwise (the refusal is in the transcript), and `disable_xfrm=0` on the loopback device.
The ext4 part runs as process 3000, asked for by number, because the kernel prints it. The 25 left want netfilter in a bridge, devlink's or a real card, TLS, NFS, SCSI, or a file system that the host has no tool to make.

## The last programs

`bin/boot-units`' boot `more` (`init/more.c`), on the disk of `modules`: `ref/alp/more.txt`, 292 of 299 lines byte for byte and 7 in classes. One thing a group, its answer known without the kernel:

| group | what is asked | what must come |
|---|---|---|
| a signed module | one signed with the build's key, the same with one byte changed, one not signed | taken without a mark; refused; taken and marked |
| a disk of ones | a piece made zero, a piece given back; ext4's map of its disk | 65,536 ones or none a piece; 67,108,864 bytes in all |
| texts | a mask, a list, a word with a number, a pattern | the same text read back; the wrong ones refused |
| a screen | e and an accent, a Chinese letter | U+00E9, U+4E2D in two cells |
| the book of processes | a child that ends with 5 | its record: 1280, its number, its parent, its name |
| Landlock | one thread asks for both | the other is refused as well |
| io_uring | what it knows; the bytes that wait in a socket | 65 and 38, the header's; 5 |
| perf and tracing | 7 calls at a trace point, 9 at a probe; a read of the disk; a driver let go and taken back | 7; 9; its size and place; as many given back as taken |
| a segment lost | a socket made deaf for one segment of eight | 8,000 bytes, none wrong, one sent again |
| bpf | verdicts on a message and on packets; a sum mended | passed and refused; the sum by hand, 0e2e |
| AF_XDP | a frame of one's own sent | its place back in the ring |
| keys | 2 to the power of our certificate's key; a certificate that nobody signed; 2 to the 2 from 32 bits | computed apart; refused; 4 |
| iommufd | places in an address space, copied, taken away | 12,288 bytes, twice |
| a narrow way | a router's word "too large: 1400" about our own datagram, then 1,372 and 1,373 bytes | the width told, 1400; the first goes, the second is refused |
| timers of our own processor time | two set far away, asked, taken back | 1,000 and 2,000 seconds left |
| SGDT, SIDT, SMSW | in user mode | the kernel's stand-ins, not its addresses |
| a sleep | something wakes the machine before it begins | the processes stopped and let go, -EBUSY |

Before it, 74 units of the list's `program` were entered by nothing. **35 ran; 36 moved to where they belong, each with its reason; 3 are left.** Five more ran that stood elsewhere: four of iommufd's, which I had put down as wanting an IOMMU, and `kernel/module_signature.c`.
`--controls` has a changed value for each group, and a lost line. The guest differs from Alpine's settings in what the parts write (`tcp_fastopen`, `sync_on_suspend`, the console's level during the sleep).

## A kernel with Rust in it

`bin/boot-batch alp-1` (`plan/LADDER.md`, "The widest boots"), 2026-12-26: Alpine's kernel with ten units of lib/ in Rust passes the four boots with the C kernel's lines, 373 of 380, 275 of 282, 326 of 333 and 292 of 299 byte
for byte and 7 in classes each, as the C kernel's own second boots. Of its 73 functions in Rust OpenRC's boot enters 36, any of the five 54; the last two groups above were written for three of them. The 19 left:

| | functions |
|---|---|
| nothing in the image calls it | 10: `lockref_put_or_lock`, `_find_first_andnot_bit`, `find_next_clump8`, `rb_replace_node_rcu`, `__hsiphash_unaligned`, `hsiphash_1u32` to `_4u32`, `siphash_4u64` |
| rustc put it into its one caller, which is entered | `__fprop_add_percpu` |
| it reports a fault of the kernel | `refcount_warn_saturate` |
| a module more, `pcrypt`, by its callers (not tried: the archive's modules would be built again) | `__find_nth_bit` |
| its callers ask for a second processor or node, a boot option (`isolcpus`), or a cpuset of the older kind; read, not tried | `__find_nth_and_bit`, `__find_nth_and_andnot_bit`, `_find_first_and_and_bit`, `_find_next_andnot_bit`, `find_random_bit` |
| a clock whose alarm has passed and was not yet served | `timerqueue_iterate_next` |

What no boot can enter is the harness's (`plan/KHARNESS.md`).

## What stays open

397 of 2,180 units (one of them ran in OpenRC's boot earlier this day and not at the last count; so the list has 396):

| | units | |
|---|---|---|
| hardware, a processor, a machine | 301 | 199, 29 and 73; 12 came from the 74, and iommufd's four left |
| a module | 37 | 25 of the group "Modules", 12 from the 74: tunnels, DCTCP, ecryptfs, sunrpc, act_ct, cls_basic, a graphics card's |
| no call found by the name alone | 27 | not read further |
| a fault of the kernel | 11 | a crash, a report of KFENCE's, a failure with a name |
| nothing calls it | 10 | six of the numbers' units want an RSA key with its secret, whose parser is off in Alpine's configuration |
| AppArmor's policy | 7 | |
| a program | 3 | `kernel/bpf/relo_core.c` and `io_uring/loop.c` want type information written by hand, `arch/x86/ia32/audit.c` a rule of audit: each costs more than it shows |

## Next, by units

1. What the modules leave (25 units, "Modules" above): a bridge with netfilter, netdevsim for devlink, TLS and its handshake, nft with a text search, xfs or zonefs on iomap.
2. A policy for AppArmor (7 units), and the 27 whose caller nobody has looked for.
