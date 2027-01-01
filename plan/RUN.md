# Running it

What can be repeated from this repository, what each command needs and how long it takes. The kernels with units in Rust are made by `bin/ladder batch`, Alpine's whole by `bin/shared-print` (`plan/CRATE.md`); nobody has tried that on another machine than the one that made the records.

## The smallest boot, from the pins alone

It is the minimal kernel in C, the reference that everything else is held to: no program, no disk, 129 lines on a serial line, 0.35 s. On Alpine Linux edge, amd64, with `/dev/kvm`:

1. Three checkouts side by side: this one, `arbace` (https://github.com/arbace/arbace) and `tamago-go`, TamaGo's Go 1.27.1 built (https://github.com/usbarmory/tamago-go).
   Step 4 looks for Go at `../tamago-go/bin/go`; `KERNEL_DEMO_GO` names another place.
2. The packages of `pin/toolchain.edn`, at exactly those versions. Its names are written as `apk list` writes them; `apk add` wants `flex=2.6.4-r8` for `flex-2.6.4-r8`.
   Besides these, which the pin doesn't name: `bash python3 git curl patch coreutils diffutils findutils tar linux-headers`. The recorded builds were made with them; busybox's own commands in their place were not tried.
3. gcc 15.2.0, unpacked beside the system's and not installed: in `arbace`, `bin/repr-c gcc fetch`. It downloads the packages, checks each by its digest and unpacks them.
4. Here, `bin/demo all`: it fetches Linux by its digest, builds it, boots it twice, holds both boots to `ref/boot-k0.txt`, builds and boots the controls that must fail, and runs every judge.

**Disk:** about 3 GB, in `arbace/.tmp/kernel-demo`: 1.6 GB are the kernel's source, 213 MB each of the four builds.

**Where it can stop:**

- Alpine's edge keeps only the newest version of a package. Where one of step 2 is gone from the mirrors, `bin/ref-k0` refuses the build and names it; another version is another reference. For step 3 a second mirror that keeps older packages is asked too.
- Alpine's patches come in an archive that its server packs anew for each download. If its bytes are not those of the pin, `bin/fetch` refuses it, though the patches in it may be the right ones. Each patch is pinned by a digest of its own, so they can be put by hand
  into `arbace/.tmp/kernel-demo/src/alpine-7.3.11-r0`, under the names in `pin/alpine.edn`, with the recipe's files named there. Then `bin/fetch`, and `bin/demo k0 check` in place of `bin/demo all`, whose controls of the download ask for that archive.

**These steps were not tried on a new machine.** They are read from the scripts and from the host that made the records.

On another processor the lines that name it are compared with their numbers masked. All records here are of one host; that another gives the same has not been tried.

## Which Arbace

**The records name the commit of Arbace that made them, and most of these commits are not published one by one.** They are steps that were joined into one published commit of https://github.com/arbace/arbace, `89746a755907600346eeca19aafdf7045aefcc18`; `plan/c2r-needs.tsv` names it, and `plan/c2r-prints.tsv` says what each older commit lacked. **To run the commands below, take `2d41e357fbff58ea40b952a6eec24fe9652828c8` or a later one.** The pages say in words what such a step was; the records and the tables beside the pages (`results/`, `plan/*.tsv`, `pin/arbace.edn`) keep the ids, because they were written with them.

## The commands

The first needs only bash, Python 3 and the usual tools. The others need Alpine Linux edge on amd64, `/dev/kvm`, the packages of `pin/toolchain.edn` at their versions, gcc 15.2.0 as
Arbace pins it, TamaGo's Go 1.27.1, and an Arbace checkout beside this one or named by `ARBACE`. `make help` lists more; each
script's header says what it does. Times are of one 64-thread host that was busy with other work.
"Arbace's kernel work" means the commit named above for the commands, or a later one; with an older Arbace these commands stop with an error.

| command | what you see | needs | time, memory |
|---|---|---|---|
| `bin/demo check` | every judge over the committed records, with its controls, and the tables of `README.md` and `plan/STATUS.md`: 44 checks; one is skipped where Arbace isn't built, and the last line says so | no network, no KVM | a few minutes |
| `bin/demo fetch` | the kernel's tarball, checked and unpacked | network | not measured |
| `bin/demo k0` | the minimal kernel in C built, booted, judged; the controls built and refused | the toolchain, KVM | about 10 min, four builds; a build 213 MB, a boot 0.35 s in 128 MiB |
| `bin/emulate k0 - .tmp/k0.txt` | that kernel on Arbace's own machine, without KVM, judged | after `demo k0`; Arbace's kernel work | 2.2 s |
| `bin/ladder batch NAME UNIT...` | units translated, compiled, linked, booted, judged; the culprit named if one fails (`plan/LADDER.md`) | after `demo k0`; root, the pinned rustc; Arbace's kernel work | 8 to 12 s for each kernel tried, once the objects are made |
| `bin/boot-alpine`, then `bin/ref-alp all` | Alpine's whole configuration in C, to OpenRC's halt | KVM, after `ref-b4` | build 15 min with 12 jobs, 8 GiB; boot 9.5 s in 1 GiB |
| `bin/emulate-alpine` | that kernel on Arbace's machine, twice, against KVM | after `boot-alpine`; Arbace's kernel work | about 10 min |

`bin/ref-*` are the scripts that write `ref/`. After one, `git diff ref/` should show only numbers of the recorded classes, times and dates.
