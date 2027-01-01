# Devices that are not there: drivers/, arch/x86 and crypto/ of Alpine's x86-64 kernel

**State, 2026-12-28: a program of 43 parts (`init/devs`) with a module of its own says on `alp-9` (all 2,229 C units in Rust) and on `alp-8` what it says on C's kernel, but for the places named below. No wrong behaviour of the Rust was found in it.** QEMU has few of the devices whose code is
in the kernel, so the module makes them: it registers invented devices with the kernel's subsystems, and the program looks at them from outside (/sys, /dev, /proc, ioctl) and has the module call the interfaces drivers call.

The module is C, compiled against C's kernel and loaded into both. What it shows is the subsystem's code, never a real driver's.

## The parts

| part | what it does |
|---|---|
| `registers`, `memories`, `clocks` | regmap over a memory of ours, nvmem cells, clocks and timers of ours |
| `wires`, `wire`, `terminal`, `serials`, `letters` | terminals and their line disciplines, serial cards, consoles |
| `batteries`, `warmth`, `speeds`, `dogs` | power supplies, thermal zones, frequencies, watchdogs |
| `asking`, `everything`, `cards`, `bridges` | device properties, every file of /sys, a PCI bus of ours with cards for the quirks, bridges |
| `sums`, `ciphers`, `slow`, `secret` | the crypto API from within and by AF_ALG, C's modules of more ciphers, RSA |
| `pressed`, `keyboard` | input devices, evdev, the keyboard's tables |
| `disks`, `drives` | a SCSI host whose disks misbehave in nineteen ways; an ATA host with a disk, a zoned disk and a port multiplier |
| `arrays`, `plates` | md over those disks; persistent memory with labels, namespaces and a block table (kernel word `memmap=64M$0x20000000`) |
| `guard` | an IOMMU of ours: groups, tables, DMA, and /dev/iommu with faults, dirty pages, nesting and access from within |
| `firmware` | ACPI's own devices from tables of ours (`aml.py`): the embedded controller, power resources, fans, batteries, performance tables, the error records' store |
| `deeper`, `walls` | what drivers ask with no device at hand: frames for a screen, fences, shared buffers, queues, sleep, pages, registers |
| `within` | KVM (C's modules) runs a few bytes of a program of ours in a machine within the machine |
| `shapes` | the ciphers' templates over algorithms of ours, one that answers at once and one that answers later |
| `asleep` | the machine goes to sleep sixteen times, or is refused, by idling and by S3, woken by its clock card; devices of ours write down each call, one refuses at each stage in turn |
| `ported`, `widths` | the kernel's own port driver on ports of ours: one played register by register whose wire comes back, others with registers in memory, one, two and four bytes wide |
| `sysrq`, `crash`, `again` | SysRq's letters; one ends the machine, one starts it again, also under eight `reboot=` words |
| `hands`, `plugged`, `grown`, `fatal` | what only a hand on the machine can cause: NMI, machine checks, the power button, keys; cards, a processor and memory plugged in and out; a report that ends the machine. `hands.py` is the hand: it gives QEMU's monitor one command when the guest asks |

`words.tsv` holds 41 starts by the kernel words that `arch/x86` and `drivers/` read, with the machine for each.

## How it is compared

Lines are taken as multisets against two starts of C (which agree with each other line for line where time is counted). A line that differs only in numbers is told as such, with both numbers; only what is left counts as missing. Set apart by name and counted: calibration, memory sums, tags,
backtraces.

| starts | lines | C | `alp-8` | `alp-9` |
|---|---|---|---|---|
| 33 parts, one processor | 15,141 | 2 starts | the same | the same |
| 36 parts, one processor, the program as it is now | 15,486 | 1 start | not run | the same |
| 32 parts (no `firmware`), two processors | 13,786 to 13,793 | 2 | not run | the same but for `disks`; see below |
| `asleep` | 1,301 | 2, and 3 more clock rates | the same | the same, also at 2 more rates |
| `hands` on two processor models, `plugged` by both ways, `grown`, `fatal` | 454 to 497, `fatal` 385 | 2 each | the same | the same |
| `asleep` on five more machines (two processors, IOMMU and root port, the old PC, an Intel, ACPI's words) | 1,235 to 1,440 | 1 each, with two processors 5 | the same | the same |
| `ported`, `widths`, `sysrq`; `crash`; `again` | 911; 421 to 435; 382 | 2 each | the same but for the backtrace of `crash` | the same but for it |
| 41 rows of kernel words | 265 to 1,166 | 2 each | the same | the same |
| the network program (`plan/NET.md`), one and two processors | 10,330 | as there | as there | 47 of 47 parts |

What differs, each time explained: input devices' numbers and the order disks attach in, both given by side-by-side work; the numbers of ATA tags; event counts of md's bitmap (C's starts give six pairs of them); counts that follow the clock (flow-control characters 5 or 6 on C, 3 or 5 on ours; the calls a refused night
still makes to two devices suspended by side threads, 12, 14 or 16 on C by speed and processor model, 12 or 16 on ours; bytes a port had sent before it was told to throw the rest away; a letter still on the wire when a line's rules change, read at one clock speed and not at another, on C too; md's rebuilding, done or interrupted). In `disks` with two processors `alp-9` once gave other answers: `sda` was another disk in that start. The module now attaches its disks one after another, and `alp-9` and C agree there.

**Planted faults** (`results/k4/alp-8.devs-faults.tsv`). Twenty places drawn by a number (28) among 3,395 functions only this program enters, each in an instruction the control start had translated; two of three a condition turned round, the third a number raised by one; one start of the 33 parts each on a copy of `alp-8`. **14 of 20 were noticed**: one because the machine didn't start, the others in the program's answers, by a part that didn't end or by the kernel's own complaint.
Lines were then added for two of the others and show them (they don't count into the 14): a byte written past an audio frame, a configuration read that doesn't wait while the card is locked. Four stay unseen: `dev_pm_qos_hide_latency_tolerance` (the wrong name of a request that is then dropped all the same), `devm_dma_request_chan`
(only for a channel found by name, which no part has), `ata_link_abort` (one tag more looked at than there are), `tty_port_register_device` (a check of a pointer that is never empty).

## What was entered

**4,082 functions no start, program or machine had entered** when they were (`results/k4/alp-8.devs.tsv`, by addresses on `alp-8`). By directory, all lists together; "no such machine" and the two after it are told by name:

| directory | functions | ran | no such machine here | wrappers, trace points | undoing | open |
|---|---|---|---|---|---|---|
| `arch/x86/kernel` | 2382 | 1471 | 107 | 166 | 9 | 629 |
| `arch/x86/events` | 1007 | 100 | 473 | 2 | 4 | 428 |
| `drivers/acpi` | 1692 | 1363 | 0 | 4 | 16 | 309 |
| `drivers/pci` | 1240 | 927 | 18 | 24 | 3 | 268 |
| `drivers/tty` | 1022 | 770 | 17 | 9 | 24 | 202 |
| `drivers/iommu` | 803 | 508 | 58 | 61 | 4 | 172 |
| `drivers/ata` | 677 | 382 | 0 | 141 | 5 | 149 |
| `drivers/base` | 1309 | 1075 | 0 | 90 | 7 | 137 |
| `drivers/firmware` | 223 | 123 | 0 | 4 | 3 | 93 |
| `arch/x86/mm` | 411 | 292 | 19 | 10 | 0 | 90 |
| `arch/x86/pci` | 224 | 131 | 18 | 0 | 0 | 75 |
| `drivers/scsi` | 430 | 321 | 0 | 32 | 6 | 71 |
| `crypto` | 684 | 592 | 0 | 3 | 21 | 68 |
| `drivers/dax` | 89 | 16 | 0 | 3 | 7 | 63 |
| `drivers/virtio` | 247 | 176 | 0 | 1 | 7 | 63 |
| `drivers/nvdimm` | 333 | 256 | 0 | 8 | 6 | 63 |
| `drivers/md` | 325 | 265 | 0 | 2 | 4 | 54 |
| `drivers/pnp` | 125 | 78 | 0 | 2 | 2 | 43 |
| `drivers/input` | 293 | 230 | 15 | 0 | 9 | 39 |
| `arch/x86/lib` | 118 | 71 | 0 | 13 | 0 | 34 |
| `arch/x86/platform` | 75 | 43 | 0 | 2 | 0 | 30 |
| 35 more | 3973 | 1228 | 2260 | 168 | 35 | 282 |
| **all** | 17682 | 10418 | 2985 | 745 | 172 | 3362 |

**`alp-10`, 2026-12-29** (no function of a C unit in C; sha256 of its bzImage 839535578704…): 35 parts with one processor (15,613 lines, C twice 15,618) and 34 with two (14,264, C 14,259), all through, no complaint; what differs is of the kinds above. `asleep`, `sysrq`, `crash` and `again` with one processor say what C says but for the backtraces and one line of `asleep`: a side thread suspends the first device before the program empties its book on `alp-10`, after it on C, so C tells of one suspend more (read in `inner/nights.c`). The other machines and the kernel words of their own did not run on it.
One line of `arrays` with two processors, md's word on its superblock, comes in some starts and not in others: in 9 of 20 of C, in 4 of 20 of `alp-10`.

## Not covered

- Devices QEMU hasn't: performance counters, the Hyper-V, Xen and KVM guest sides, the quirks of real cards.
- Two processors: the 32 parts as a whole on `alp-8`. (`firmware` has run on two since 2026-12-29, on `alp-10`: every processor has its idle states now, `plan/SMP.md`.)
- The machine is always QEMU's own processor (TCG), never the host's KVM.
