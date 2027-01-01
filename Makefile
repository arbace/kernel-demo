# A familiar interface to the demo, nothing more: each target runs a script of bin/, which holds the logic (as Arbace's
# Makefile does). `make help` lists them; `make check-makefile` checks that every script a target runs exists.

.PHONY: help check judge controls judge-q35 fetch k0 demo status vmm initramfs ref-k0 ref-k0-controls ref-b2 ref-b2-controls ref-b3 ref-b3-controls ref-b4 ref-b4c ref-alp boot-oops boot-smash boot-speed boot-units boot-alpine boot-alpine-net ref-input k1-judge k1-summary units check-makefile emulate emulate-alpine compare reach rust-options print-units-control numbers check-numbers judge-arm64

help: ## this list
	@grep -E '^[a-z0-9-]+:.*## ' $(MAKEFILE_LIST) | sed 's/:.*## /\t/' | expand -t 18

check: check-makefile ## Level 1: every judge over the committed records, with its controls, and the summary table (light)
	bin/demo check

judge: ## K0's judge alone: the reference's second boot against the reference (light)
	bin/judge-boot ref/boot-k0.txt ref/k0/boot-a-2.txt

controls: ## K0's judge's negative controls over the committed records (light)
	bin/judge-boot --controls

judge-q35: ## Alpine's kernel on QEMU's machines with real devices against the C kernel's, the judge's controls (light)
	bin/boot-q35 --records

judge-arm64: ## arm64's boots with units in Rust against the C kernel's, the planted fault, the judge's controls (light)
	bin/judge-arm64 --records
	bin/judge-arm64 --controls
	bin/arm64-round --controls

k1-judge: ## K1's judge alone: the kernel from repr/c's printed C (7.3.8's, was/7.3.8/) against its reference (light)
	bin/judge-boot was/7.3.8/ref/boot-k0.txt was/7.3.8/results/k1/boot-k1-1.txt

k1-summary: ## K1's run: the counts and classes of the store's results (bin/run-k1 summary; light)
	bin/run-k1 summary

fetch: ## the pinned kernel into the store, every byte checked (network)
	bin/demo fetch

k0: ## Level 2 for K0: the reference rebuilt and booted from a copy of HEAD, judged against the committed one, with the controls (four kernel builds, /dev/kvm)
	bin/demo k0

demo: ## Level 2, the whole reproduction: fetch, k0, then check (resumable)
	bin/demo all

status: ## what the demo's work directory holds, step by step
	bin/demo status

vmm: ## the reference VMM built by TamaGo's go (light)
	bin/kdvmm --build

emulate: ## the reference's own image booted by Arbace's x86-64 machine instead of KVM, and judged (REF=k0|b2|b3; seconds; IMAGE=+: its bzImage)
	bin/emulate $(or $(REF),k0) $(or $(IMAGE),-) .tmp/emulate-$(or $(REF),k0).txt

boot-oops: ## a null call and a division by zero in a process's system call, in C and in Rust: the process dies, the machine goes on (after ref-b4c)
	bin/boot-oops

boot-speed: ## how long some plain loads take on two kernels, beside the first: BOOTS='C=BZIMAGE NAME=BZIMAGE' DIR=scratch folder
	bin/boot-speed $(DIR) $(BOOTS)

boot-smash: ## a smashed stack and the registers behind a function in a guest, in C and in Rust, with the hardenings and without (after ref-alp; HARDENED_OBJDUMP)
	bin/boot-smash

emulate-alpine: ## Alpine's own kernel, its whole configuration, on Arbace's x86-64 machine and under KVM, to the halt, and judged (after boot-alpine; ten minutes)
	bin/emulate-alpine

compare: ## a kernel with units in Rust against the C kernel by what its functions were given, returned and stored (VMLINUX=..., RUST=their Rust, REF=k0|b2; seconds)
	bin/compare $(or $(REF),k0) $(VMLINUX) .tmp/compare-$(or $(REF),k0).txt $(RUST)

rust-options: ## the options that give rustc what the kernel's C has by gcc's, read back from a probe's object, with a control for each (oracle tier: the pinned rustc; seconds)
	bin/rust-sysroot --check
	bin/rust-sysroot --controls

reach: ## the functions of each C unit that the boots of K0, B2 and B3 enter, from the C kernels alone: ref/reach.tsv (a minute)
	bin/reach

ref-k0: ## Level 3: re-record K0's reference into ref/ (oracle tier, by hand; a kernel build, /dev/kvm)
	bin/ref-k0 all

ref-k0-controls: ## Level 3: re-record the controls' builds and boots into ref/k0/ (oracle tier, by hand; three kernel builds)
	bin/ref-k0 controls

initramfs: ## B2's first program and its archive, by gcc at Arbace's pin, into the store (light)
	bin/initramfs

ref-b2: ## Level 3: re-record the second reference, a kernel that runs our first program (plan/B2.md; a kernel build, /dev/kvm)
	bin/ref-b2 all

ref-b2-controls: ## Level 3: re-record its controls' builds and boots into ref/b2/ (three kernel builds)
	bin/ref-b2 controls

ref-b3: ## Level 3: re-record the third reference, with the rest of a small kernel (plan/B3.md; a kernel build, /dev/kvm)
	bin/ref-b3 all

ref-b3-controls: ## Level 3: re-record its controls' builds and boots into ref/b3/ (three kernel builds)
	bin/ref-b3 controls

ref-b4: ## Level 3: re-record the first kernel with a disk and its control (plan/B4.md; three kernel builds, /dev/kvm)
	bin/ref-b4 all controls

ref-b4c: ## Level 3: re-record the kernel with sockets and no card, and its controls (plan/B4C.md; four kernel builds, /dev/kvm)
	bin/ref-b4c all controls

ref-alp: ## Level 3: re-record Alpine's whole configuration in C, and its controls (plan/ALP.md; two whole builds and two in part, 8 GiB, /dev/kvm; after boot-alpine)
	bin/ref-alp all controls

boot-units: ## Alpine's whole configuration with programs for the units that OpenRC's boot does not enter (plan/PROGRAMS.md; after ref-alp)
	bin/boot-units

boot-alpine: ## Alpine's own busybox and OpenRC on that kernel, from a disk made of this host's packages (after ref-b4)
	bin/boot-alpine

print-units-control: ## the read-and-print-back run over Alpine's units: a changed token and another unit's object must be found (light, minutes)
	bin/print-units control

boot-alpine-net: ## the same on the kernel with sockets: syslog and networking too (after ref-b4c)
	bin/boot-alpine b4c

ref-input: ## Level 3: a keyboard and a mouse on B3's kernel, booted and recorded again, with the controls (plan/INPUT.md; after ref-b3; /dev/kvm)
	bin/ref-input boot controls

numbers: ## the moving numbers of README.md and plan/STATUS.md, written again from the records (seconds)
	bin/numbers

check-numbers: ## that both pages say what the records say, and that a changed number is found (seconds)
	bin/numbers --check
	bin/numbers --controls

units: ## the table of every C unit's state, plan/UNITS.md, written again from the records (light; needs the reference's build in the store)
	bin/ladder table

check-makefile: ## every bin/ script this Makefile runs exists and is executable
	@st=0; for s in $$(sed -n 's/^\t-\{0,1\}\(bin\/[a-z0-9-]*\).*/\1/p' $(MAKEFILE_LIST) | sort -u); do \
	  [ -x "$$s" ] || { echo "Makefile: $$s is missing or not executable"; st=1; }; done; \
	[ $$st = 0 ] && echo "Makefile: every script it runs exists"; exit $$st
