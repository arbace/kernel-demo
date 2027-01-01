# Two processors and four, on x86-64

What Alpine's kernel says and answers when several processors run it at once, C's and ours. On 2026-12-29 `alp-10`, whose 2,229 C units are all Rust, gave what C gives: three starts with two processors and three with four, each held against nine starts of C, no difference. Two faults planted in it were told. The record is `ref/smp`; `bin/demo check` judges it again (`bin/boot-smp --records`).

## What there was already

- `ref/q35`: thirteen machines with two processors, C's kernel (two starts each), `alp-6` and `alp-8`, 970 to 1,690 lines a start. `bin/demo check` judges them (`bin/boot-q35 --records`), line by line but without regard to order.
- `init/deep`, all ten sets, `alp-8` and `alp-9` with two processors, read by kind and not recorded (`plan/DEEP.md`). `init/net`, 47 parts (`plan/NET.md`). `init/devs`, 32 parts and `asleep` (`plan/DEVICES.md`).
- arm64: programs two to four with two processors, recorded (`ref/arm64`).

None of these was made to race, none holds an order, none ran with four.

## The judge

`bin/lib/judge_smp.py OURS C C..`; its head says the rules. In short: a line that all of C's starts have as often, ours has as often; within one stream (a processor, a device, a part of the kernel, process 1) what always stands before in C stands before in ours; between streams too, once the two are further apart than streams were seen to roam. All that may vary is learned from C's starts. The exceptions are the classes of `judge_q35.py`, written there with their reasons (times, places and sizes that go with the image).

Some lines have no place at all, by name and with the reason beside each in the judge; how often they come is still held:

- the clock's three (`Refined TSC`, the new clock, `Switched to`). A timer begun early in the boot says them. From `init_tsc_clocksource` to the line it took 1.040, 1.053 and 1.058 s in C and 1.018, 1.016 and 1.054 s in `alp-10`: the same distance, while process 1 began before the line in C and after it in `alp-10`;
- `tsc: Detected`, early or late by which way of measuring answered first; the keyboard's line, found by a thread of its own.

The lines of the watchdog that compares the machine's two emulated clocks are counted and not judged: they come or stay away in C's own starts.

How good it is, on C's nine starts each:

| | two processors | four |
|---|---|---|
| each of C's starts held against the other eight | 9 of 9 the same | 9 of 9 the same |
| a line left out, seen | 60 of 60 | 58 of 60 |
| a line twice | 60 of 60 | 58 of 60 |
| a digit changed | 46 of 47 | 44 of 45 |
| a letter changed | 60 of 60 | 60 of 60 |
| a line moved by 100 | 18 of 18 | 22 of 22 |
| a line moved by ten | 41 of 41 | 43 of 44 |
| a line moved by one place | 56 of 58 | 53 of 56 |

**What it doesn't see well: a line moved by one place.** With five and six starts of C it saw only about 7 of 10. It also depends on how many starts it learns from; two are far too few (the thirteen machines of `ref/q35` have two each, and `alp-8` gets 3 to 11 differences there, nearly all of order). `--controls`: 19 synthetic starts, all judged as they should be.

## The program

`init/smp`: 25 parts, a thread bound to each processor, all beginning at once. Each part has one right answer whatever the order; what each thread did is told by `cpu N: ..`. With one processor two threads share it.

| parts | what they race for |
|---|---|
| `locks` `lent` `crowd` `turns` `pipes` | futexes, plain and with an owner, requeued; semaphores with undo; pipes, eventfds, letters |
| `mapped` `protected_` `touched` | translations another processor still holds; one page first touched by all |
| `names` `ends` `swapped` `opened` `looked` | one winner for each name; the end of a file; lookups while directories, file numbers and processes change (RCU, sequence counts) |
| `numbers` `packets` `born` | counts kept for each processor and summed: blocks, files, datagrams; children |
| `fences` `restarted` | membarrier(2), rseq(2) |
| `signals` `timers` `roaming` | wake-ups, timers and moves between processors |
| `inside_` `inside_again` | a module (`inner/races.c`): the kernel's locks, RCU and SRCU, percpu references and counters, calls between processors, `stop_machine`, timers, queues, completions, what a driver is told of processors |
| `gone_` | each processor but the first taken away and given back five times under load, with a thread bound to it and a timer; then all of them |

## The other programs on two processors

