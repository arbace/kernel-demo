# The stack

**State, 2026-12-27: in the minimal kernel our functions take 17 % more stack than gcc's in sum, in Alpine's configuration the same, as far as it was counted: 109 units, those in Rust by then. The worst case, `do_sys_poll`, takes 2,224 bytes
where gcc's takes 1,000. That is more than the 2,048 at which the kernel's own build warns.** The cause is known; the cure has been tried on that unit, compiled and not booted.

A kernel stack on x86-64 has 16 KiB, and nothing makes it larger while the kernel runs. A function that takes too much shows in no test that does not reach it at the bottom of a deep chain of calls.
So the size is read from the machine code of every function, whether a boot enters it or not.

## Functions

| what is compared | functions in both | sum, C | sum, ours | middle function, C and ours | took more, the same, less | over 1,024 bytes, C and ours | over 2,048, C and ours | largest, C and ours |
|---|---|---|---|---|---|---|---|---|
| minimal kernel (`k0`) | 9,264 | 201,088 | 235,660 | 8, 8 | 1,860, 6,671, 733 | 0, 2 | 0, 1 | 1,000, **2,224** |
| the same, inlining made equal | 9,264 | 242,288 | 271,100 | 8, 8 | 1,875, 5,768, 1,621 | 0, 2 | 0, 1 | 1,008, **2,224** |
| Alpine's configuration (`alp`) | 3,680 | 53,840 | 53,584 | 0, 0 | 348, 2,975, 357 | 0, 0 | 0, 0 | 576, 648 |
| the same, inlining made equal | 3,680 | 63,760 | 66,296 | 0, 0 | 482, 2,821, 377 | 0, 0 | 0, 0 | 1,016, 720 |

"Inlining made equal": a function put into its caller by one compiler only is counted with its caller in both. The sums are in `results/stack/sums.tsv`; the functions with 512 bytes or more, or with a
difference of 64 or more, in `results/stack/functions.tsv`. `bin/lib/stack.py` compares two objects. In `k0` rustc optimises for size, in `alp` for speed.

## The worst, and why

| function of `k0` | C | ours |
|---|---|---|
| `do_sys_poll` | 1,000 | 2,224 |
| `do_select` | 872 | 1,416 |

Both clear a table on the stack. In C that is an initialiser with one member named. In our Rust it is the whole value written out, with an array of null pointers or of structures in it. When rustc
optimises for size it builds that value beside the variable and copies it, so the stack holds it twice. Most of the other large differences have the same cause. If the value is marked as a constant
(`const { .. }`), rustc needs no second copy: `do_sys_poll` then takes 1,072 bytes, in an object compiled and not booted, of which no record is here. The kernels recorded here do not have that change.

## What this does not say

- The stack that a chain of calls takes together is not recorded here. A call through a pointer hides from this method what comes after it.
- Eighteen units of `k0` had no Rust object when this was measured and are not in the table.
- The method was compared with the kernel's own table of stack frames on part of Alpine's C kernel: of 8,488 functions 7,866 were the same, 197 were not, mostly by 8 bytes, and for 315 that table does not
  tell the size. No record of that comparison is in this repository.
