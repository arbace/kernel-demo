# The kernel's C units: how far each is

Written by `bin/board` at 2026-12-30 21:10 UTC from records alone (`plan/BOARD.md`); a line a unit: `board.tsv`.

**539 of 539 printed whole, 539 compiled, 539 booted, 318 compared** (rehearsals apart: 0 whole, 0 booted, 0 compared; 0 in part, 0 refused, 0 with no print).

The asm printer's cures: joined in Arbace at 51a2804eae.
Booted means: on a 7.3.11 reference, K0, B2 or B3, every recorded transcript passed by the judge. At 7.3.8, apart: 23 units. With Arbace's own objects instead of Rust: 541 units.
Besides the 539: 2 position-independent units of arch/x86/boot/startup.
Functions: 15821 in the C of the 539 (the map's count); 2973 of 12139 in the image run by a boot of the C kernel.

## By subsystem

| subsystem | units | printed whole | whole, rehearsal | in part | refused | no print | rustc | booted | booted, rehearsal | harness | compared | compared, rehearsal | compare differs |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| arch/x86 | 156 | 156 |  |  |  |  | 156 | 156 |  | 149 | 99 |  |  |
| drivers | 85 | 85 |  |  |  |  | 85 | 85 |  | 82 | 55 |  |  |
| fs | 51 | 51 |  |  |  |  | 51 | 51 |  | 51 | 29 |  |  |
| init | 6 | 6 |  |  |  |  | 6 | 6 |  | 5 | 4 |  |  |
| kernel | 98 | 98 |  |  |  |  | 98 | 98 |  | 98 | 70 |  |  |
| lib | 86 | 86 |  |  |  |  | 86 | 86 |  | 83 | 31 |  |  |
| mm | 55 | 55 |  |  |  |  | 55 | 55 |  | 53 | 30 |  |  |
| security | 2 | 2 |  |  |  |  | 2 | 2 |  | 2 |  |  |  |
| **all** | 539 | 539 |  |  |  |  | 539 | 539 |  | 523 | 318 |  |  |

## By batch

| batch | units | printed whole | whole, rehearsal | in part | refused | no print | rustc | booted | booted, rehearsal | harness | compared | compared, rehearsal | compare differs |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| path | 21 | 21 |  |  |  |  | 21 | 21 |  | 20 | 19 |  |  |
| kernel-1 | 54 | 54 |  |  |  |  | 54 | 54 |  | 53 | 39 |  |  |
| x86-4 | 33 | 33 |  |  |  |  | 33 | 33 |  | 32 | 19 |  |  |
| x86-1 | 33 | 33 |  |  |  |  | 33 | 33 |  | 31 | 17 |  |  |
| x86-2 | 50 | 50 |  |  |  |  | 50 | 50 |  | 49 | 34 |  |  |
| x86-3 | 37 | 37 |  |  |  |  | 37 | 37 |  | 34 | 26 |  |  |
| kernel-2 | 45 | 45 |  |  |  |  | 45 | 45 |  | 45 | 28 |  |  |
| mm-1 | 34 | 34 |  |  |  |  | 34 | 34 |  | 34 | 30 |  |  |
| mm-2 | 21 | 21 |  |  |  |  | 21 | 21 |  | 19 |  |  |  |
| fs-1 | 31 | 31 |  |  |  |  | 31 | 31 |  | 31 | 29 |  |  |
| fs-2 | 20 | 20 |  |  |  |  | 20 | 20 |  | 20 |  |  |  |
| lib-1 | 37 | 37 |  |  |  |  | 37 | 37 |  | 37 | 25 |  |  |
| lib-2 | 41 | 41 |  |  |  |  | 41 | 41 |  | 39 |  |  |  |
| drivers-2 | 29 | 29 |  |  |  |  | 29 | 29 |  | 27 | 23 |  |  |
| drivers-1 | 28 | 28 |  |  |  |  | 28 | 28 |  | 27 | 20 |  |  |
| drivers-3 | 25 | 25 |  |  |  |  | 25 | 25 |  | 25 | 9 |  |  |
| **all** | 539 | 539 |  |  |  |  | 539 | 539 |  | 523 | 318 |  |  |

## Compare runs that differ

A run with differences may be an experiment in a scratch; `bin/board --paths` names the runs.

none

## What refuses (units, by the newest print)

nothing

## Records that disagree

- kernel__time__hrtimer: the harness finds 1 of 79 functions different (results/kh/units.tsv), and a boot with the unit passes (pass c-one)
- mm__mm_init: the harness finds 3 of 59 functions different (results/kh/units.tsv), and a boot with the unit passes (pass c-one)
- mm__memblock: the harness finds 1 of 93 functions different (results/kh/units.tsv), and a boot with the unit passes (pass c-one)
- drivers__tty__tty_ioctl: the harness finds 1 of 28 functions different (results/kh/units.tsv), and a boot with the unit passes (pass c-one)

## One c2r commit, a Rust text for each configuration

The configurations give these units different preprocessed C (`ref/units-*.tsv`); each text is named by the first digits of its SHA-256.

- arch__x86__boot__startup__gdt_idt: c2r 925b2495c7: b4: dd5a57a0c579 (results/k4/b4-773.tsv); k0: 849c04f7048a (results/k4/b-one.tsv)
