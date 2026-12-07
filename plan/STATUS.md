# The demo's status, K0-K8 (2026-12-07, 21:05 UTC)

The quest (the user, 2026-12-07): the minimal Linux 7.3.8 kernel read into forms by Arbace and translated to Rust, booting in
KVM exactly as the C does. Decisions KDS1-KDS15: `plan/DECISIONS.md`. Every number below is `bin/demo check`'s own output
over the committed records, not copied from a plan.

| milestone | what it is | judge | judged result | missing |
|---|---|---|---|---|
| K0 | the subject and the reference | `bin/judge-boot`, `bin/judge-boot --controls`, `--records` | the reference: 129 lines, `ref/boot-k0.txt`; its second boot and the build at another path (tree b) **122 of 129 lines byte for byte, 7 in classes, each checked against its source, 0 problems**; tree b's vmlinux and bzImage **equal to tree a's** (and to the survey's, built at a third path); **5 of 5 records** agree with the pins; controls: tampered, masked size, masked clock and masked address **fail as they must** | the crossed and mutant controls' builds: configured in the store (`work/k0/crossed`, `work/k0/mutant`), held off the big lock for today's essential gate at the main session's request; then `bin/ref-k0 --tree crossed build boot record`, the same for `mutant`, and `bin/judge-boot --controls` (10 of 10) |
| K1 | Arbace reads all 539 TUs; the kernel built from its printed C boots the same | `bin/run-k1` (to come) | not started here; Arbace's repr/c side in progress (another agent) | `plan/K1.md` |
| K2-K8 | c2r, the ladder, goto and asm, the whole kernel, the assembler, Arbace's tools, safety | | not started | the survey's §8 |

## K0's classes in the reference

Of the 129 lines, 7 are classed: `:run-variance` 1 (the kvm-clock sched offset), `:layout-address` 1 (the eoi address),
`:layout-size` 5 (`Memory:`, the three `Freeing unused kernel image` lines, `Write protecting`). The `:host` class's lines
(tsc, BogoMIPS, clocksources, CPU, TLB, PMU, xstate, mitigations) compare byte for byte here: every record names the same
host. Over three boots (two of tree a, one of tree b) only the sched offset varied.

## Open

- KDS2: kernel.org's signature by a pinned keyring (not done; the SHA-256 alone until approved).
- KDS3: Arbace's doc/ALPINE.md gains flex, bison and elfutils-dev in the main session's later merge.
- `github.com/arbace/kernel-demo`: the user's decision (KDS1); nothing pushed there.
