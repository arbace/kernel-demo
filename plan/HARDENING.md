# Hardening in the Rust units (R7)

Written 2026-12-28. Hardening was put behind the booting of all units (decided on 2026-12-26). They boot now, so this says how each option of Alpine's C comes into the Rust.
**What was run:** small texts of our own through the pinned rustc 1.99.1 (LLVM 23.1.3) and gcc 15.2.0, and counts over objects that were there: the 2,229 of gcc's in `alp` and the newest
of rustc's for the same units. **Since then (2026-12-29, below) a smashed stack was tried in a guest, where the kernel stops by name on a function of ours, and `alp-9` was linked and booted with ten hardened units.** All 2,229 units
are hardened in `alp-11h`, below, and in `alp-12h` (`plan/ALP.md`). What waits is marked *owed*.

## The three gaps

| option | in the C | in the Rust until now | a way | needs `RUSTC_BOOTSTRAP=1` |
|---|---|---|---|---|
| registers cleared at a return, `-fzero-call-used-regs=used-gpr` | x86-64: 57,832 returns read, 56,191 leave nothing; most of the rest is assembler text | none | holds on small texts, both machines | no |
| stack guard, `-fstack-protector-strong` | x86-64: 9,804 functions of `alp` by this count (`ALP.md` says 9,847); arm64: 9,271 (the arm64 host's count) | none | holds on small texts, both machines, with a step behind rustc | x86-64 yes, arm64 no |
| signed return addresses, `-mbranch-protection=pac-ret` | arm64: 39,156 places | 320 | holds on small texts | no by the file below, yes by `-Zbranch-protection` |

BTI isn't a gap: the arm64 C isn't built with it (KA-D4 in Arbace).

## One file of attributes

rustc has no option for the registers. But the LLVM in it has a pass that forces attributes on functions, and `-Cllvm-args=-forceattrs-csv-path=FILE` gives it a file, a line `FUNCTION,ATTRIBUTE` or
`FUNCTION,NAME=VALUE`. (`-force-attribute=`, which the units have already, takes no attribute with a value.) So each unit is compiled in two steps (`bin/lib/harden.py`):

1. The functions listed: rustc's IR before any pass, `-Cno-prepopulate-passes --emit llvm-ir`. Generic ones of core that end up in the unit are among them.
2. The object, each function told `zero-call-used-regs=used-gpr`, `sspstrong` where the C has a guard, and on arm64 `sign-return-address=non-leaf`, `sign-return-address-key=a_key`.

On arm64 the code is the same, instruction for instruction, as by `-Zstack-protector=strong -Zbranch-protection=pac-ret`; and since no option of rustc's is touched, core needn't be built again there.
**LLVM says nothing when the file is missing or an attribute is misspelt**, and names only a function that isn't there, with status 0. So nothing is believed but the object.

## Registers cleared at a return

*What gcc does*, read off its objects: before each return it clears each call-used general register that the function's text names, an assembly statement's included, but the result's. A call in the last
place is no return: there it clears nothing. On arm64 it clears x16 and x17 too in each function that calls (KERNEL-NATIVE-SURVEY in Arbace).

*What LLVM does* is the same rule but in three places:

| class | what | cure |
|---|---|---|
| `asm` | a register that only an assembly statement names isn't cleared | such functions are compiled again with `all-gpr`: they clear all they may, up to nine registers |
| `tail` | what a function hands on in a call in the last place it clears at **none** of its returns, the other ways out too | such a return goes by a shared piece of code that clears what is left, x86-64 (below) |
| arm64's x16, x17 | not cleared where the function calls (gcc: always) | none: they stay (the user, 2026-12-29) |

*The class `tail`, counted* over the 2,229 pairs of objects that exist (ours without the hardening, by name beside gcc's; 2026-12-28). It is a gap against what gcc really does, not only a bound:

| functions | |
|---|---|
| 53,407 | of ours |
| 6,711 | have an ordinary return and a call in the last place (an earlier count by jumps alone said 6,528) |
| 6,132 | of these have gcc's of the same name beside them; 5,944 of those return there too, 5,412 with both kinds of end, as ours |
| 5,870 | where gcc clears, at such a return, an argument register that ours names and may hand on: **the gap at most** |
| 4,041 | where the function called reads that register before it writes it, so it surely is handed on: **the gap at least**; 4,434 returns, 7,787 registers |

Between the two stand calls through pointers and into C, whose arguments an object doesn't tell. What stays behind in such a register is an argument or what was made of it, not another function's secret; but gcc has 0 there.

*Cost:* 340 KB of code, counted: what today's 51,138 returns in Rust would have to clear, two or three bytes a register, before the `asm` functions' second compile. gcc's own is 515 KB. The code of the image is 28.9 MB.

## The stack guard

*What gcc does:* a word from `%gs:__ref_stack_chk_guard(%rip)` (x86-64) or `[sp_el0, #2112]` (arm64) above the frame's arrays, compared before each return, `__stack_chk_fail` when it differs.
Which functions: an array in the frame, a local whose address goes out, a structure from a call. *Over ten units: below.* In ten small functions made for this question LLVM and gcc chose the same ones but for one, which never returns: gcc stores the word there, and nothing ever compares it. *Owed:* the same over all units.

*What LLVM can't be told:* it takes the guard's place from strings of the module; rustc's `-Zllvm_module_flag` hands on numbers alone.

- **arm64.** LLVM reads the plain name `__stack_chk_guard`, by `adrp` and `ldr` on one register, and the kernel has no such object: left alone it doesn't link. Arbace's `objcopy --stack-guard=sp_el0+OFFSET` makes
  them `mrs xN, sp_el0` and `ldr xM, [xN, #OFFSET]`, the same length. The two halves may stand apart, so all between them is read, and a branch into the middle too.
- **x86-64.** For `x86_64-unknown-none` the read is `movq __stack_chk_guard(%rip)`, 7 bytes, and gcc's is 8: no room. Under a target whose LLVM name is `x86_64-unknown-linux-gnu` it is `movq %gs:N, %reg`, 9 bytes, and N is a
  module flag that is a number (`stack-protector-guard-offset`). So `rust/x86_64-kernel.json` is rustc's own `x86_64-unknown-none` but for that name, N is a number nobody else has, and
  `objcopy --stack-guard=%gs:N=__ref_stack_chk_guard` writes gcc's instruction, its relocation and one `nop`. (Kept absolute, each read would be one more entry for the kernel to move at a random start.)
  What the name changes besides: LLVM then knows more functions of a C library (a `memcmp` asked only for equality becomes `bcmp`), but not in a crate with `#![no_builtins]`, which each of c2r's prints since 27 December has. Core
  has to be built once more for the target. Ten units give the same code under both names (below).
- **Refused by name**, never guessed (`arbace.asm.guard`, 32 rows and 12 mutants in `guard-check`): another instruction with that number, the number in data, a function that reads the guard and
  never fails or the other way round, a guard at LLVM's own place.

*Who has none, as in C:* a unit whose command ends in `-fno-stack-protector` (16 in `alp`: the start-up code, the entry, Xen's), and `start_kernel`, which sets the word itself (`plan/guard-none.tsv`). c2r doesn't hand on `__no_stack_protector`;
a new kernel's list is a grep of its sources.
*What stays weaker than gcc's:* gcc clears the register that held the word right after it is stored; LLVM leaves it until the code needs the register, or until the return.
*Cost:* about 35 bytes a function with one return: 0.35 MB for as many functions as gcc's, reckoned from the small texts.
*Tried:* a program of ours over rustc's object, `%gs` at 0: 64 bytes into an array of 64 return, 65 stop; a word changed while the function runs stops it; the kernel's own objtool takes the object with the image's options.

## Signed return addresses (arm64)

Every function that saves its return address signs it and checks it before the return, as gcc's: `paciasp`, `autiasp`. With `-Cforce-frame-pointers=y` rustc gives a frame to leaf functions too, and those are signed;
gcc leaves them without. With `frame-pointer=non-leaf` in the file of attributes ours has none there either ("arm64, prepared").

## arm64, prepared (2026-12-29)

Ten units of the arm64 kernel, hardened by `bin/lib/harden_arm.py` with the pinned rustc and judged against gcc's objects of the arm64 host. The whole kernel followed the same day, below (`m2h`).

| unit | of what kind | guarded, gcc's and ours | functions that sign, gcc's and ours | registers left, without and with | signs in gcc's alone, in ours alone | code |
|---|---|---|---|---|---|---|
| `fs-open` | arrays, a structure returned through x8, many calls | 23, 24 | 59, 60 | 209, 0 | 0, 0 | +20 % |
| `mm-util` | c2r's own entries, which keep the return address in a register | 5, 5 | 53, 51 | 154, 0 | 1, 0 | +18 % |
| `arch-arm64-kernel-proton-pack` | assembly that names registers; an `__init` that returns an error | 0, 0 | 29, 24 | 131, 0 | 3, 0 | +9 % |
| `kernel-time-time` | structures of two registers | 15, 16 | 19, 17 | 123, 0 | 0, 0 | +19 % |
| `lib-seq-buf` | variadic functions | 3, 4 | 11, 11 | 69, 0 | 0, 0 | +21 % |
| `mm-memblock` | c2r's own entries; `__init` throughout | 21, 24 | 61, 54 | 524, 0 | 4, 0 | +18 % |
| `arch-arm64-kernel-syscall` | the stack moved by a length known at run time (`c2r_down..`) | 0, 1 | 4, 6 | 11, 1 | 0, 0 | +23 % |
| `kernel-kallsyms` | arrays, calls through a pointer | 8, 8 | 25, 24 | 113, 0 | 1, 0 | +18 % |
| `arch-arm64-kvm-hyp-vhe-switch` | assembly that names registers, patched places | 6, 4 | 19, 17 | 82, 0 | 1, 1 | +4 % |
| `fs-d-path` | arrays | 9, 7 | 11, 10 | 55, 0 | 0, 0 | +18 % |

- **Registers:** one is left, x9 in `c2r_down_invoke_syscall`. c2r names it in its own lines; a later c2r clears it; these texts are older. x16 and x17 stay as they are (ruled 2026-12-29); gcc clears them in nearly every function that calls.
- **Results:** none is cleared, not x0 and not the second half in x1. The types are gcc's (`.BTF` of the C's arm64 kernel), and the Rust text's where gcc has no function of that name.
- **Signed returns:** on each way through a function x30 is signed before it is stored, and checked after it is loaded and before the return. Where gcc's function signs and ours doesn't, ours makes no call and stores no x30. The one the other way, `kvm_hyp_handle_mops`, can end in the panic of a bounds check, a call gcc's hasn't got.
- **Guards:** eleven functions are guarded in gcc's alone, each with its reason: eight have no array in their frame and no address of it is made, three went into others that are guarded.
- **Planted:** 59 faults in the ten objects, of seven kinds, all told: a return address not signed or not checked, a clearing left out, a register written behind its clearing, the result cleared, its second half cleared, a guard read elsewhere. `harden_arm.py controls` has small texts of its own.
- `harden_arm.py signed` over all 358 of gcc's objects in the three packages names no place. So the reading of the pairs takes what gcc writes: code behind a function's end, places the kernel patches, `.cold` parts.

What differs from x86-64, so that the whole set needs no new idea:

| | x86-64 | arm64 |
|---|---|---|
| the guard's place | a target of our own, and Arbace's step behind rustc | rustc's own target, and the same step with `sp_el0+2112`; the number is asm-offsets' (`TSK_STACK_CANARY`), to be read again for another configuration |
| core | built again for that target | as it is. Its functions that end up in the link are neither signed nor guarded nor cleared: H-D3, and there the signing too |
| calls in the last place | a return goes by a shared piece, `.return_sites` lists it | none: gcc's own option forbids them there, and ours do the same by an attribute (`disable-tail-calls`). So there are no pieces and nothing to lay beside the runtime |
| frames | - | `frame-pointer=non-leaf`: with rustc's option leaves got a frame too, and signed. Now they don't, as gcc's |
| where LLVM clears | in the last instructions before the return | mixed among them: the judge moves the clearings that nothing reads behind the others before it looks |
| a function without a result | rax is cleared by LLVM | x0 only if its own instructions name it, not what its last call left. Such a function is told to clear all it may |
| "clear all" (`all-gpr`) | up to nine registers | up to 19, x18 among them. This configuration has no shadow call stack; with one, x18 must not be cleared |
| a large structure's place | comes back in rax, so rax is held | nothing is owed in x8, and gcc clears it too |
| c2r's own entries | jump to the body | keep x30 in a register and jump: they store nothing, so they sign nothing; the body signs |

For the whole set: `harden_arm.py whole TO LIST KERNEL [--minutes M]`, in lots, about 5 s a unit with one worker (rustc four or five times, one start of objcopy for a lot); what is made and judged is kept by the digests of all
it is made of, so a second call goes on where the first stopped. LIST has a line a unit: its name, our text, gcc's object, the words of gcc's command that count, rustc's own for the unit. So a unit whose C has no guard or signs nothing
(`kernel/pi`, the EFI stub, the vDSO, `kernel/syscall`, `kernel/entry/common`: 44 units) gets none either. `harden_arm.py told TO LIST` sums up. 

## The whole arm64 kernel: `m2h` (2026-12-29)

`m2n`'s 2,097 units, hardened, with an nVHE object whose 24 Rust units are hardened too, linked by `bin/arm64-kernel`, twice on that day. **The recorded `m2h` is the second:** Image sha256 `d68f2288ac498c4cc0f9cc948173ab4a18e5ee4d00ba7fab977e94c4b213e338`, 27,875,840 bytes (`m2n` 26,368,512).
The first (`766a4bbcf71a..`) has all its objects but one: `kernel/module/kmod`, printed anew between them. That first one passed the ten boots, the full round and `smash` (`plan/ARM64.md`, "The hardened kernel: `m2h`"); the second differs in that one entry, 12 bytes longer, and passed the ten boots, a short session and `smash`. Its copy with a planted overrun in `fs/pipe` (`init_pipe_fs` writes 40 bytes into an array of 16 while the kernel starts; Image `a9fa71d33f51..`) is stopped by the guard, which names that function, on both machines tried.

**The objects beside gcc's, function by function** (`harden_arm.py told`):

| | gcc's | ours | |
|---|---|---|---|
| functions | 46,508 | 46,243 | |
| guarded | 9,269 | 9,655 | 8,210 of gcc's are guarded in ours too; the other 1,059 below. 12 more of gcc's read the word and never compare it, for they don't return (`do_exit`, `panic`); LLVM leaves that out |
| signed return addresses | 39,227 | 39,271 | 486 of the functions that both have sign in gcc's alone (ours stores no x30 there), 282 in ours alone |
| ordinary returns | 67,604 | 47,072 | LLVM lets the ways out of a function meet in one |
| registers left at a return where gcc clears them | | 1 | without the hardening 209,347; x16 and x17 not counted |
| results cleared that somebody takes | | 0 | by gcc's types |
| code, in bytes | | 14,293,948 | without the hardening 12,635,696: 13 % more |

- **In gcc's alone a guard, each with its reason:** 659 went into others: all of those are guarded for 649 of them, and for 10 they have by this same list nothing to guard, or never return (`io_sq_thread`). 396 have no array in our frame, and no address of it is made. 4 make an address and use it themselves alone, each read and held to its code's digest (`plan/guard-read-arm64.tsv`).
- **One function is an exception, `__request_module`**, in two halves. Its entry is a few lines of c2r's own, for a variadic function. (1) They clear the registers that they write, and not the argument registers that they only store. The body clears those that it names, and x7 is left; gcc's
  function clears it. In the first `m2h` x16 was left too: that text was printed by an older c2r. (2) They hand the body the address of the argument list, in their own frame, and have no guard; the body has one, and gcc's function has one. Of the 633 such entries in the 2,097 texts no other hands on the address of something in its frame where C has a guard.
  **On x86-64 the second half holds as well:** of the 667 entries in `alp-10h`'s texts it is again this one, and no record of the x86-64 kernels names it yet. The cure for both is c2r's: clear every argument register that the entry stores, and guard a variadic entry.
- `__module_get` and `try_module_get` come back with x1 as their entry set it: the address they return to, which their caller knows. Told, and no fault.
- 145 functions clear their result, too: LLVM found that nobody takes it.
- **No guard by C's own commands:** 44 units (34 of the EFI stub, 6 of `kernel/pi`, the vDSO's 2, `arch/arm64/kernel/syscall`, `kernel/entry/common`), and nVHE's. The six of `kernel/pi` sign nothing either, as C's. gcc's nVHE objects have signed returns and cleared registers and no guard, for their command ends in `-fno-stack-protector`; ours follow them.

**The object is asked, not the attribute.** Each function of the object is asked for every register that it names, and one that leaves a register is compiled once more and told to clear all it may. In the whole set 11
functions went that way for no other reason (`crypto_gcm_create_common`, `fib_table_dump`, `pnp_register_driver`, ..), each with one of x9, x10 and x11 left before; assembly may hide others among the 1,202 functions that clear all. None is left in `m2h`. The arm64 host's own judge, which shares nothing with this one, read the linked kernel and says the same.

**A second judge** (2026-12-29, `ref/arm64/second-judge.tsv`), written apart from this one, without a line of it, read the linked `m2h`, the recorded one, on another host. It isn't in this repository; its counts are, and `bin/judge-arm64 --records` holds them to one another. It booted nothing.

| | Rust | gcc's C |
|---|---|---|
| functions judged, 296 of assembler among them | 47,139 | 46,956 |
| returns, and calls in the last place | 47,292 and 254 | 68,095 and 177 |
| return address signed | 39,981 | 39,590 |
| with a guard | 9,655 | 9,285 |
| findings | 5, in 4 functions | 0 |

- **Two of the five are real, both in `__request_module`:** x7 at its return, and no guard in its entry. In the other three the judge was too strict; each was read by hand.
- **x16 and x17** are left in 37,889 functions that call others, and in 1 of gcc's: on purpose, H-D4.
- **Not judged:** 19,565 words of code that belong to no named function (the entry code, and the pieces that the kernel puts in place of others at its start), one in 187; 394 words of vector instructions that it can't decode; x0 in 117 functions whose type it doesn't know, x1 in 18 of the assembler;
  a guard that C hasn't got either where the code shows no use for one; a register that only a called function used. The assembler's own 816 findings are let through, as in gcc's kernel. It can't say that every object was compiled hardened, nor that any of this works in a run: for that there are the boots and `smash`.
- **It sees what it should:** of 600 faults planted in copies of this kernel, 14 kinds, it missed none.

**What the whole set taught beyond the ten units:**

- **The vDSO grows, and the kernel holds a number of it,** the place of the signal trampoline: 0x92c, and 0x8cc without the hardening. The link refuses a kernel in which the two differ; `arch/arm64/kernel/signal` is compiled from a copy of its text with that one number changed.
- **A guard read in halves with a mask between them** (`kernel/events/core` writes DAIF there) was refused by the step behind rustc. It is let through since, with refusals of its own. In one of the modules' units (`net/packet/af_packet`) a barrier stands there, which it lets through as well.
- **A weak function has two names,** `NAME` in C and `NAME.c2r_weak` in the object. Three without a result left x0 until the second compile knew that (`free_initrd_mem`, `arch_free_bpf_trampoline`, `crash_smp_send_stop`).
- **A clearing may stand before a small loop that only waits,** not right before the return. The judge follows each way to the return and asks which registers hold 0 there.

**The tables and the variables beside C's** (`rows.py`, `data.py`): the rows lost and gone are the very same as `m2n`'s (53 and 197), and the same 2,625 variables differ. The second compile copies code less often, so more rows stand at fewer places than in gcc's (3,391; `m2n` 3,284) and fewer at more (2,006; `m2n` 2,100).

**The modules' units** (169, of the 38 modules that the round loads) are compiled and judged the same way: no fault. gcc guards 1,147 functions, ours 1,172; the 125 of gcc's that ours doesn't guard have the first two reasons above. No register is left (19,870 without the hardening); the code is 13 % more. No hardened module is linked or loaded yet.

**What isn't done:** those modules as files, and a boot with them; and the crate: over it `lib/hexdump` (`hex_dump_to_buffer`) and `mm/mempool` (`mempool_alloc_noprof`) come out otherwise than by the whole texts.

## How it is judged

1. **From the object, each unit, always** (`harden.refuse`, the compile stops): no read of a guard elsewhere, no half guard, not an object in which nothing was cleared; on arm64 no guarded function that signs nothing.
2. **Beside gcc's** (`bin/lib/harden.py beside GCC RUST`): a function gcc guards and ours doesn't is a fault, or a row with its reason (its array is gone, it was put into its caller); each register left, with its class.
   With `RUST_HARDEN=1` `NAME.unhardened.tsv` is written from this, and the driver names each function that lacks a guard without a reason.
   A frame given back between the clearing and the return (`xorl %r11d, %r11d; popq %rbp; jmp __x86_return_thunk`, as c2r's own lines have it) changes nothing: the judge steps over `popq %rbp`, `leave` and a sum on rsp, and over nothing else.
   A clearing left out and a register written again behind its clearing are among the controls.
3. **Planted** (`bin/lib/harden.py controls`, 7 ways to go wrong, all told): no step behind rustc, the plain target, LLVM's own place, the attribute misspelt, no second compile, a unit without the guard beside one with it, an object that the objcopy kept for many units refuses.
   And of the pieces: one that forgets a register, clears another or ends elsewhere, a return not turned, a place that `.return_sites` doesn't list.
4. **A boot in a guest**: `bin/boot-smash`, below.
5. **The boots there are**, with every unit so: the transcripts of `alp`, then the comparison call by call.

## Ten units (2026-12-29)

`harden.py units` compiles a unit three ways and lays the hardened one beside gcc's object, function by function (`bin/lib/harden.py`); nothing is linked. The prints are those of the kernel `alp-9`'s time. In all ten:

- **The kernel's target gives the same code as `x86_64-unknown-none`**, instruction for instruction, when neither hardening is asked: the changed LLVM name costs nothing.
- **objtool says nothing**, asked with the image's own options for each object alone, with the hardening as without.
- **Returns and thunks:** each of our 461 returns goes by the kernel's thunk, and no call or jump goes through a register without one. Calls by the hypervisor's table aren't counted: the kernel writes over them as it starts.

| unit | guarded: gcc | ours | of gcc's, not ours | registers left behind a `tail` | code | more by |
|---|---|---|---|---|---|---|
| lib/hexdump | 1 | 1 | 0 | 0 | 2,224 | 120 |
| lib/vsprintf | 26 | 29 | 1 | 43 | 34,949 | 3,109 |
| lib/kstrtox | 23 | 23 | 1 | 0 | 4,975 | 1,051 |
| lib/sort | 2 | 2 | 0 | 4 | 3,125 | 112 |
| lib/string | 0 | 0 | 0 | 0 | 3,803 | 143 |
| init/main | 11 | 14 | 2 | 11 | 13,853 | 944 |
| kernel/fork | 23 | 28 | 3 | 27 | 28,487 | 1,814 |
| fs/pipe | 9 | 8 | 1 | 6 | 11,213 | 732 |
| mm/memory | 36 | 41 | 8 | 32 | 69,235 | 3,259 |
| arch/x86/kernel/cpu/common | 10 | 14 | 0 | 2 | 16,805 | 799 |
| together | 141 | 160 | 16 | 125 | 188,669 | 12,083 (6.8 %) |

**The 16 that gcc guards and ours doesn't**, by name:

- ten are no functions of ours, LLVM put them into their callers, and each of those has a guard: `va_format`, `_kstrtoull`, `initcall_blacklisted`, `__do_sys_clone`, `__do_sys_clone3`, `__kmem_cache_create`, `anon_pipe_prefill_and_lock`,
  `__handle_mm_fault`, `__print_bad_page_map_pgtable`, `remap_pfn_range_track`;
- six have nothing to guard: `unknown_bootoption`, `__pte_alloc`, `copy_user_large_folio`, `folio_zero_user`, `vm_map_pages`, `vm_map_pages_zero`. No address of their frame is made in the code, and nothing indexes it: the array was taken apart into
  registers, or the function whose result it held stands in its place.

The other way round no function of ours makes an address of its frame without a guard but `start_kernel` (as in C) and `rest_init`, which never returns.
**One class more, `naked`:** c2r puts a few lines of assembly around a function that asks for its return address (the tracing's `perf_trace_...`). The body has guard and clearing; those lines are no pass's to change, and in `perf_trace_task_prctl_unknown`
r11 is given a stack address and never cleared, so it may come back with it. gcc's function doesn't use r11. The cure is c2r's: one `xor` behind the call.
With 6 GiB the ten took 125 s one after another and 1.0 GB at most. A hardened unit takes 3 to 16 s where it took 0.2 to 5; three of these were objcopy's start.

**One objcopy for many units** (`harden.served`, Arbace's `objcopy --stack-guard=PLACE @LIST`, or `@-` from a pipe): a lot of the driver's keeps one while it compiles, and each unit hands it its object. An object takes 0.04 s then instead of
3.1, and the process 1.1 GB at most. The ten by both forms are the same bytes. What it refuses is told to the unit that asked, and the next one goes on.
**What it costs to compile** (64 of the 2,229 units, drawn; eight at once, the host busy with other work): 36 s with it, 19 s without; 4.2 s of a processor a unit and 2.1; the processes' memory together 3.2 GB at most and 1.9.
For all 2,229, reckoned from that: 2.6 hours of a processor, 21 minutes with eight at once, and 3 s more for each lot. Two of the 64 failed at the first try: `bin/rust-harden` wrote what it checks into one file for all who ask at once. Each has its own now.

## The first kernel with hardened units (2026-12-29)

`bin/ladder --ref alp swap NAME OBJECTS UNIT..` with `RUST_HARDEN=1` makes these units' objects anew from the same prints, takes all others as they stand, links, boots and judges. The ten in `alp-9`:

- **One processor:** the six boots of `alp-9` (OpenRC's, `units`, `acpi`, `modules`, `more`, `wide`) pass their judge, 0 problems. They enter 292 of the 514 Rust functions of the ten units. objtool has four words over the whole image beside
  those of a needless switch-off of the access to user memory, each from a unit of `alp-9` that wasn't touched (`kernel/panic`, `signal_64`, `lib/usercopy`, `reboot`): it says the same of those objects alone.
- The image: sha256 edbc7c8368e3…; that of `alp-9` 62f157d4c174….
- **Two processors** (QEMU under KVM), the ten sets of `init/deep` on four kernels: C twice, `alp-9`, `alp-9` with the ten. Every start came to its end, none with a warning, an oops or a panic of the kernel's. Against the three others the kernel's own log
  has one line more in the one with the ten: `watchdog_print_freq_timeout: 1 callbacks suppressed`, once, in `flash`, and not in five repeats: the clock's watchdog leaves out a line that it has just said, and C's starts have those lines. What else differs varies in C too: frames marked `?`
  in a stack, the arguments in audit's lines, which processor, counts of memory. Three such were looked at by repeats: the first `slab` of a group's report is 376 or 0 in all three kernels; a process number one higher in `cgtree` came in 2 of 20 starts of C; `mlockall` ended by the
  program's alarm in `sweep64` once and in none of 15 repeats, on a busy host.
- *Not looked at:* how fast it is. C's modules were not built for these starts, so the parts `disk` and `served` don't come to their end, on C neither.

## The hardened kernel: `alp-11h` (2026-12-29)

`alp-11`'s texts, every one of the 2,229 units with the guard and the cleared registers, linked with the pieces (`bin/hardened-kernel`; what it is and its boots: `plan/ALP.md`). Counted function by function over the objects that are in it, beside gcc's 2,229 with Alpine's own options, and over the two images:

| | C | `alp-11h` | |
|---|---|---|---|
| guarded functions | 9,759 | 11,146 | 8,552 of gcc's are guarded in ours too; 1,554 of ours have one where gcc's function has none, 1,040 are no function of gcc's |
| of gcc's guarded functions, without a guard in ours | | 1,207 | each with its cause: the next table |
| ordinary returns | 56,216 | 43,822 | LLVM lets the ways out of a function meet in one |
| of these, by a piece that clears registers | | 6,545 | in 6,291 functions, by 36 pieces; `alp-10i` had 6,567: 28 fewer clear rax, its fault below, and 6 more come with the newer texts |
| registers left at a return where gcc clears them | | 0 | `harden.py left`. 24 functions leave some that gcc's of the same name leave too: assembly of the kernel's own |
| returns past the thunk, in the image | 48 | 48 | the same 46 names: the thunks themselves and the kernel's assembly |
| calls and jumps through a register past the thunk, in the image | 134 | 134 | |
| returns whose result a piece clears | | 0 | `results_kept.py`, by gcc's types; a planted one is told |

**The 1,207**, none without a reason:

| functions | why |
|---|---|
| 728 | no function of ours: LLVM put them into others. All of those are guarded for 703 of them, some for 8, none for 17; one without a guard has nothing to guard by this same table |
| 458 | no array in our frame, and no address of it is made |
| 21 | an address is made and used by the function itself alone: `plan/guard-read.tsv`, each read, held to its code's digest: 15 of ZSTD's, `bio_split_io_at`, `acpi_os_read_port`, `pid_list_refill_irq`, `assoc_array_gc`, `lwq_dequeue_all`, `list_sort` |

- **Calls in the last place:** 6,851 of our functions have one and an ordinary return too. Each such return is cleared at its end by LLVM or goes by a piece, so the class `tail` is empty; so is `naked`: c2r clears what its own lines name (H-D7), and gives the frame back after it.
- **What has neither hardening:** eight functions of core, the panics and what writes their message (`panic`, `panic_fmt`, `panic_bounds_check`, `unwrap_failed`, `pad_integral`, `write_prefix`, `do_count_chars`, a number's `fmt`): H-D3. Four of them return. In `alp-12h` they are ten: the panics of a division and of a remainder that don't fit are new (`results/k4/alp-12h.core.tsv`). The entry of `__request_module` has its guard there.
- **The returns that hung `alp-10j`:** none here clears a result. That kernel knew a function by its address without its section; the list of the image's returns by a piece and that of the objects are the same 6,545.
- **The smashed stack** on it (`bin/boot-smash --image`): the four ends as on C's kernel, and nothing left behind `plain` or `tail`, in C and in Rust.
- **Memory:** in `units`, `modules` and `more` the kernel's own line counts 1,008K less than C's: free pages on the processor's own list, one step that C takes between its boots too (`plan/K0.md`). The pieces have a part in it: 36 more functions that kprobes may not touch.
- **Line by line:** the programs of our own were read so with one processor and with two (`plan/ALP.md`). `init/deep` ran its ten sets once with each, against the two starts of C that `alp-10` was judged by: all 20 starts came to their end, and no difference is the hardening's as far as I can read them (`plan/DEEP.md`).
- **The comparison call by call was not run on this kernel**, and isn't planned. What clearing can break is a result or a register that somebody still reads: every return of the image is held to the type of gcc's function, and the programs' lines say what C's say. Nor is Alpine's kernel over the shared crate (`plan/CRATE.md`).
- **`bin/hardened-kernel` did not make this kernel in one go:** it stopped at `left`, where the judge didn't yet read a frame given back behind the clearing; that step and the smash were then run by themselves, and the recorded transcript is a second start of the same image. The command goes on behind a step that fails now, and keeps its boot (below).
- **On a small kernel it has run from start to end** (2026-12-29): eight units (`lib/klist`, `lib/idr`, `fs/pipe`, `lib/kstrtox`, `lib/sort`, `lib/scatterlist`, `lib/hexdump`, `mm/mempool`), the rest gcc's, once over the crate of
  their prints and once by the whole texts. Both times: the boot judged, 6 pieces in the image, 15 returns that clear no result and a planted one told, 0 registers left that gcc clears, the stack smashed four ways. No record of these two is kept.

## All 2,229 at once: `alp-10h`, a rehearsal (2026-12-29)

`alp-10`'s own texts and C shims (its build record's digests), every unit compiled with `RUST_HARDEN=1`, linked and booted. **Nothing was refused**, by the hardening or by objtool. 76 units come out the same as before: they have no code, or
none with something to clear or guard; `swap` lets those pass only where their object says so.

- **Boots:** OpenRC's, `units`, `acpi`, `modules`, `more`, `wide`: 0 problems against C, each with as many lines in the judge's classes (7) as the others. They enter 17,420 of the 49,615 Rust functions. **The smash** on it (`bin/boot-smash --image`): the four ends as on C's kernel.
- **objtool** over each object alone, with the image's options: 36 words in 20 units, the same words from `alp-10`'s objects: the hardening adds none. Modpost's four (`seq_buf_str` and a variable of the start) are in the code of `alp-10` too.
- **Size:** `.text` 16,733,288 bytes; `alp-10` 15,921,512 (5.1 % more), C 15,805,352 (5.9 % more). `bzImage` 13,578,752, 13,238,784, 13,169,152.
- **Making it:** 25 minutes for the objects, eight at once, the host busy; 189 MB for them and their named copies, 83 MB for the kernel.

**The guard, function by function beside gcc's 2,229 objects.** gcc guards 9,759 functions:

| functions | |
|---|---|
| 8,553 | guarded in ours too |
| 727 | no function of ours: LLVM put them into others, each of which has a guard or, by this same table, nothing to guard |
| 458 | no array in our frame, and no address of it is made |
| 21 | an address is made and used by the function's own loads and stores alone (one: its argument's place in the caller's frame). Read one by one, `plan/guard-read.tsv` with the code's digest: another code has to be read again |
| 0 | without a reason |

Ours guards 2,593 more: 1,554 that gcc's object has without one, 1,039 that it hasn't at all; of the first, those looked at have a function with a variable's address put into them, or hand on the address of an argument.

**The thunk:** no return and no call through a register goes past it in ours but the one return that is C's too (`__static_call_return`, the kernel's own assembly). 43,834 returns by it; gcc's objects 56,216: LLVM lets the ways out of a function meet in one, and more so with the clearing before it (`alp-10`: 51,280 in the image, 45,564 now; C 57,942).

**Registers left at a return:** `asm` none in Rust, 4 in c2r's `c2r_down..` helpers of the system calls' entry (rdi); `naked` 70 functions: r11 in 69, nearly all `perf_trace_...`, rcx in `show_stack` (what stands behind the lines alone; what their body leaves is `tail`); `tail` 5,946 functions, below.

**How fast** (`bin/boot-speed`, `init/speed`: a guest under /dev/kvm, one processor, three starts of each kernel in turn; the shortest round of a load, beside C's; in brackets the least and the most of the three). The host was busy (load 34 to 39):

| load | `alp-10` | `alp-10h` |
|---|---|---|
| a call that does nothing | 1.16 (1.15 to 1.25) | 1.17 (1.17 to 1.17) |
| 64 bytes read of a file in memory | 1.08 (1.08 to 1.09) | 1.07 (1.07 to 1.08) |
| a file opened and closed | 1.09 (1.08 to 1.11) | 1.11 (1.11 to 1.11) |
| a page touched first, and given back | 0.93 (0.79 to 0.98) | 0.96 (0.91 to 0.98) |
| a child made, ended and waited for | 1.09 (1.02 to 1.16) | 1.09 (1.05 to 1.10) |
| a byte by a pipe to a process and back | 1.01 (0.91 to 1.02) | 1.01 (1.00 to 1.01) |
| 64 bytes by TCP over lo and back | 1.03 (0.98 to 1.05) | 1.05 (1.01 to 1.07) |
| 64 KiB by TCP over lo, one way | 0.80 (0.76 to 1.16) | 1.23 (0.86 to 1.35): C's own starts give 0.88 to 1.10, so this row says nothing |

So the hardening costs up to 2 % in what these three starts can tell. The 16 % on a bare system call is there without it: Rust's, on the way in and out; where from, and what would help, is in `plan/SPEED.md`.

### What `tail` leaves, and its cure

In `alp-10h` 5,946 functions leave something at an ordinary return because they have a call in the last place elsewhere: 6,195 returns, 11,401 registers: rdi 5,847, rsi 3,397, rcx 1,034, r11 643, r8 351, r9 129; mostly one or two a function.
They are the registers that some call in the last place hands its arguments in (r11: the address it jumps by); LLVM leaves those out of the clearing at **every** end of the function. What stands in them is what the function wrote there last, for whatever purpose, in 10,842 cases, and in 559 its own argument, never touched. gcc has 5,482 of these
functions, returns in 5,338 and has calls in the last place in 5,255 of them, and leaves nothing at a return in any: it decides at each end by itself.

*Corrected the same day:* this count held neither rdx nor rax, which may carry a result. Where gcc clears them at every return of its function, and for rax where the text gives no result, they are left too: rdx at 1,790 more of these
returns, rax at some 360 returns of functions that name it, 46 of these without any call in the last place. And a call in the last place behind a condition (`je OTHER`) had been taken for a jump inside. The judge reads all of it now.

**The cure, built 2026-12-29:** the object tool gives such a return another target (`guard/retargeted` of Arbace; `harden.turns` says which). `jmp __x86_return_thunk` is five bytes with a relocation; it becomes a jump to a shared piece, `__return_clear_...`, `xor` of
the registers its name lists and then the jump to the thunk. No code moves, no table changes, an object keeps its size; the cost is one more jump at these returns. A piece clears the forerunners of an argument register too, which no caller may read either, so there are 47 at most.
A wrapper around each such function would cost a call on every way and is worse; forbidding calls in the last place would cost stack depth and wasn't measured.

`alp-10i`, the same 2,229 units once more, so: 6,567 returns by 36 pieces. It links, its first boot passes the judge. `.text` is as large as `alp-10h`'s, 16,733,288 bytes.

- **objtool takes them:** the link has the same 40 warnings as `alp-10h`'s, the objects one by one the same 36 words.
- **The kernel's patching of returns takes them:** `.return_sites` lists each piece's own jump, and no longer the 6,567 turned ones: 39,058 places where `alp-10h` has 45,589, which is 6,567 less and 36 more.
- **Their place** is `.noinstr.text`: functions of that section jump to them, and objtool allows no jump from there to ordinary text (expected so, not tried); a jump the other way is allowed.
- **A module** doesn't see the kernel's pieces, for none is exported: it is given its own (`hardened.lay`), as the smash's module is.
- **The units of `arch/x86/boot/startup`** keep their returns: Kbuild puts a prefix before every name in them, and no piece has it.

**A fault of this step, found 2026-12-29 on the modules' units and cured:** a function was known by its address, and in an object each section begins at 0. So an `..._init` of `.init.text` was taken for an `..._exit` of `.exit.text`, which has no result, and its return went by a piece that clears rax:
a failed init said 0. Nine of the 123 module units' functions had it (`dm_io_init`, `journal_init`, `ext4_init_fs`, ..). No boot shows it, for no init fails there. A place is now a section and an address (`hardened.aliases`), and `harden.py controls` has the case, with the old way as its fault. A hardened kernel made after this step was written and before the cure has to be made again.

**And one more in the same step, the same day:** a function whose result is a structure larger than two registers writes it where its caller says, and returns that place in rax (the machine's convention). LLVM's text calls it void, so its returns, too, went by a piece that clears rax. `alp-10i` has 28 such functions in 11 units (`rtc_ktime_to_tm`, `build_open_how`,
`net_dim_get_rx_irq_moder`, `find_cpio_data`, ..). LLVM's callers don't read rax there, and the calls of five of them that were read in gcc's kernel don't either; but gcc may, and C's modules call the exported ones. `alp-10h` has no pieces, and `alp-10i` was made before the first fault: no function there has it. Such a function now counts as one with a result (`harden.second`), with its own planted fault among the controls.

*The first fault did show in a boot of a whole kernel:* `alp-10j`, all 2,229 units made with it, stopped before its first line; `numa_cpu_node`, `dmi_walk` and `get_cpu_entry_area` were among the functions that gave back 0. It isn't kept.

**So a hardened kernel is asked for its results** (`bin/lib/results_kept.py`, a step of `bin/hardened-kernel`): each return of the linked image that goes by a piece, by the function it stands in. rax may be cleared only where the C's function has no result, rdx only where the result is one register or a place in memory. The types are gcc's:
`.BTF` of the C's kernel, and for a name that isn't there the DWARF of the unit's C object; not c2r's text or LLVM's IR, by which the pieces are chosen. A function that gcc says nothing of is a fault. The returns are read from the image and from the objects, and both lists must be the same and not empty.
On `alp-10i`: 6,567 returns in both, and 28 faults, the functions above and no other. With one more return planted (a jump of a function with a result turned to the piece that clears rax, in a copy of the image) it is told. **No hardened kernel is recorded without it.**
It asks the kernel's image: a module's returns aren't held by it yet.

What `alp-10i` still leaves: `naked`, c2r's own lines (H-D7); rdi in its four `c2r_down..` helpers, the same thing; and 7 registers in three functions, by faults of the step itself (a function under two names, a jump behind a condition), mended since and seen mended on the units alone. rdi behind
`__raw_callee_save___pv_queued_spin_unlock` is no gap: the kernel's own assembly, which has to leave the caller's registers.

**One command** makes all of it from the prints there are: `bin/hardened-kernel [--crate] NAME OBJECTS`: the objects, the pieces, the link, the judged boot, the pieces in the image, the registers left, the smashed stack.
The checks of the linked kernel all run, and the ones that fail are named at the end. The boot's transcript and its record are kept as `NAME.txt` and `NAME.edn`. With `--crate` the units are compiled over the one crate of their prints (`plan/CRATE.md`);
`ARBACE` must then be a checkout whose `c2r-crate` is the one `bin/ladder` calls.

## The boot that smashes a stack

`bin/boot-smash` (`init/smash`, `bin/lib/smash.py`): C's own kernel of `alp`, unchanged, four times with one small module of ours. Its functions (`unit.c`, no header) are made by gcc and by c2r and rustc, each with the
two hardenings and without: `c`, `c-off`, `rust`, `rust-off`. So it needs no kernel of hardened units; `--image` gives it one later. The first program loads the module three times:

| | it does | `c` and `rust` | `c-off` and `rust-off`, the controls |
|---|---|---|---|
| `how=regs` | an assembly caller puts a word of its own into each call-used register, calls a function and reads them: `plain`, one return; `tail`, a return and a call in the last place; `said`, a register that assembly alone names | 0 in each argument register behind `plain`, in r10 behind `said`; behind `tail` 0 too, in C and in the Rust | something left behind `plain` |
| `how=fit` | 16 bytes into an array of 16 | goes on | goes on |
| `how=over` | 40 bytes into it | "stack-protector: Kernel stack is corrupted in:", nothing before it, and the machine stops; the name behind it is shown, not judged | any other end; that text must **not** be there |

**Run on 2026-12-29** (`results/smash`; again the same day, with the pieces), each of the four as it must be:

| | in the argument registers behind `plain` | behind `tail` | 40 bytes into 16 |
|---|---|---|---|
| `c` | 0 | 0 | `Kernel panic - not syncing: stack-protector: Kernel stack is corrupted in: smash_it+0x62/0x70 [smash]` |
| `c-off` | values of its own in rdx rdi r8 | in rcx rdx rsi rdi r8 | a general protection fault at 0x4141414141414141: the return went where the bytes said |
| `rust` | 0 | 0; before the pieces: values of its own in rcx rsi r9, what the caller had in rdx rdi r8 | `... Kernel stack is corrupted in: smash_it+0x66/0x70 [smash]` |
| `rust-off` | values of its own in rcx rdx rdi r8 | values of its own in rcx rsi r9 | the same fault at 0x4141414141414141 |

So the guard does in our Rust what it does in C, and the class `tail` was a gap that a caller could see; the pieces close it. The judge's controls: 27 rows, on these transcripts.
By `--image` on the kernel with the ten hardened units, on `alp-10h` and, with the pieces, on `alp-10i` the four end the same way.

*For a guest alone.* This host runs the same release of Linux, so the module might load here. It does nothing unless process 1 of the whole machine loads it and says how; its loader nothing unless it is process 1, nobody has mounted
/proc yet, and `smash.guest` stands on the kernel's command line. `test/guest-only-test` reads both, that no script hands them to anything but a guest's archive, and that no script loads a module at all: 11 planted faults, each told.

## The order

Each run needs `ARBACE` a checkout that has `--stack-guard`, and `HARDENED_OBJDUMP` the pinned llvm-objdump. Steps 1 to 5 have been run (2026-12-29). A time marked `~` is reckoned, the others were measured on
this host for the same kind of work; waiting for memory isn't in them.

| step | what | memory | time | goes on when |
|---|---|---|---|---|
| 1 | Arbace: the checks of arbace.asm.guard and arbace.asm.objcopy, then both into one checkout | 4 GiB | **done**: 23 s, 2.1 GB | status 0 |
| 2 | core for the new target: `bin/rust-harden` | 2 GiB | **done**: 28 s, 1.3 GB | the store has it, and `harden.py controls` and `try` on a text that uses core pass |
| 3 | `bin/boot-smash --record`: c2r on one small unit, four modules, four boots of C's own kernel | 4 GiB (c2r took over 1 GiB here) | **done**: 66 s | the judge's four verdicts |
| 4 | ten units of different kinds, by the prints there are: compiled under both target names without the guard and compared, then hardened; every row of `beside` read | 6 GiB | **done**: 125 s | no guard missing without a reason; what is left is `tail`, and one `naked` |
| 5 | alp's kernel with those ten: link, the boots, then `bin/boot-smash --image` on it | 6 GiB (the link's peak is 4.1) | **done**: 4 min with the objects and the first boots | the transcripts pass `bin/judge-boot` |
| - | **then the last prints** | | | |
| 6 | all 2,229 units, guard and registers together: two or three compiles for one | 6 GiB, 750 units a run | **done** (`alp-11h`); on `alp-10`'s texts 25 min with eight at once | `beside` over all: the rows, by class |
| 7 | the link, the six boots, the smash again, the comparison call by call | 6 GiB | **done** (`alp-11h`): 12 min; the comparison was not made | the transcripts |
| 8 | the 25 modules, by the same options: `bin/modules-on --hardened KERNEL OUT` | 5 GiB, or light, one object at a time | **rehearsed** (2026-12-29): 30 min light | its own steps; the results of 404 returns held |
| 9 | arm64: `bin/lib/harden_arm.py`'s options in the arm64 host's compile script | light, or that host's | **done** (`m2h`): 2,097 units and nVHE's, four at once; the link 30 min | the judge over every unit, the full round, `smash`; `__request_module` and the 38 modules are left |

**Steps 6 and 7 are one command,** `bin/hardened-kernel NAME OBJECTS`, with an Arbace as `ARBACE` whose `arbace/asm/guard.ae` turns jumps (the command asks); every object is made anew, no print. OBJECTS is the list of the kernel without the hardening (`LADDER/rungs/KERNEL/objects.tsv`).
`--to ko` for the modules has been (2026-12-29, `plan/MODULES-ALP.md`).

Ten units for step 4: `lib/hexdump` (arrays), `lib/vsprintf` (many, and calls in the last place), `lib/kstrtox`, `lib/sort` (indirect calls), `lib/string` (no guard in C), `init/main` (`start_kernel`),
`kernel/fork`, `fs/pipe`, `mm/memory`, `arch/x86/kernel/cpu/common` (assembly that names registers).
Without `RUST_HARDEN=1` no object and no key changes: the options are a script of their own (`bin/rust-harden`), since the text of `bin/rust-sysroot` is part of every object's key.

## Which options need `RUSTC_BOOTSTRAP=1`

Every unit's: rustc takes an option that begins with `-Z` only with that variable. **Allowed since 2026-12-29** (the user; `plan/DECISIONS.md`, KDS8): unstable compiler *options* for the translated files, no unstable language *feature*.
No text of the 2,229 units has a `#![feature]`. The nine options that a unit of Alpine's configuration is compiled with, since K3:

| option | what it is for |
|---|---|
| `-Zmerge-functions=disabled` | two functions with the same code stay two, each at its own address and under its own name, as gcc leaves them |
| `-Zllvm_module_flag=override-stack-alignment` | the kernel's stack is aligned to 8 bytes, not to the ABI's 16 |
| `-Zplt=yes` | calls to other objects go straight to the name, not through a table of addresses, which the kernel hasn't |
| `-Zfunction-sections=n` | a unit's functions stand in one `.text` in the order of the text, as gcc's do |
| `-Zcf-protection=branch` | the marks (`endbr64`) where an indirect call may arrive (IBT) |
| `-Zretpoline-external-thunk=yes` | calls through a register go by the kernel's thunks |
| `-Zindirect-branch-cs-prefix=yes` | the byte before such a call that the kernel's patching needs |
| `-Zfunction-return=thunk-extern` | returns go by the kernel's thunk |
| `-Zpatchable-function-entry` | the room before a function for the kernel's own patching |

Beside them: `-Zdirect-access-external-data` and `-Zdefault-visibility=hidden` for the start-up units alone, which run before the kernel stands at its address; `-Zcross-crate-inline-threshold=always` for every file, so that a header's function
is put in by the same rule from a unit's own text and from the shared crate. And, since 2026-12-31, `-Zcrate-attr=recursion_limit="4096"` for every unit and the crate (`DEEP` in `bin/lib/k3.py`): rustc's own inliner puts no function of the same crate into a caller whose calls go
deeper than this limit, 128 by default, and asks nothing of the kind for a function of another crate, so two functions of `net/ipv4/igmp` came out as other code over the crate (`plan/CRATE.md`). The attribute itself is stable; only giving it on the command line needs the `-Z`. rustc's
words for it stand in its library: `strings -a librustc_driver-*.so | grep "bailed due to recursion limit"` in the pinned 1.99.1; it doesn't print them when it compiles. Not ruled.
And with the hardening, on x86-64, for the guard: `-Zunstable-options`, which a target of our own needs, and one more `-Zllvm_module_flag`, the guard's place. The file of attributes needs none, so the registers on both machines, and the guard and the signed returns on arm64, are stable: stable rustc
was asked, without the variable, and gave a guard and cleared registers. By a target that rustc ships, `x86_64-unknown-linux-gnu`, x86-64's guard might go without too; not tried.

## Our own back end

`native-obj` has both since 27 December, for both machines, by the C's own options (KERNEL-NATIVE-SURVEY): the guard in each function with memory in its frame, a few more than gcc's; the registers that a function's text names,
assembly's and arm64's x16 and x17 included; `fs/pipe` with a smashed stack was made for a boot. What it lacks:

- **an array doesn't stand next to the guard.** The frame's objects stand as declared, so an overrun may change another local before it comes to the word, and is told only if it comes that far. gcc and LLVM put arrays highest, small ones
  below, then locals whose address goes out. It takes an order of the slots by class where the frame is laid out, before any address is written down, and a fixture whose overrun would reach a neighbour first. Small: one sort and its controls, on both machines;
- **arm64: memory taken while the function runs** lies below its own saved x29 and x30, so an overrun of it can change the way back without touching the word. It takes a second word beside that memory, or the refusal of such functions. No kernel unit
  is known to me that needs it;
- the clearing in its own long copies and fills is left to their callers, who do it.

## Ruled

By the user, 2026-12-29. H-D1 to H-D6 are confirmed as built:

- **H-D1** `all-gpr` for functions whose assembly names registers: more is cleared than C clears.
- **H-D2** the class `tail`: left and named, unless the pieces cure it: they do (above).
- **H-D3** core's own few functions (panics) have neither hardening; and they may be called from `.noinstr.text`, for they never return.
- **H-D4** arm64's x16 and x17: left and named.
- **H-D5** a target file of our own in place of one of rustc's.
- **H-D6** the smash as a module in C's own kernel, so that it can run before any unit is compiled again; a kernel of ours by `--image`.
- **H-D7** the class `naked`: c2r clears what its wrapper names. Built, and in `alp-11h`: the class is empty. (On arm64 x7 of `__request_module` is left: "The whole arm64 kernel".)

Not ruled: the exception of `__request_module`, on both machines, until c2r has the cure.
