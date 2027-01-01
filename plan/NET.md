# The network inside one guest: Alpine's x86-64 kernel

**State, 2026-12-28: a program of 47 parts (`init/net`) says on `alp-8` what it says on C's kernel, line for line, with one processor; with two, only the order and number of log lines differ, in one place where C's own starts differ too.** It uses
no card and nothing outside the guest: lo, veth, netkit, tunnels, and pairs of netdevsim devices with a wire between them.

## The parts

| part | what it does |
|---|---|
| the first 33 and `noticed` | the program of the arm64 guest, carried over: links, routes, TCP's options and states, UDP, raw, unix, MPTCP, netlink, multicast, xdp |
| `loaded` | C's modules, debugfs, tracefs |
| `old32` | sockets by the 32-bit calls, the old `socketcall` among them |
| `simulated`, `driver` | devlink, ethtool, shapers, busy polling over netdevsim |
| `classes` | traffic control: queueing, filters, actions |
| `secured` | IPsec: ESP, AH, IPComp, tunnels, the key socket |
| `tables` | nftables: refusals, logs, queues to a program, limits, connections |
| `stacked` | bridge, VLAN, bond, VRF, fifteen kinds of device over a pair, frames as they are |
| `traced` | the 111 trace points of the net, each in a buffer, by perf and by a program |
| `helped`, `typed` | bpf: the net's helpers by kind of program, walks over sockets, a congestion control, links |
| `asked` | every file of /proc/net and /proc/sys/net, sockets ended from outside, TLS, redirects, multicast routes |
| `others` | netconsole, team, MACsec, resilient next hops, IOAM |

## How it is compared

`init/net/tools/judge.py`: a line of ours counts when it differs from C's start and C's other starts agree with each other there. With one processor QEMU counts instructions, and two starts of C at one rate are equal byte for byte; a third
start of C at half the rate shows which lines follow the clock. The program prints no time, address or drawn port.

The modules are C's in both kernels, as in `plan/Q35.md` (`init/net/tools/mods.list`, 116 with what they need). One is not in Alpine's configuration: `netdevsim`, built from the same source with that one option added.

## What was entered

| | before | with this program |
|---|---|---|
| Rust functions of alp-8 entered, of 49,677 | 21,822 | 23,610 |
| those of `net/` and netkit, of 7,670 | 4,145 | 5,620 |
| units of `net/` and netkit, of 293 | 268 | 278 |

The 1,788 are in `results/k4/alp-8.net.tsv`. About 2,050 of `net/` are left. What can be said of them by name: 173 need a card, a driver's own support or a TLS daemon (segmentation helpers, device memory, line cards, cable tests, handshakes); 145
are trace points nothing here sets off; 102 are stubs only `CONFIG_FPROBE` calls; 106 undo a registration; 143 are copies and wrappers; 212 are bpf's and xdp's, 20 set up a card at boot. The other 1,163 are the next program's list, `net/core/dev`,
`skbuff`, `sock` and `net/socket` first.

## What the transcript notices

24 places drawn by a seed from the 1,464 functions of `net/` that only this program enters, among instructions the start did reach; two of three a condition turned round, the third a number raised by one. **15 were noticed, 8 of them because the kernel
stopped or complained.** The unpatched control differed in four lines that follow the clock. The nine that weren't: a sum of counters printed as a total only, a policer's removal, a field ethtool leaves out, a nesting mark, the end of a walk over
netlink's sockets, one trace program's argument, a rate's shift, a count of actions, a batch of a walk over TCP's sockets. (`results/k4/alp-8.net-faults.tsv`)

**Written afterwards, so not part of the 15 of 24:** a 48th part, `shown_`, has a line for each of the five whose effect a program can see (the policer's removal, ethtool's field, the nesting mark, the walk's end, the rate), and with each fault planted again its
line changes, the control's doesn't. The other four stay unseen: a queue's counts are all in queue 0 of the simulated device; the trace program's argument is copied one byte too far into a place that is then read as four; a packet edit counted as one action makes a
table too small for a device's offload, which no answer tells; the walk's batch differs only where two processors take one socket at one instant.

## Not covered

- Two of the parts' answers are refusals because the configuration lacks the feature: SRv6 and RPL segments, and `fentry` programs on the kernel's test functions, which C's kernel refuses here too.
- With two processors there is one start of `alp-8` and two of C's; for `alp-10`, whose starts with one and two processors are of 2026-12-29, see `plan/SMP.md`.
