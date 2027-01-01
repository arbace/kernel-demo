# A keyboard and a mouse

Twelve units under `drivers/input` are entered by no boot of K0, B2 or B3 (`plan/unreached-117.tsv`): the reference machine had no keyboard and no mouse. This boot gives B3's kernel
both, and a program that uses them. Every choice below is **not ruled**.

- **The device** (`vmm/i8042.go`, `bin/kdvmm -ps2 SCRIPT`): an 8042 at the ports 0x60 and 0x64, a keyboard of the scan code set 2, a plain mouse of three buttons. Without `-ps2` the ports
  read as before, so every earlier record stands. `vmm/i8042_test.go` asks it by hand.
- **The script** (`init/input.ps2`; the steps are described at `parsePS2`): `after TEXT` waits for a line of the transcript, then `key`, `type`, `press`, `release`, `bytes`, `move`, `hold`, `let`.
  Nothing hangs on time. The monitor says at the end how many events it gave, how many nobody took, and the lights, rate and resolution that the drivers set last.
- **The program** (`init/input.c`): the ports and devices in /sys with their capabilities; keys read as text from the first virtual terminal; the mouse's reports counted by its
  interrupts (this kernel has no evdev that would show them); lights, rate, resolution, both devices inhibited; nine makers' protocols tried by name; both devices taken from their drivers and given back.
- **The record** (`bin/ref-input boot`, `ref/input/`): three boots of 183 lines, 177 byte for byte, 6 in classes. `bin/ref-input controls`: 16 of 16. One key of the script
  changed fails at the word read; a machine without the devices fails; so do a device's line lost, moved or numbered twice, and an event that nobody took.
- **What it enters** (`bin/ref-input entered`): 11 of the 12 units, from one function (input-compat, ff-core, input-poller, byd, focaltech, logips2pp, trackpoint) to ten (libps2). The twelfth,
  `vivaldi-fmap.c`, has one function, for a row of keys that firmware describes: a plain keyboard never calls it. It is the harness's.

**The judge's one liberty.** The kernel probes both devices in a thread of its own while it starts, so their first lines stand at another place at each boot and their numbers differ. The
judge puts those lines, sorted, before the program's first and masks the numbers after checking that none comes twice (`bin/lib/input_boot.py`). Once the program runs, their place counts.

**Not there**: a mutant kernel (the kernel is B3's, whose mutant is elsewhere); the scan code sets 1 and 3 (the keyboard takes their number and goes on in set 2); the same device in Arbace's x86-64 machine
(about 300 lines there), without which `bin/reach` and `bin/compare` don't see this boot.

## A clock that stands still

`bin/kdvmm -rtc` (`vmm/rtc.go`) adds the least part of an MC146818 at the ports 0x70 and 0x71: always 2026-12-06 12:00:00 UTC, no alarm, no interrupt. With `no-kvmclock` B3's kernel reads its time there and
enters `drivers/rtc/lib.c`, `drivers/rtc/rtc-mc146818-lib.c` and `lib/bcd.c`, which no recorded boot does. Without kvm-clock the kernel measures the processor against the timer chip and fails here, and then about
half the boots stand still in `calibrate_delay`, with this clock or without; `tsc_early_khz=2500000` on the command line gave 8 of 8. Nothing is recorded with it yet.
