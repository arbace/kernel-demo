# Arbace's own x86-64 machine

`x86m` is a program of Arbace that behaves as a PC with one x86-64 processor: it reads the kernel's instructions one by one and does what each says. It needs no `/dev/kvm` and runs on
other processors too. The demo uses it for two things: to boot a kernel without the host's processor, and to watch a kernel from inside, which is how `bin/compare` works (`plan/COMPARE.md`).
It counts time in instructions, so every run of one image is the same, byte for byte.

Its description is Arbace's `doc/asm/KERNEL-EMU-SURVEY.md`, in the commit that `plan/RUN.md` names ("Which Arbace").

## Run it

    bin/emulate k0 - .tmp/k0.txt         # the reference's vmlinux, judged against the boot recorded under KVM
    bin/emulate b2 - .tmp/b2.txt

| kernel | instructions | the whole command | judged |
|---|---|---|---|
| `k0` | 20,390,642 | 2.2 s | 122 of 129 lines byte for byte, 7 in classes: the same as a second boot under KVM |
| `b2` | 40,584,342 | 4.3 s | 174 of 189, 15 in classes: the same |

Both were run on 2026-12-26 for this page, with an already built machine. `ARBACE` must name a checkout that has it. With `+` in place of `-` the bzImage is booted, which unpacks itself first: half a minute.

## Alpine's kernel on it

`bin/emulate-alpine` boots Alpine's whole configuration in C, from its bzImage, with Alpine's busybox and OpenRC, to the halt: 2,540,673,028 instructions, about four minutes. Two runs are equal, and
the transcript is judged against KVM's: the kernel's 214 lines and the programs' 72 in the same order each, three lines of a kernel thread wherever they fall, two numbers left out (`results/alpine/x86m.edn`).

## How it is held to a real processor

- **In lockstep** (`bin/repr-asm x86m lockstep`, in Arbace): the machine and the host's processor under KVM run the same kernel, and all registers are compared after every instruction. `k0` and `b2` are equal from their start to
  their end (6 and 18 minutes). Of a bzImage only the beginning and the end of the unpacking were compared.
- **x87**, the old floating-point instructions: 401 of them on 8,020,000 drawn cases, no difference.
- **Small kernels of our own** (`bin/repr-asm x86m-check`), each with a known answer.
- **Planted faults**: of 30, 29 were found; the one that was not led to a stricter rule.

These numbers are from the document named above; only the transcripts and `results/alpine/` are records of this repository.

## What it is not

- One processor. No races, no second core.
- No PCI, no network card, no keyboard. A serial line, a virtio disk, the clocks a boot needs.
- The processor it claims to be is an AMD EPYC with some features hidden: without AVX and AES for Alpine's kernel. Code that asks for them does not run here.
- Not a measure of speed: it does about ten million instructions a second.