| program | as it is | what must change |
|---|---|---|
| `init/q35` | yes, recorded | nothing |
| `init/net` | yes, 47 of 47 | Nothing. On `alp-10`: see below |
| `init/deep` | yes, ten sets | nothing in it. `peaks` and `hotplug` need more starts: C itself varies in the one, `alp-8` stood still once in the other and nobody knows why |
| `init/devs` | 32 parts and `asleep` | `firmware`: its tables described the idle states of the first processor alone. Now `aml.py` describes up to four processors, and `firm.c` changes the others' states before the first one's. Both kernels go through it on two processors: C and `alp-10`, two starts each and one with one processor, 1,239 and 1,232 lines of process 1's, alike but for addresses and the clock's lines |

## What such a boot proves, and what it doesn't

QEMU's emulation runs each processor in a thread of the host's (`thread=multi`), so two processors are in the kernel's code at the same instant. A lock that doesn't lock, an addition that isn't atomic, a missing wake-up, a call another processor never gets: these can show, and each part repeats them thousands of times. They needn't show: a race with a narrow window may pass every time.

What it doesn't show:

- **Weak orders.** Host and guest are both x86. The one thing an x86 processor does out of order is to let a load pass an earlier store; `fences` asks for that. A place where Rust has a weaker order than C and the compiler made the same instructions of it is invisible here, and on x86 harmless. The same unit on arm64 may be wrong; that takes reading, or an arm64 machine with several real processors.
- **What the compiler was free to do.** A plain access where C has `READ_ONCE` shows only if this build made something else of it.
- **Real speed.** The emulation is slower and its windows are other ones than a real processor's.

## What was seen

- **C, first round** (an earlier `init/smp`, not in the record). `2-c2` didn't come to process 1 and was stopped after 588 s; the more than forty starts of C's with two processors or four that followed did. `4-c5` stood in `pipes`: a fault of the program, whose reader waited for one writer's letter while the others kept the queue full. Cured.
- **Chance, in C itself:** the order in which the six empty SATA ports are told, the watchdog's lines, process numbers, whether the scheduler says `callbacks suppressed`.
- **How long it takes to process 1**, two processors, three starts each: C 2.26, 1.80, 2.22 s, `alp-10` 2.63, 2.42, 2.91 s, about 27 % more. The init calls take the same in sum (1.00 and 0.99 s). The rest is one place, freeing the init memory: 0.095 to 0.104 s in C, 0.594 to 0.659 s in `alp-10`. C fills each page inline, eight bytes at a time; ours calls `__memset`. **That costs under the emulation only.** Started on the host's own processors (`-accel kvm`, two starts each, two processors), the same place takes 3.6 and 4.7 ms in C and 5.4 and 3.3 ms in `alp-10`, and process 1 begins after 2.07 and 2.18 s in C, 2.30 and 1.84 s in `alp-10`.
- **Planted, in `alp-10`'s machine code**, judged from process 1's first line on, because a changed `vmlinux` is started by another entry than the image. The unchanged one, started the same way, is the same as C.

| fault | two processors | one processor |
|---|---|---|
| `arch/x86/mm/tlb.c`: the call that has the other processors give up their translations is left out | 23 differences: `protected_` saw 8,111 of 20,000 read-only pages change, `touched` lost 75,264 additions, two parts ended by a signal | no part tells it |
| `net/ipv4/proc.c`: the datagrams' sum over the processors ends after the first | `packets`: 5,000 counted, not 10,000 | no part tells it |

- **`init/net` on `alp-10`**, all 48 parts through in every start, no complaint of the kernel's. With one processor one start of ours and three of C's (one at another speed): apart from one number drawn at random, one log line of a bond stands at another place. With two processors three starts of ours and seven of C's, with five seeds (`init/net/tools/judge.py`, line by line, so its count holds chance too). Lines that no start of C's has: 0, 3 and 11 of 10,020; C's own starts, each held against the other six: 0, 1, 1, 2, 3, 3 and 10. The 3 and six of the 11 are a bridge's port states said once more. Two are a traffic action's number, 1 for 4, which C gives too with one processor at the other speed. Two are a traffic action's age, set up 3 hundredths of a second before and not 2 (the sum printed is the one of just those four times). The last was `asked about one unknown: 28 68` for 80: the socket of a program that routes groups also hears the reports of who is in which group (MLD, kind 143, 8 bytes and 20 for each group), which timers send when they like. With such a report provoked just before the question, C's kernel gives the same kind of line, 88 and 128 bytes in two starts (not 68: the number of groups differs). `init/net` passes these reports over since; with the report provoked, C and `alp-10` then both answer `28 80` and `53 -11`. These transcripts aren't in the record.
