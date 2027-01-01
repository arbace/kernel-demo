# The generated harness: a unit's Rust judged without a boot

2026-12-26, 02:15 UTC. `bin/run-kh`, its driver `bin/lib/kh.py`, types `bin/lib/kh_types.py`, runner `harness/gen/`.

A boot reaches 2,668 of the C kernel's 12,246 functions at K3's first command line (2,996 at either). The rest would go into a kernel
unjudged. This harness calls a unit's functions, external and static, in gcc's object and in the printed Rust's, on the same drawn inputs, each
side in a process of its own, and compares what they do. The order of the work: first the functions no boot reaches in units that boot, then
the units that never run. Each unit's row says how many of its functions no boot runs and how many of those are held.

    bin/run-kh run [-n N] [-s SEED] [-r] ID...      judge the units; -r writes results/kh/units.tsv
    bin/run-kh own [-n N] [-p K/N] [-r] ID...       the same with the unit's own integers at other values; -r writes results/kh/own.tsv
    bin/run-kh mutants [-n N] [-c CASES] [-r] ID... planted faults in the Rust text; -r writes results/kh/mutants.tsv
    bin/run-kh self ID                              the judge's own controls
    bin/run-kh show ID MODE FUNCTION [K]            one case in words

A unit too large for one run is judged in parts: `run -p K/N ID` for each K, side by side if one likes, then `run -r -p 0/N ID` puts them together. On
lib/cmdline the table of three parts is the one of a single run, byte for byte; a part missing, or of another text or harness, is refused. A function
that c2r left whole to C (row `gcc` of ID.by) is `absent`: gcc's code on both sides would hold nothing.

The unit's text and Rust stand in K3's scratch (`$K3/work/{i,rs}`, as `bin/run-k3` or the ladder leaves them).

## What is compared

- **Two pairs of programs.** `built`: the reference build's own object against the Rust as the ladder compiles it, for the external functions.
  `open`: both texts compiled again with an entry to each static function. Inlining differs there, so a static function is judged in an
  object that is not the one linked; the text is the same.
- **The inputs** are drawn by type, from gcc's own type information: integers with edge values, buffers that end at a guard page, strings,
  lists, structures filled member by member, a part inside the whole that holds it, callbacks that log. Half the cases vary an earlier one
  that reached a new block of gcc's code; a second round is led by the blocks of the Rust.
