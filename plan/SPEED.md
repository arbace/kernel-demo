# What makes the empty system call slower in Rust, and two texts that would help

`bin/boot-speed` found `getppid` in a loop 16 % slower in `alp-10`, whose 2,229 units are Rust without any hardening, than in the C kernel (`plan/HARDENING.md`, "How fast"). The entry's assembler is the same in both, so the path was
counted (2026-12-29). Neither text below is built: both would come from c2r, the second would change the text of nearly every unit, and no result is wrong without them. So they are proposals, for a round of optimization after the essential features (the user, 2026-12-29).

## Counted

One processor under QEMU's emulator, an instruction at a time, `getppid` in a loop; the commonest path from the entry to the exit (319 of 338 calls in C, 368 of 388 in `alp-10`):

| on the path | C | `alp-10` |
|---|---|---|
| instructions in the kernel | 380 | 440 |
| loads | 82 | 115 |
| stores | 63 | 83 |
| calls | 21 | 25 |
| returns | 10 | 12 |
| branches | 61 | 48 |
| of the instructions, `do_syscall_64` with its helpers | 92 | 139 |

## Measured

A call by `boot-speed` (the shortest round of each start, in ns; the host is an AMD Zen 3, whose mitigation *Safe RET* makes each return a call and a mispredicted return):

| kernels started with | C | `alp-10` | slower by |
|---|---|---|---|
| nothing more (3 starts each) | 160 to 161 | 184, 186, 201 | 23 to 41 |
| `spec_rstack_overflow=off` (2 starts each) | 65, 65 | 72, 81 | 7 to 17 |

The returns' part shows in the second row: without the mitigation the difference is smaller by some 16 to 24 ns. These are few starts on a busy host (load about 40); the ratio itself is no smaller there (1.10 and 1.26 beside 1.16), for C is faster too.

**Tried:** `alp-10t` is `alp-10` with both texts below put by hand into one unit, `arch/x86/entry/syscall_64`. It passes the judge. Three starts each, in ns:

| | C | `alp-10` | `alp-10t` |
|---|---|---|---|
| the shortest rounds | 161, 161, 166 | 183, 186, 231 | 172, 176, 177 |
| the middle one beside C's | 1.00 | 1.15 | 1.09 |

So the two texts, in one unit only, take away about 10 of 25 ns. 64 bytes read of a file went from 1.05 to 1.03, a file opened and closed from 1.09 to 1.07; what the other loads show is within their own spread.

## First cause: two more returns

`do_syscall_64` moves its stack by a random offset, an `alloca` in C, in the function's own frame. Rust has none, so c2r prints what follows it as a function of its own, called on the moved stack: `do_syscall_64` calls `c2r_down10_do_syscall_64`,
and that calls `c2r_on10_do_syscall_64`. That makes two calls and two returns more; the variables that the rest needs go by their addresses in an array, and the result by memory.

A small program put a return of that shape at 17 ticks of the 2.445 GHz clock against 5 for a plain one, so two are 34 ticks, 14 ns: about half of what `alp-10` is slower. The runs without the mitigation, above, agree.

**The text that would help, (a):** where everything behind the `alloca` is the rest of the function, its variables go by value and its result comes back by value:

```rust
// an invented function F of two arguments and one variable more that its rest needs, `seen`
unsafe extern "C" fn c2r_on1_F(room: *mut u8, count: u32, seen: u64) -> u64 { ... }
// c2r_down1_F(n, count, seen) -> u64: the same lines of assembly; the arguments behind the first pass through
unsafe { c2r_down1_F(n, count, seen) }          // the last expression of F
```

LLVM makes the last call a jump, so one of the two returns goes, and no variable goes through memory. The other stays: nothing is known here that saves it in Rust, for an assembly statement may not leave the stack moved behind it.

## Second cause: `current` read again each time

C declares the processor's word that holds `current` constant (`const_current_task`), so gcc reads it once in a function and keeps it in a register. c2r's `gs_load64` is an assembly statement with `pure, readonly` that takes the
address in a register: LLVM may reuse it only until the next store or call. In the text of `syscall_64` that is 17 loads where one would do; `__rcu_read_unlock`, on this path twice, takes 34 instructions for the two against 17.

**The text that would help, (b):** for a word that C declares constant, and only for such a one:

```rust
// my_word: an invented word of a processor that is constant to the function
asm!("mov {v}, qword ptr gs:[rip + {w}]", v = out(reg) v, w = sym my_word, options(pure, nomem, nostack, preserves_flags))
```

**Why that would be right, and what isn't true of it.** `current` is the same throughout a thread's run of a function, on whichever processor it goes on, and C says the same to gcc by `const`. But `nomem` tells the compiler that the statement
reads no memory, and it does read it: `nomem` says a little more than is true. It is harmless only as long as no function sees the word change. The switch from one thread to the next changes it, on x86-64 at one place,
in `__switch_to`, and through the word's other name, `current_task`, of which `const_current_task` is an alias that the linker makes. So that function, and what goes into it, would have to be read before c2r prints this; the C makes the
same bargain with gcc by `const`.

## What they would save

Compiled by hand from `syscall_64`'s text changed so: `do_syscall_64`'s rest has 371 instructions as c2r prints it, 355 with (a), 312 with both; its loads of `current` go from 17 to 1. The text measured isn't shown: it is a translation
of the kernel's. Any function shows both that takes room on the stack of a size known only when it runs, reads a word declared constant before and after a call, and gives back a value.

What is left of the difference wasn't split further.
