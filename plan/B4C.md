# B4c: sockets without a card

The third piece of the road to Alpine's userspace (`plan/B4.md`): B4's kernel with the net's core, unix, netlink and packet sockets, IPv4, IPv6 and MPTCP,
and no card. It lets OpenRC's `networking`, `syslog` and `klogd` start. C only. Every choice below is a recommendation, **not ruled**.

## Built

- **The kernel** (`plan/b4c.config`, `bin/ref-b4c`): 735 options on, 1,003 C units (B4's 771 and 232 more, 279 k lines; 258 were foretold), a bzImage of 3,937,280 bytes.
- **The program** (`init/init4c.c`, `bin/initramfs-b4c`): `lo` by ioctl and by netlink, addresses, routes, rules, generic netlink; unix sockets with their peer's
  identity, a descriptor sent, out-of-band data; UDP with fragments, groups and IPv6; ICMP echoes; TCP over IPv4 and IPv6, MPTCP, cookies; packet
  sockets with a filter; message queues; a net of a process's own; another user's refusals; the settings. A port that the kernel chose is never printed.
- **The record**: three boots of 189 lines, 183 byte for byte, 6 in classes.
- **Alpine** (`bin/boot-alpine b4c`): the image of B4b with ifupdown-ng, syslog, klogd, `lo` in /etc/network/interfaces. 21 of 21 checks: every service starts, `lo` has both
  addresses, ping answers in IPv4 and IPv6, a line goes over TCP by nc, syslogd's file holds logger's line and the kernel's, the disk is clean at the end.

## The controls (`bin/judge-boot --controls b4c`)

The further boots and tree b must pass, b's images must equal a's; these must fail at their lines: `AF_UNIX_OOB` off (crossed); an unreachable route that says the net is, not the host
(mutant, `net/ipv4/fib_semantics.c`); a byte lost of a stream, an echo unanswered, a byte of /proc/net, another archive, the end missing. 12 of 12 come out as they must.

## The choices

- **B4c-D1** PACKET is built in; Alpine has it as a module. It is the only option that differs from Alpine's.
- **B4c-D2** what Alpine has as modules stays off (INET_DIAG, IPV6_SIT, three congestion controls), and so do Ethernet, wireless and the clocks of cards.
- **B4c-D3** PAGE_POOL_STATS can't be taken: it needs a driver that uses the page pool. It comes with the network card.
- **B4c-D4** Alpine's boot is checked by its lines, not recorded by its bytes, as in B4b.

## Found on the way

- A packet copied from `lo` and sent back by a packet socket doesn't arrive: its checksum was never made, and the kernel drops what comes from outside with an address of its
  own. The program asks both ways: refused, then allowed by two settings.
- klogd wants an account of its own, which its package's script makes; the image makes it now.
- `sysctl` names one key that the kernel lacks, BPF's (B4: 13).