- **The outcome**: the returned value, all memory written (arguments, the unit's variables, the imports' variables), each call out with its
  arguments in order (stubs log it and answer from the case's tape), interrupt and port instructions, and faults. The two processes hold
  everything at the same addresses; addresses inside the two images are compared by the symbol they name.
- **Shared by both sides**: the reference's own string, bit and memory routines, linked once into each program. They are not judged here.

## How to read a row

- `held`: some calls were compared and none differed. `void`: gcc's own code faulted or did not end on every drawn input, so nothing was
  judged. `differ`: a call differs, and differs again when it is run alone. `absent`, `untyped`: not called at all.
- An input on which gcc's object itself faults says nothing about the Rust and is counted `void`. The Rust faulting where gcc's does not is a
  difference.
- The blocks are the honest part: held means held on the blocks run, and the row gives both numbers, for both languages.
- A planted fault is `found`, or `the same code` (rustc makes the very same object of it: no control at all), or `not reached` (the cases never
  ran its line, by the line table of the same object), or `changes nothing` (`harness/gen/equal.tsv`, each with its reason). What still passes on
  four times the cases `passes`, and fails the step.
- A row ends with the SHA-256 of the Rust text judged. `bin/ladder table` shows a verdict only beside a print of the same text.

**A unit printed again** (`bin/run-kh since OLD`, bin/lib/kh_since.py): only the functions whose text changed run; the others keep the rows they had. Run are the unit's own functions with a new or
another text, and those that reach a header's function with one, which has no row of its own. Not run is an unchanged caller of a function of its own unit that changed: that one is judged by itself,
the two together are not. Such a row says "N by function" beside its padding; its block counts are the functions' own added up, and an old row's cases and seed stand in OLD's record, not in it.
The rule has a control in `make check`: each of its parts left out must show.

## What it cannot say

- What a function leaves on its dead stack. Whether a wipe of dead memory is still in the object is asked apart (`bin/run-kh wipes`: the clearing
  store of `memzero_explicit` taken out must change the code; a wipe of ours that rustc drops must be seen as dropped).
- Nothing of concurrency, of time, of the hardware's answers beyond a drawn value, or of an order of memory accesses.
- A function whose contract the types do not tell (a list with an invariant, a number that must match another) mostly gets inputs outside it.
  `harness/gen/world.tsv` holds the rules added by hand: for a name, for a member, for one unit's parameter.
- Rust's bounds checks fault where C reads past an array. An input that does this is outside C's contract as well, but C may not fault, so it shows as
  a difference until a rule keeps the input inside.
- **Padding, in three places** (looked at on 28 December, after the find in `nf_queue`; what a function writes to memory itself, the heap included, was always compared byte for byte):
  (a) Where gcc's object leaves old bytes in a structure's padding and the Rust clears them, the call passes, by the rule under "Old bytes". Until then only the two numbers of such bytes were
  compared, so one that the Rust alone left could hide behind more that gcc left. Closed since: five such cases a function are looked at byte by byte, and their count stands beside the function
  (`cleared`). The older records were not judged again, nor do they say how many functions had such a call.
  (b) **Still open:** a structure on the stack that is handed to a function outside is logged by its members; the bytes between them are not.
  (c) Behind an address without a type on the stack nothing was looked at, not even the members (`nla_put`, `put_cmsg`, `perf_output_copy`). Closed up to 256 bytes, where a number beside the address
  says how many. 58 held functions in 43 units hand a local structure on so, by a search of the texts; those units were judged again and none differs.
- **A count below zero or above the whole.** Of 37 held functions that ask `part_left` for what is left of an object, drawn inputs took two to a place before the array (`results/kh/alp/part-left.tsv`);
  in one of them, `reuseport_grow`, the Rust goes on where gcc's object stops. The other 35 never had such an input, so their "held" says nothing about it.

## Against real faults, not planted by it

Six faults of c2r's asm printer were found by reading (2026-12-26). Arbace's fixture for them, `test/core/kernel/object-asm-read.c`, printed with
each switched back on (`C2R_FAULT`), judged by this harness: a number before a memory operand, an operand the text does not name, a static only
an asm text writes and a `_Bool` asked over the whole register are each reported in the functions that hold them; the cured print is held, 17 of
17. An empty text without its operands is not: there it changed no behaviour. The sixth, `nostack` where the stack pointer is an output, has no
switch and is not tested. In the kernel units' old prints the harness had reported none of the six.

Eight faults that `bin/ladder` had planted in B4's units (2026-12-27, an early state of the harness, 300 inputs, seed 1), five of which neither the boot nor the comparison of calls finds: seven are found. One is
missed: a read at -i for i, whose block ran with the index 0 alone. A line behind six conditions was reached by the draws of one state of the harness, not by the next one's, and again by the one after. "Not found" speaks of one run of 300 inputs.

## What the inputs reach (2026-12-27)

`held` says that nothing differed on the inputs drawn; how much of the function they entered is its second half. `KH/ID/functions.tsv` has for every function the blocks of its code in gcc's object and those entered, and
`run-kh table` counts the functions held with every block entered and names those with less than half (results/kh/thin.tsv).

A member of a structure is drawn, two times in three, from the numbers and masks the function called, or one it calls, tests the member at that offset with: one of them, some together, the rest
clear, the reverse, or zero where it is asked for zero. They are read from gcc's code, a switch's table included (`asked`). Any other number comes from the same list one time in three.
What this does not do: draw together all the conditions of one path. A block behind an equality of two drawn members, or behind five conditions, is entered by luck, helped by redrawing a few draws of the cases
that entered something new.

## Old bytes (2026-12-26, 05:00 UTC)

The memory compared was always the raw bytes, padding included, but the stack was cleared before each call and drawn padding was zero, so old bytes
left in a structure's padding looked like cleared ones. The rows of before (those marked `padding not judged` in `results/kh/units.tsv`) say nothing of padding. Now:

- the padding of all that is drawn holds a pattern (0xb9), put back after every call, so that a difference belongs to the call that made it;
- every case runs a second time in both objects on a stack that holds the pattern, with the pattern in the upper half of the registers of narrow
  arguments and answers. Where gcc's object gives what it gave on zeros, so must Rust's; where it does not, C leaves the bytes open and the rest
  of the case is not judged (`open in C`);
- old bytes that gcc clears and Rust leaves are a fault (`the padding`); padding that gcc leaves and Rust clears is none.

`harness/gen/old-bytes.c` and `by-value.c` are the fixtures, of our own writing. By-value structures are now given where the ABI has them: one with a
member off its alignment in memory, an eightbyte without members nowhere.

What it sees, on the fixture (16 functions, all held), with c2r's own faults switched on:

| C2R_FAULT | functions reported |
|---|---|
| value-pad | key_either, key_given |
| key-bool | six: its result |
| give-pad | key_given, depot_made |
| pad-union | parcel_either, parcel_local, parcel_result, parcel_taken: bytes of a union that another member uses, zeroed |

For pad-union the value must come from memory and the union's first member must have a gap where another has data; other shapes print the same text.
On a real unit: lib/iov_iter's text of before the cures differs in ten functions by old padding alone; the text after them in none.
Between the two the same unit showed a fault nobody had planted: `do { } while (0 && x)` printed as `loop { }` (cured on its own).
drivers/tty/serial/serial_core is the second real unit: its text of before the cures leaves old stack bytes in the structure two functions fill for
a user's program (uart_get_info, uart_get_info_user); the text after them leaves none. The fault had stood in a row that said `held`, since the stack was clear.
So the rows that say `padding not judged` should be printed and judged again before anything is claimed of their padding; that is not done.
The old texts of eight more units that a cure may touch by their shape (events/utils, percpu-refcount, mm/debug, mm/mseal, vsprintf, nbcon, params, klist)
held; whether those texts hold a visible fault at all is not measured, and klist's run is void (its C shim was missing: refused by name since).

## Past the end of an array (2026-12-26)

Where a case differs and gcc's object ended, the harness compiles the same C with gcc's own checks (`-fsanitize=bounds,object-size`;
`bounds` alone lets `&table[its length]` be read, as an events table of the Pentium 4 showed) and replays the case. If that
traps in the same call or in one before it, where the unchecked object did not, C reads past an array's end there and says nothing of what follows: the case is counted apart (`cases where C goes past the
end of an array`), and is no difference. If it does not trap, or the checked object does not link, the difference stands. Decision, not ruled:
(a) this proof case by case; (b) a range for each such parameter by hand; (c) every bounds panic excused. Taken: (a).

The same question is asked of the unit's own constant tables, which a drawn pointer may name: a kobject that lies in another structure than its function
takes it for makes C read behind a short table (`class_dir_child_ns_type`). gcc's object runs the differing case once more with each such table copied to
the end of its pages (`KH_TABLES`); a fault behind one, in the differing call or before it, is C's own.

## The unit's own integers (2026-12-26)

`run` begins every case with the unit's own variables as its start leaves them: a flag that is never set hides what it guards (two planted faults were missed
for that). `own` is a step apart, with a table of its own, so that `run`'s records keep their meaning: every case begins with half of the unit's own writable
integers, those both sides hold, at another value, the same on both sides. Every case is run by the bounds-checked object too: from the call on in which C
leaves an array it is void, under that function's name, neither a difference nor a pass. A planted fault that `run`'s cases pass or never reach is looked for a
third time on these cases, and says so.

## A load gcc leaves out (2026-12-26)

C's text may load `*p` and not need the value: it asks only afterwards whether it does (fs/namespace, mnt_already_visible), or hands it to a function
that this configuration makes empty (drivers/base/core, the functions that show an attribute, without sysfs). gcc puts the load off or leaves it out; rustc's object
makes it where the text has it. Where the drawn address is no good one, gcc's object returns and rustc's faults. C says nothing of such a load, so
the two may differ there; with a good address they do the same.

It is excused for each case by itself, and only when C's own text faults there too: the same C is compiled with every load kept that
may fault, in its place (`-fnon-call-exceptions -fno-delete-dead-exceptions -fno-tree-sink`), and that object must fault in the very call Rust's
does, on the same arguments, at the same address. Where it faults in an earlier call already, at a load gcc leaves out there (gcc's
own object ended that call), that load is made for one step from a page of zeros and the call goes on (`KH_STEP`); if that does not reach the differing call, it is made
alone. (A first form asked gcc's `-fsanitize=null`; it cannot tell a member's load from a member's address, and left nine functions of
drivers/base/core as differing.)

The number of excused cases stands in the unit's line. `harness/gen/null-load.c` holds both sides: a load where the text has it is excused, a load
moved up in the Rust alone is reported.

The excuse holds as well where C stops at a BUG: gcc puts a load behind the check that ends the call, Rust makes it before (kernel/dma/swiotlb).

**A division nobody needs.** drivers/video/console/vgacon divides by a font's height before it knows whether it needs the quotient. By zero C defines nothing, gcc leaves
the division out, and Rust's stops in a panic. Excused only where the panic lies in the runtime's division and the object that keeps what may trap stops
with a division fault in the same call, after the same calls out (`Judge.undivided`, counted apart). In a running kernel the two differ: C goes on, Rust stops.

**Each compiler leaves out a load of its own** (security/commoncap: gcc all of them, rustc the first): the kept object is stepped over its earlier faults in that very
call, and Rust's faulting address must be one of those its text loads from there.

**A load before a null pointer.** drivers/hid/hid-core's show functions hand four members to a function that is empty here (no sysfs): gcc leaves all four loads out, rustc makes the
first of the text, the kept object the last, for C leaves the order of arguments open. Off a null device the addresses lie in the kernel's half, where no page can be put: the load's
base register shows it a page of zeros for the one step.

**A misaligned pointer.** lib/scatterlist checks a page's address for its two low bits after it has loaded through it; LLVM concludes from the load that they are zero and leaves the
check out, gcc keeps it. C defines nothing once a pointer its type's alignment does not divide is gone through. Excused where gcc's own check (-fsanitize=alignment)
stops in that call or one before it (`Judge.misaligned`, counted apart).

## A constant only gcc knows (2026-12-27)

Where the kernel's text asks `__builtin_constant_p` it has two ways, one for each answer. gcc answers after inlining; c2r answers 0 for a function's parameter.
`__access_ok` is one: its two ways refuse a bad pointer at different moments. For a pointer in the last bytes below the limit gcc's object tries
the access, which faults and is mended, and Rust's refuses it before; the function returns the same (arch/x86/kernel/stacktrace). The harness compiles the
same C with every such question about something that has a name answered 0. Where that object does in the case, up to the differing call, just what Rust's does,
word for word, the case is excused and counted in the unit's line; where it does not, or does not compile, the difference stands. Decision, not ruled: (a) this
proof case by case; (b) the mended fault left out of what is compared; (c) c2r answers as gcc does after inlining. Taken: (a).

**Hash tables.** An rhashtable's functions take their parameters as a constant structure: gcc hashes in line, c2r's text calls the table's own function. fs/xattr, fs/pidfs and
kernel/events/hw_breakpoint are judged by this excuse. Where the table's function is null, C's other way faults and so does Rust, after the same calls out: excused as well, since that
way has no contract there. A question inside an assertion (BUILD_BUG_ON) keeps gcc's answer, or the object does not compile.

## Faults of the harness itself, found by using it

Each made it report a difference that is none, hang, or miss a planted fault; kept as what to doubt first when a row says `differ`.

- What a call leaves of a `va_list`, and a caller's address passed as a number, were compared (lib/kasprintf.c, three functions).
- A function's own statics are matched by name, and c2r's names for them changed (drivers/tty/serial/serial_core.c).
- A print without its C part was linked: an import nobody defines is told as `an unknown import`.
- A union in a structure on the stack was logged without its value; strings were short, and two numbers of a case seldom near each other. Three
  planted faults passed by these.
- A wild index in gcc's own code wrote over the runner. The runner now checks its tables after each call and ends, naming the call; the cure is
  a rule in `world.tsv` that keeps the input inside its contract.
- A timer's tick before the first case sent the runner round for ever.
- A raw buffer drawn as a copy of the case's last one took over an address the unit had stored there (a static list's head), at any offset, where
  it was no longer known by its name: nine false differences in drivers/base/component. The copy now carries the name's number.
- `cpuid` and `rdtsc` run in user mode, so each side had the answer of the CPU it happened to run on. Both are now made instructions that fault
  (`asks`) and answered from the tape: a drawn CPU a case, and with it the branches for CPUs this host is not.
- A number of a CPU past the mask it is set in, and a count past its array, are no inputs of the kernel's: rules in `harness/gen/world.tsv`.
- A union drawn by itself beside the tag that says what it holds gave pointers of the wrong kind (lib/iov_iter): the rule `tag` ties them.
- `vmemmap_base` and `page_offset_base` were drawn like any number: a page's number is an exact division from the first, which only an aligned
  base allows. Both are constants now.

Where C reads past a static table the Rust stops at its bound: the harness reports it, and the cases so far (a month, a CPU, a digit, a slot) were
numbers the kernel never gives. Each has its rule, so a function that could be given one by the kernel is not shown by these rows.
This is a difference between the two kernels, not of the harness alone: where C reaches outside an array and goes on with whatever lies there, ours ends the task. Some such places are known. By our reading
each takes broken or very unusual input, so an ordinary machine reaches none of them, and no boot of ours has met one.
The two functions of lib/iov_iter that once stood as `differ` (advancing along a queue of folios) were such a read, proven by gcc's trap in the same call.

Found while judging the units never judged before (2026-12-26, 05:00 to 11:00 UTC):

- The checked copy of a unit wrote its block addresses over the unit's own, so a unit with one doubtful case showed almost no block reached; and an
  entry's name (`kh_NAME`) hid the function's at the same address. Verdicts were not touched; the counts of the units concerned were taken again.
- A unit with large variables used up the case's objects before the arguments were drawn: every pointer came as null, every call faulted, and the
  function was `void` (three units of arch/x86/events, 29 functions).
- `struct page` and `struct folio` were given at addresses that are no multiple of 64, and the allocator's answers were not aligned as asked.
- Two processes answered the same `printk` through different formatters, when only one of the two objects asked for the kernel's.
- A return address was compared as a number. Any address inside a function of either image is now one word, `text?`: that a *wrong* code address is
  given is therefore not seen.
- **A stub in the function's place.** The runner has 25 functions of its own for the kernel's allocator, `printk`, `panic` and the memory routines. In a unit that
  defines one of them the link took the runner's on both sides, so `panic` of kernel/panic and `_printk`, `_printk_deferred` of kernel/printk/printk were
  "held" by comparing a stub with itself. The unit's own wins now, a function entered outside the unit's code is refused by name, and those two
  units, the only ones among the judged that define such a name, were judged again.
- Two judges at once shared an archive and rustc's working folder.
- **One `cpuid` answered by the host's own CPU.** The harness makes `cpuid`, `rdtsc` and `rdtscp` instructions that fault and answers them from the draw. It found them
  in an object whose sections share one name, where objdump ends an instruction at another section's symbol of the same address: one `cpuid` of the Rust of
  arch/x86/kernel/cpu/common was left, and `get_cpu_cap` differed. The Rust was right. They are looked for in the linked executable now, and none may be left.
- A load of `%fs` (cpu/common) took the runner's own thread away and ended it: a load of a segment register is told now, not made.
- **What a call left of its own frame.** A stub waits for nothing, so what a function queued on its stack stays in the list after it. The next call followed it into
  the dead frame, which each compiler lays out its own way (`kthread_destroy_worker` "differed"). Such a word is hashed as before, then made null for the next call.
- **The interrupt stack drawn as data.** Six entries of arch/x86/kernel/apic/apic "differed" by what they had pushed on it. It is a part of the runner's stack now.
- **The control found what was there before.** A planted fault counted as found by any call that differed, an excused one too (a load gcc leaves out): in
  drivers/base/core 6 of 10 finds were none. A find is now a call that agreed before the fault. The 31 finds recorded earlier were each by the faulted function itself.
- **The runner's giving up counted as a find.** Its exit 2 (no case is left after the last that differed) was taken for the Rust's end; seen in drivers/base/core
  before any such verdict was recorded.
- **A find in a call that says nothing.** The control showed a flagged case whole, and a later call of it, which faults in C itself, differed: one find in fs/dcache, taken
  back. It compares the flagged call alone now. In `mutants.tsv` every find is by the function that holds the fault.
- **Three planted faults "missed", three causes.** One edit (tty_io, `release_tty`) made the same code: the test for that never said so, since an object holds
  its source's path and a fault's file had a longer one; the text without a fault is compiled at that path now. One (namei, `vfs_lookup_open`) was never run: of
  208 of its calls none opens a file; "never run" is told by a trap in the fault's place now, no more by the four lines after it (an operator's place takes
  none: there the lines still say). One (tty_io, `this_tty`) was an input never made: a file whose operations are the unit's **own** table. A pointer to a
  constant structure is one of the unit's own tables of that type in a third of the draws now, where it has any.
- **An address cut in two.** After each call the padding gets its old bytes again; where an address lay over a number and its padding, half of it was left and
  compared as a number (three functions of drivers/base/core). An address of the image or the stack stays whole now.
- **An address off a word.** A block whose size is no multiple of eight begins off a word, and an address at its beginning was read as parts of two words. Such
  a block's words are counted from its beginning; fewer than eight bytes are never taken for an address (a random tail of four was, once).
- **A register that nobody set.** arch/x86/kernel/io_delay writes to the delay's port with an instruction whose text names no operand: the byte is whatever the register
  holds, and C says nothing of it. For ports 80 and ed as the instruction's constant the write is compared, its byte is not.
- **An address at an odd byte.** The descriptor of arch/x86/kernel/idt is packed: its address begins at byte 2 and was read as parts of two words; the same table's address
  goes out as a number, once as the physical one. All 11 functions "differed". A small variable whose size is no multiple of eight is searched for addresses byte by byte
  now, and a number that is where a named variable begins, or its physical address, is said by the variable's name.
- **A subtraction C does not define.** kernel/time/ntp and mm/show_mem take an element's index by subtracting its table's address, and the harness drew elements outside
  every table: gcc multiplies by an inverse, rustc divides, and both are right. Two rules of `world.tsv` (`own`, `up`) draw such an element inside its table.
- **The last variable of a side's data.** An import that gets a scalar's address may write there; the harness asked for eight bytes of room first. A one-byte flag of
  drivers/tty/serial/8250/8250_platform lay less than eight bytes before the end of C's data and not of Rust's, so one side's import wrote, the other's did not, and the
  next draw differed. The scalar's own size is asked for now.
- **A string's length nobody wants** is a load too, and gcc leaves it out (fs/anon_inodes: `strlen` of a null name, whose only user is an empty inline function in this configuration;
  Rust calls it and faults). The object that keeps loads folded it as well. A second one, in which the string functions are calls, is asked when the first shows nothing;
  the excuse is as before: the same call must fault at the same address, after the same calls out.
- **Tables the linker bounds.** kernel/extable subtracts a table's start from its end; the harness had put the two 320 bytes apart, no multiple of an element's 12, and
  gcc's multiplication by an inverse and Rust's division part there. An end lies a whole number of elements after its start now. `var NAME all` draws every element of such a table
  (arch/x86/kernel/apic/probe_64, which had no verdict).
- **What a register holds after a load that faulted** (mm/maccess: C and Rust both store it): each compiler's own choice; zero on both sides now. The flags of an
  exception table's entry that clear a register are obeyed too.
- **A comparison of memory** may read all its bytes; the reference's own stops at the first that differs. Rust's code read three at once over a page's end
  (arch/x86/kernel/static_call). The harness's comparison, which reads every byte, stands in its place on both sides, but for lib/string itself.
- **A variable's address cut to 32 bits** as a function's result (kernel/irq/irqdesc) is said by the variable's name.
- **Stepping over a load** gcc leaves out (`KH_STEP`) knew addresses nobody has mapped; it knows the arena's closed pages now (mm/backing-dev).
- **A device's registers** (arch/x86/kernel/hpet: a null pointer until the start maps them): `table UNIT VARIABLE bytes N` in world.tsv gives them N drawn bytes, in three cases of four.
- **Rules**: the private structure of fs/ramfs/inode; the shifts of arch/x86/kernel/cpu/topology's domains (15 at most) and its APIC numbers (the maps have a bit for 32768).
- **No bytes of a text.** fs/d_path copies the last nought bytes of a string constant, from its end; the harness printed what each image has behind it.
- **An entry of a tree** (`xas_find` and its like) is an untyped address in C; the harness gave any buffer, and lib/iov_iter took a page's number from it. `gives NAME STRUCTURE`
  in world.tsv says what lies there; one time in six it is a number with its lowest bit set, as the trees keep them.
- **Every call ran as if in an NMI** (until 2026-12-27, 07:18 UTC). The preempt count is 64 bits wide in 7.3.11, the inverse of `reschedule` its highest bit; the harness began every
  case with 0x80000000, which says "in an NMI" there. gcc's object and Rust's saw the same number, so no verdict was wrong, but a function that asks whether it is in an interrupt went one way
  alone: `__get_vm_area_node` stood as held with 2 of its 11 blocks entered, and a fault planted behind them was missed. A planted fault that was not found showed it. The count is right now, and in
  one case of six it says that a soft or a hard interrupt is served (the rule `count` in world.tsv). Which units were judged again: below, "Where it stands".
- **What c2r adds to a static function's parameters** (the size of an object its caller gave, `c2r_osN_T`) was handed over as whatever its register held: C's answer for a size nobody knows now.
- **A structure returned through the caller's memory** was compared by its place on the stack (arch/x86/kernel/cpu/microcode/intel).
- **Arrays without a name** have a number in gcc's object and the name of what they stand in in c2r's: pointers to them differed in drivers/input/mouse/synaptics, all 56 functions.
- **A variable the other way round** (arch/x86/kernel/cpu/microcode/amd). A static that begins as 1 and only ever gets 0 is a truth value to LLVM, "was it written?", which begins as 0:
  the bytes differ, the meaning does not. Where the text gives the first value gcc's object has and Rust's object has 0, the variable is counted as not compared (`turned`); what the functions
  make of it is compared as before.
- **Rules**: a number that indexes a table nobody checks (`below N`, the console in front); addresses of 16-bit cells are even (the regions drivers/tty/vt/vt draws).
- **The processor's own random numbers** (`rdrand`, `rdseed`) went to the host's CPU: 15 functions of drivers/char/random differed, each run anew. They are answered from the case now, one time in
  eight with none.
- **A copy of a page's structure** (mm/util's snapshot of a page) was handed over as a page: its place is no page's, and a page's number is a difference divided exactly.
- **An address printed as text** (`0x` and the number) goes by its name, as everywhere else.
- **A kernel function or variable named `alloc_`** had no name: LLVM's own constants are named so, followed by 32 digits.
- **The excuse of a constant only gcc knows** compared the two images' names by their numbers, which differ when one image has more names: it refused where it had to excuse.
- **An index nobody checks** (I/O APIC number, node, register of a sample): `param UNIT * NAME range A B` in world.tsv gives it for every function of a unit.
- Not comparable, by name: mm/mm_init's page of the unit's own zero page (`init_zero_page_pfn` and the two that call it: its place in the image is each side's own); mm/page_alloc's address of a variable
  that has no size (`zone_pcp_init`). Void, by name: mm/memblock's `memblock_end_of_DRAM` with an empty table, which reads the element before the first. The harness prints them as differing.
- **The vector registers** held what the runner had left there, and `fxsave` wrote it out (arch/x86/kernel/fpu/init): zeros now, before a call and after each call out.
- **The bases of fs and gs** (`rdfsbase` and its like, `swapgs`) were the host's own: the case's now. A read of a debug register is not logged: the kernel's asm for it is not volatile, so its
  place among other instructions is each compiler's.
- **An address where a page's structure is asked** (`*_to_page`) was at times an error number, which those imports never give.
- **A bit's number past its word** (kernel/unwind/deferred), a truth value other than 0 and 1 in data without a type (kernel/events/core): rules in world.tsv.
- **A unit that is a list of included files** (kernel/sched/build_policy and build_utility, 328 functions in the image) was taken for a unit without functions; `run-kh table` showed it.
- **A function gcc leaves out** (no caller in this configuration) names imports the reference's object does not have: they had no type, and 34 functions of 14 units were void for it. The opened
  object's imports are asked for their types too.
- **An answer that is an address of the unit's own table** (kernel/sched's classes) was printed as a number, each image's own: six functions of build_policy differed by it. It goes by name now.
- **An exported function that differs only inside the opened object** was counted as held: its state was read from its own object's cases alone. Found on 27 December when 24 units ran again; over all rows
  three functions were so (`arch_setup_zero_pages`, `mm_core_init`, `hrtimer_nanosleep`), and until then the pages said 3 functions differ where 6 do. The control: a difference in either object.

## Faults that passed, read one by one (2026-12-27)

Large units, up to 24 planted faults each, 120 cases a function and four times as many for what passed. `results/kh/mutants.tsv` has the verdicts. The faults that passed on a line that was
run were read:

- Seven change nothing (`harness/gen/equal.tsv`, each with its reason), and one lies in a function that is not held (`kthreadd` never ends).
- **Memory drawn blank.** The nodes of a list stood in zeros, so an address computed from a node read a zero either way (`fwnode_links_check_suppliers`, `sync_global_pgds_l4`); a node of a
  hash chain was never in one (`do_one_tree`); an array of pointers was shorter than its count (`destruct_tty_driver`); a tree of mounts had no second level (`count_mounts`).
- **A value never drawn.** A name that begins with a dot (`hash_name`), an error number past 128 (`link_path_walk`), a highest leaf of exactly the one asked for (`get_cpu_cap`),
  a name whose length is its own (`vfs_lookup_open`).
- **A writer that writes nothing**: a call through a pointer left the text it is handed as it was (`statmount_sb_source`).
- **Two or three values that must meet** (`may_open`: three flags; `uart_configure_port`: a flow control and a modem line; `populate_pud`: a range of just two steps, and one of none).
- **A state built outside the function**: page tables of the kernel (`set_memory_np`), the CPU's capabilities (`apic_needs_pit`), a path's walk before its last step (`path_mount`,
  `__se_sys_symlinkat`).

Drawn since: what holds a list's node has numbers and addresses near it in half of the draws; `kids` in world.tsv makes a list of real structures with their pointer back; a node of a hash chain
is in one, one time in four; a name (`qstr`) has its own length; paths of dots and slashes; error numbers up to 4,095; leaves just above the one asked for; a text's writer moves its end.

**What "held" is worth, in one number.** Of the planted faults that changed something and whose line was run, the old draws found 134 and missed 20; the new ones found 143 and miss 16 (`kthreadd`'s, not a
held function's, left out). Of the 20: 8 are found now (`get_cpu_cap`, `fwnode_links_check_suppliers`, `uart_configure_port`, `destruct_tty_driver`, `do_one_tree`, `hash_name`, `count_mounts`,
`statmount_sb_source`), one's line is no longer run, 10 still pass, and one (arch/x86/mm/init_64) was not drawn again, since that unit's sample changed. Six are new: four of them of init_64's new sample.
What still passes are values that must meet, an error that comes first on every draw (`do_open`, `vfs_lookup_open`), and state from outside the function. They ask for inputs made from a path's
conditions together, which is not built.

## Void functions: what they lacked

Thirteen functions were void after the first round. With rules in `world.tsv` for what a parameter really is (`as STRUCTURE`, `chain`, `alone`,
`mask`, `bytes N`) and more objects a case, eleven are now judged. The three of serial_core lacked what two untyped words hold
(`unit` rules since). The last lacked **pages**.

**Pages** (since 13:30 UTC): the kernel finds a page's structure from an address and the reverse by arithmetic on two bases. Both are constants of the
runner's now: `page_offset_base` is its arena, `vmemmap_base` a region that holds a structure of 64 bytes for every page of the arena. A drawn `struct page`
(`folio`, `slab`, `ptdesc`) stands at the place of a page taken for it; half the raw buffers have a drawn structure at theirs (one of zeros is a free
page's). What a call writes there is compared with the rest of the memory. mm/page_frag_cache is held whole with it, and kernel/events/ring_buffer's
rb_free_aux_page. Twelve faults planted in
mm/page_frag_cache (400 cases a function): 7 found, one of them in the page's own encoding, 2 not Rust, 1 not reached, and 2 pass, both behind an equality
the draws rarely meet (a page's count equal to a stored bias; a size equal to a whole page). Not covered: a structure written for an address outside every object of the case, and memory sections (`pfn_valid`'s tables are drawn).

Two more causes, found in fs/namespace: a unit's own table of lists is null until its start makes it (`table` in world.tsv gives it one head and up to
three of the structure it holds); and a chain of pointers longer than the draw's depth ends in null (what faults on every draw is
drawn once more, its pointers six deep). A table whose address the kernel patches
into the code at its start (fs/dcache's lookups) is patched into both objects the same way, with the runner's address and a shift of 31.

**The local APIC.** Its registers lie at a fixed address in the kernel's half, which no process can have: a 32-bit load, store or exchange there faulted
in C on every draw. The runner tells it now, by the register's offset and the word, and answers a load from the case's own draw, as it does a port.
Seven functions of arch/x86/kernel/apic/ipi got a verdict from it (12 of 12 held).

**A far jump** through memory (arch/x86/kernel/reboot, into real mode) ends the call, as an import that never returns does; what is compared is the
jump's place and the word handed to it. Not compared: what the machine does afterwards.

## Where it stands (2026-12-28)

The texts are those of the kernel with every C file of its own in Rust (`b-one`), byte for byte. The counts are written by `bin/numbers` into `plan/STATUS.md`, "The numbers in full", from `results/kh/units.tsv` (a row a
unit), `table.tsv` (of the image's Rust functions: entered by the boot, held here, both, neither, and why neither), `neither.tsv` and `thin.tsv` (held with less than half of the blocks entered).
**The number to quote is "held with every block entered", beside "held".**

**The kernel was made anew** (27 December): 24 units have another text there. Of their 2,839 functions 440 ran on it (27 December, 20:49 to 21:26 UTC): 49 newly in the Rust, 264 with another
text, 122 that reach a changed function of a header, 5 without a row before. 423 are held, 236 of them with every block entered, 17 are void, none differs. The others keep the rows of the same text
in the kernel before, and the other 501 units' texts did not change.

- **One harness.** All 525 units with a function to call ran twice; the second round, on the harness of 27 and 28 December, ended on 28 December, 09:42 UTC: the 96 largest and the other 429, and
  each with its own integers drawn (`own.tsv`). Of 16,533 functions, a header's among them, 16,233 are held, 11,853 with every block entered and 772 thin; 294 are void, 6 differ. boot/startup's gdt_idt and
  map_kernel and kernel/irq_64 are in, in their print of 27 December.
- **What differs, by name, six functions; none is a fault of the translation**: memblock's end of memory with an empty table (C reads the element before the first); mm_init's page of zeros, in
  `init_zero_page_pfn`, `arch_setup_zero_pages` and `mm_core_init` (its place in the image is each side's own); `hrtimer_nanosleep`, whose timer on the stack holds its own address as a number, and the
  two stacks are laid out differently; tty_ioctl's control characters that make, by chance, a number that is an address of the image.
- **c2r's own support** (a guard's release, 1,255 of 1,303) stands in one function each, and is judged in it: 389 in a function held with every block entered, 659 in one with half or more, 173 in a
  thin one, 34 in one that is void or a header's. The other 48 are wrappers of a call and `null_call`.
- **What stands before the blocks not entered** (19 units looked at, 2,464 blocks): 1,697 lie behind another such block; of the 767 first ones 293 ask for a value held in a register, 169 for a
  variable of the unit or the kernel, 160 for a call's answer, 142 for a member of a structure, 3 for something else.
- The bigger the unit, the fewer the cases (120 a function; `cases` in its row).

## The units of the 23-unit build (r15)

Its own texts, byte for byte, 2026-12-26: 20 of the 23 units judged, 920 functions: 897 held, 12 held without ever returning, 11 void, none differs. No
verdict: lib/ctype (no function), gdt_idt (privileged: gcc's object faults on every input), setup (its imports' addresses lie too far apart for the
link). init/main and serial_core ran on fewer cases (60 and 80 a function). The two panic and printk rows are of after the stub's cure.

## Which head a row was judged at

The `c2r` column names it. Of the changes between the first and the last c2r named there, only a few shapes change what a text means: a volatile store by
index and a volatile `_Bool` store with a double conversion (searched in all 539 units: none), an asm operand both read and written
whose input holds a call or a block (searched here over the judged units, with a planted control: none), and a stored union with a gap (that fault lived
between two of these states; no row is of such a text). So no older row was judged again, but for kernel/panic (the stub) and serial_core. The two faults of a scope around a statement and of a
label at a block's end were not tried on real units.

## Alpine's kernel (from 2026-12-28)

`KH_REF=alp` judges the kernel with 2,227 of Alpine's 2,229 units in Rust (`alp-8`). Six boots and the programs written for them enter 21,822 of its 49,677 watched
Rust functions; 27,855 have never run, and 264 units not at all. `run -u` calls those alone, 300 cases a function (120 in the largest units), the units that no start enters first,
then those that ask no device. The counts are in `results/kh/alp/never.tsv`, by unit, and `functions.tsv`, by function, both written by `bin/run-kh never -r`.
513 of the 27,855 are system calls that are not there (kernel/sys_ni), 876 are c2r's own (its runtime and the checks it was asked for); both are counted apart.

What this kernel asked of the harness:

- **A class "a size check ours lacks".** gcc's object ends in the kernel's own stop for a buffer too small, the Rust goes on. It is counted by unit and function, never as held; each time the
  row says whether the build's record (`results/k4/alp-8.lost.tsv`) has the lost check. One without a row there is read at once.
- **A warning goes on.** The trap of a WARN is said with its file, line, flags and text, and the call goes on behind it, as in the kernel. A trap that is in no table of the
  kernel's is gcc's own, set where C defines nothing: such an input is void.
- **Functions of a header** whose code stands in the unit are the unit's here: no other unit has that code.
- **Proofs in one go.** An excuse still asks for its proof in the very call, but the checked object now runs the whole file of cases once, not one process a case. After five
  proofs of one cause for one function the others of that cause are counted without a process each.
- **One more proof, `laid`**: a table's address with an index of its end is an address of whatever lies behind it. gcc's object runs again with other bytes laid there; if it then answers
  otherwise, C left the table.
- **What was drawn for an answer leaves no trace.** One side may make a call twice that the other joins; the numbers drawn afterwards must not know.
- **And one: a pointer between elements.** C takes the difference of two pointers for a multiple of the element's size and divides by a multiplication that is right for multiples alone. The same Rust
  text with that multiplication in place of its division is built and asked: if it answers as gcc's object does, the drawn pointer lay between two elements, where C defines nothing.
- **A comparison's sign.** C promises the sign of a comparison of memory and not its number; Rust's compiler compares eight bytes in place and answers -1, 0 or 1. Where a function hands that answer on,
  `world.tsv` says so (`param UNIT FUNCTION return sign`), by name; every other answer is compared as a whole.
- **A structure that lies in a larger one is never drawn as an array's element**: its functions step out to the larger one, and beside an element stands another element.
- **From alp-8 to alp-9** 35 units have another text. They are judged on the new one; a function held on a text that did not change stays held. The scheduler's core, 355 functions no start enters, is new
  among the Rust units, so the whole is 27,697 functions (alp-8's list had 27,855, and programs' and later boots' entries are counted apart).
- **A function that a program enters meanwhile** (the tables of the programs written for that, `results/k4/alp-8.*.tsv`, are read before each round) isn't called any more and is counted under the program.

- **What follows a format is compared** (since 15:00 UTC on 28 December). Until then a call of a function with an open list of arguments was compared by its named ones; only printk's texts
  were written out. A planted fault found it (`drivers/pps/kapi`: a word of the text chosen the wrong way round passed). The format now says how many follow and of what size. Of 13,098 functions
  held by then 1,573, in 379 units, make such a call themselves; those are judged once more.
- **A call that writes over the runner itself** ended its whole part before. The case is now left out on the side that did it: both sides, and it is void; Rust alone, and it is a difference.
  Three of one function, and the function is called no more on that side.
- **One fault is C's own.** `call_on_stack` changes the stack's pointer and then moves its operands into place; an operand that gcc keeps in that very register is lost. In the object made for calling
  static functions gcc chose so for `page_fault_oops`, and the overflow's handler gets a wrong address; in the kernel's own object it chose another register. The Rust is right in both.

- **Bytes of padding have a class of their own.** A difference that lies only in bytes no member has is `padding` in the tables, not `DIFFERS`, and never held. In memory of a known type the harness sees
  that itself; for a block of the heap `harness/gen/padding.tsv` names the function, the structure, the bytes, and where they go next as far as the file shows. The first:
  `nf_queue`, where a structure copied as a member of a literal brings its own padding along and gcc's object has zeros.
- Where padding was passed by until 28 December: "What it cannot say", above.

**Its controls.** The record holds 41 units with up to 22 planted faults each, on 28 December, 300 cases a function (`results/kh/alp/mutants.tsv`; the harness changed while it was made). Of 520 planted: 308
found, 41 passed though their line ran, 51 on lines no input reached, 43 the same machine code, 77 no valid Rust. So of the faults that could be seen and were run, 88 in 100 are found.
An earlier version of this page said 550 planted in 44 units, 320 found, 49 passed. It counted two units twice, `lib/math/int_log` and `lib/net_utils`: once by an older harness and once by the newer one. It also counted a unit in
which no fault was planted. The record is right. What passed and
was read: texts of a form that drawing never hits (`mac_pton` 6 in the older harness, none in the newer one; `find_cpio_data` 5, `scsi_partsize` 4: an address of a network card, an archive's header, a table of partitions); two arguments that
must be one address (`mpi_mul` 4); a length on its exact edge (zstd 4, `memcpy_sglist`); numbers cut to eight bits that never were longer (3); fields of a warning's record without a meaning here (3).
A fault passed in `pps_echo_client_default` showed that what follows a format wasn't compared. The others were not read.

**What makes a function thin.** Thin is a held function of whose blocks less than half were entered. Of 785 such functions on the afternoon of 28 December, 313 lost more than half of their inputs because
C itself faults on them (numbers and addresses that no caller would hand over: tables of a compressor, a request with no queue), 78 got no further than their second block (a first question about a device
or a state that only a start makes), and in 394 the inputs were sound and the conditions behind the first few never met. More cases help the third kind a little, the first hardly, the second not at all.

## Decisions not ruled by the user

1. A fault of gcc's object makes the input void, not a refusal of the unit.
2. The harness compiles the Rust with the ladder's options and no other (`bin/rust-sysroot`), `-Zmerge-functions=disabled` among them since
   2026-12-26: two equal functions keep two addresses, so a pointer to one can be told by name.
3. Static functions are judged through entries in recompiled objects.
4. Statics inside functions are compared by name only: C's symbols do not say which function's `NAME.7` is.
5. A function no boot runs whose unit's row has no difference, nothing absent and nothing untyped is `held, not run` in the ladder's table, its
   blocks beside it; it is weaker than a boot, since the inputs are drawn and not the kernel's.
6. A delay is compared by its length, whichever of the kernel's three delay functions it went through.
7. The excuses: a Rust fault or difference is counted apart, not as a difference, where a proof made from C's own text shows that C defines nothing there or that only the compiler knew more: past an
   array, a load gcc leaves out, a constant gcc knows, a division nobody needs, a misaligned address, a pointer between elements. Each asks for its proof in that very call.
8. The new draws of 27 December (lists, names, hash chains) are in for all units judged since; the older rows stay as they are until their turn.
9. A line behind many conditions is reached by luck; inputs made for one path together are not built.
10. On Alpine's kernel only functions that no start enters are called; the others have a boot's word.
11. Functions of a header are counted with the unit whose object holds their code.
12. After five proofs of one cause in one function, further cases of that cause are counted without a proof of their own.
13. A WARN goes on, as the kernel does; gcc's own trap makes the input void.
14. Differences excused by reading alone, with no automatic proof, are listed by name in this page and stay in the column `differ`: `xen_remap_memory` and
    `xen_do_set_identity_and_remap_chunk` (the unit's own page as a number), `bpf_jit_get_func_addr` (a function's address with a drawn number added), `mtrr_calc_range_state` (a stand-in for
    `add_range_with_merge` answers with more ranges than the table has, and both sides print what lies behind it), `page_fault_oops` (gcc's: see below).
15. On Alpine's kernel 150 cases a function instead of 300 since noon of 28 December (120 in units of more than 100 functions): twice the functions in the same time, each with fewer inputs. The thin
    ones are drawn again with 1,000 (`bin/run-kh again`) as time allows.
16. Where a function hands on what a comparison of memory answered, the sign alone is compared.
17. Three differences without an excuse end the proofs for a function; after forty differing calls that were each looked at, the next are counted as `not looked at` beside it and don't change its state.
18. A call that ends on lent memory is no plain `held`: a function all of whose calls that ended did so in such a case has a state of its own, `on lent memory` (in `ends.tsv` `held on lent memory`), with its number in the summary.
19. A function that gcc's object has only in its callers has its end in theirs, when all of them are held or entered.
20. A static call that begins with no function is an import, also where a kernel would never make it: its key and its function are drawn apart.
21. **Decided on 29 December 2026:** an earlier test of the harness counts for a function whose own object code is the same as in the kernel tested before, also when a function that it calls has changed. The changed ones are tested again themselves, and `ends.tsv` says in its last column which ends rest on an earlier test, start or program, of which kernel. (Starts and programs of an older kernel are counted by the same rule.) With other code the entry counts for nothing.

## Every function of Alpine's kernel, and its end

`bin/run-kh ends -r` writes `results/kh/alp/ends.tsv`: a row for each of 32,103 functions of `alp-11`'s Rust with its end, those that none of its own six boots enters (59 names of system calls that aren't there apart). On 29 December, 13:43 UTC (`alp-10`'s tables, of 10:58 UTC, stand in `results/kh/alp/alp-10/`):

| end | functions |
|---|---|
| held | 14,384 |
| held and entered by a program | 1,502 |
| held on lent memory alone: the call came to its end only because a page was lent wherever it reached | 318 |
| entered by a program (`init/net`, `init/devs`, `init/deep`) in `alp-8`, with the same object code in `alp-11`; not held | 10,202 |
| entered by a start of an older kernel, with the same object code in `alp-11` | 4,101 |
| c2r's own | 951 |
| neither | 645 |

**8,014 of the 16,204 held functions rest on a test of an older kernel** (6,749 alp-8, 675 alp-10, 590 alp-9): their object code is the same, and in 404 of them a function that they call has other code, which has its own row. The last column of `ends.tsv` names the first kernel with the text that was tested; the text is in `code.tsv`.
The other 8,190 were tested on the very text that `alp-11` has. The entries of programs and older starts all rest on `alp-8` or `alp-10`, 1,027 of them with a changed callee.

The 645 by cause:

| cause | functions |
|---|---|
| void: gcc's object faults on every input, or the drawn memory is full | 403 |
| gcc has it in its callers, all of them held or entered | 205 |
| the same, but not all callers held or entered | 4 |
| assembler text in the C file, which the translator copies as it stands | 21 |
| differs, read by hand, none c2r's (`harness/gen/read.tsv`) | 6 |
| a clean-up the translator made | 4 |
| lacks a size check, with its row in `results/k4/alp-11.lost.tsv` | 1 |
| gcc's object has it, the harness doesn't find it | 1 |

**What an older kernel says** is weighed by `bin/run-kh code`: it compares two objects function by function, the instructions, the relocations by name, and the contents of the constants without a name (`results/kh/alp/code.tsv`; `code control`: a byte turned in the code or in a constant must
be told). Of 4,585 functions that a start of `alp-8` enters and no boot of `alp-11`, 4,162 have the same code; of 12,898 that a program enters, 11,717. What has other code and no other end is tested on `alp-11`'s text.
Not compared: the line a panic would name, and the tables beside the code (warnings, exceptions, alternatives).
In the table as it stands `same object` says that the Rust text is one in both kernels, not that it was compiled with the same options: it was decided by the text's digest alone. Since 30 December a batch records the options'
digest beside the text's, and `same object` asks for both. Without the record it is `same text`, where every object kept of that text has one code of the function. The table's 13,465 rows were not decided again: `alp-8`, `alp-10` and `alp-11`
recorded no options, and the caches that are left hold hardened objects of the same texts beside theirs.

`harness/gen/places.tsv` says beside each what a boot would need. It is read from the units' names and places, not run: 578 a program or a word on the command line, 143 Xen, 91 a CPU of a kind, 90 two
processors or a word, 56 Hyper-V, 48 a device or a firmware's table, 45 an IOMMU, 35 an exception, 29 an ATA disk, 26 SEV or TDX, 17 EFI, 14 KVM's words, 12 a SCSI disk, 9 VMware, 2 FRED.

## What was written for them on 28 December (that day tried on a file of ours alone, `test/lent-test`; used on the kernel's units since, below)

- **Lent memory.** The drawing goes three structures deep, then a pointer is null, and a function that goes further faults on every case. In a case with this flag such a pointer gets an address of its
  own. The address says the type; what lies there is drawn when somebody first touches it, a function of the case and the address alone. So the two sides may ask in another order, or one may read more,
  and both find the same. A place counts in the comparison once it has changed. Asked for what is void after the two older draws, and by `again` for the thin ones. What it doesn't see: old bytes that
  the Rust alone leaves in the padding of such a place.
- **Counts below zero and above the whole**, for each function that asks c2r's runtime what is left of an object: half as many cases more, a number in four from the edges.
- **The padding of a structure on the stack that is handed out.** On a stack of old bytes, the structures that still have one in their padding are counted on each side; more in the Rust than gcc's
  object has with any byte that isn't zero is `padding`.
- **`noinstr` functions.** The reader of C didn't know the attribute's spelling without the last underscores. Every such function was missing, in the minimal kernel's runs too, where nothing said so.
- **The slow units.** All nine that never came to an end (`rcu/update`, `ipconfig`, `sysrq`, `neighbour`, `ndisc`, `vlan_core`, `efi`, `security`, `arp`; 117 functions) had built the objects that the proofs of an
  excuse need, so they had differences. Each differing call costs up to ten programs. That this is the whole reason is a guess. Three unexcused differences now end the proofs for a function; after forty
  calls looked at one by one, the next are counted as `not looked at` beside it. What differs there nobody has read yet: they come first.

## What the slow units had, and what was written on 29 December

None of the nine slow units has a fault of the translator's. The differences were the harness's own, of two kinds, and the proofs for them took the time.

- **A static function that the unit's C shim names** is exported under a name with the unit's digest. The harness took it for a function gcc doesn't have, so a pointer to it was another number on each
  side. Such a name is read as C wrote it now.
- **A static call that begins with no function** (the security hooks) is a trampoline that only returns, and its answer was whatever the register held. In a kernel the key beside such a call is off until
  it has a function. It is an import now: what it is given is compared, and its answer is drawn.

And two things that made functions void:

- **A null pointer in the unit's own variables.** What the unit's start allocates is null in the harness, and every function that follows it faults. On lent memory such a pointer gets a place, seven times
  in eight, also in arrays (the first 64) and in structures.
- **An untyped parameter that its function casts to a structure** points to one of those, where `world.tsv` says nothing else. It was one of up to sixty structures before.

A list made from the two builds' object code (`OLD/ID.run`, with `since -u`) says which functions of a unit printed anew run again.

## The runs on alp-10 (as planned; the first three lists are run, the fourth in part)

Its link comes first. A unit is run when its text isn't the one in `units.tsv` (`since`: then only the functions whose text changed), or when it is in one of these lists:

1. the nine slow units, alone, and read; `sock_reuseport` and `nf_queue`;
2. 337 units with a function that is void, not judged, or not found (they include the nine);
3. of the 421 units that call a function with an open list of arguments, 379 not judged again since it is compared; 299 of the 421 aren't in the second list;
4. 192 more units with thin functions, by `again`.

The fourth became a list of all void, thin and lent functions, 694 units with 2,197 functions on alp-11's texts, run on 29 December until three small units in a row brought nothing. 38 units were drawn again: of 195 void functions 26 are now held, 41 held on lent
memory, 5 thin and 123 still void; of 355 thin ones 94 are now held with more blocks, 89 on lent memory. None differs. The other 656 units keep what the first draws said.

828 units in all, before those with a new text. Runs of 6 GiB and 25 minutes each, 16 programs side by side at low priority. On 28 December 1,624 units took about nine hours; with the added draws a unit may cost twice as
much, so five to nine hours for the 828, of which two to four for the first two lists. An estimate, not measured.
