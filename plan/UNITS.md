# The units of vmlinux, and where each stands: the reference K0

Written by `bin/ladder table` from the records, never by hand; a line a unit: `results/k4/units-k0.tsv`.

541 C units (539 and the 2 position-independent ones of `arch/x86/boot/startup`): **341** boots, **31** held, not run, **169** linked, not run.

| batch | units | boots | held, not run | linked, not run |
|---|---|---|---|---|
| path | 23 | 21 |  | 2 |
| lib-1 | 37 | 30 | 4 | 3 |
| kernel-1 | 54 | 41 |  | 13 |
| mm-1 | 34 | 31 |  | 3 |
| drivers-1 | 28 | 21 |  | 7 |
| kernel-2 | 45 | 31 | 2 | 12 |
| drivers-2 | 29 | 26 | 1 | 2 |
| fs-1 | 31 | 29 |  | 2 |
| x86-1 | 33 | 17 | 5 | 11 |
| x86-2 | 50 | 38 | 2 | 10 |
| x86-3 | 37 | 25 |  | 12 |
| x86-4 | 33 | 21 |  | 12 |
| lib-2 | 41 |  | 16 | 25 |
| mm-2 | 21 |  |  | 21 |
| fs-2 | 20 | 1 |  | 19 |
| drivers-3 | 25 | 9 | 1 | 15 |



**boots**: every function in Rust, in an image whose every boot the judge passes, and a boot runs at least one of them. **in part**: some functions are whole in the C shim (gcc's). **linked, not run**: the same image, but no boot runs a function of the unit: its link is shown and nothing of its code; **held, not run**: the generated harness (`bin/run-kh`) then found each of its functions it could call equal to the C's, on the C blocks its cases reached (the table says how many). **compiles**: rustc and gcc take its Rust and its shim, and the object defines and names what the C object does. **refused**: c2r names what it does not print, and prints nothing of the unit until all its functions print.

## What a boot of the C kernel enters, by batch

Functions entered, and in how many units; a boot judges nothing else of a unit. The most in bold: that reference says most of the batch.

| batch | units | k0 | b2 | b3 | units no boot enters |
|---|---|---|---|---|---|
| path | 23 | 303 in 21 | **370** in 22 | 313 in 22 | 1 |
| lib-1 | 37 | 166 in 27 | **242** in 30 | 192 in 32 | 3 |
| kernel-1 | 54 | 284 in 40 | **562** in 46 | 482 in 49 | 4 |
| mm-1 | 34 | 340 in 31 | **620** in 34 | 517 in 34 | 0 |
| drivers-1 | 28 | 168 in 21 | **198** in 21 | 171 in 21 | 7 |
| kernel-2 | 45 | 400 in 29 | **526** in 32 | 443 in 32 | 13 |
| drivers-2 | 29 | 135 in 24 | **204** in 25 | 167 in 25 | 4 |
| fs-1 | 31 | 305 in 29 | **678** in 29 | 541 in 31 | 0 |
| x86-1 | 33 | 150 in 17 | **182** in 22 | 166 in 23 | 10 |
| x86-2 | 50 | 149 in 37 | **210** in 41 | 204 in 44 | 6 |
| x86-3 | 37 | 112 in 26 | **133** in 26 | 118 in 27 | 10 |
| x86-4 | 33 | 85 in 20 | **103** in 23 | 94 in 23 | 10 |
| lib-2 | 41 | 0 in 0 | 19 in 5 | **26** in 7 | 34 |
| mm-2 | 21 | 0 in 0 | **140** in 11 | 101 in 13 | 8 |
| fs-2 | 20 | 0 in 0 | **102** in 13 | 72 in 13 | 7 |
| drivers-3 | 25 | 21 in 9 | **22** in 9 | 19 in 9 | 16 |
