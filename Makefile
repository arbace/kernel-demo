# A familiar interface to the demo, nothing more: each target runs a script of bin/, which holds the logic (as Arbace's
# Makefile does). `make help` lists them; `make check-makefile` checks that every script a target runs exists.

.PHONY: help check judge controls fetch k0 demo status vmm ref-k0 ref-k0-controls k1-judge k1-summary check-makefile

help: ## this list
	@grep -E '^[a-z0-9-]+:.*## ' $(MAKEFILE_LIST) | sed 's/:.*## /\t/' | expand -t 18

check: check-makefile ## Level 1: every judge over the committed records, with its controls, and the summary table (light)
	bin/demo check

judge: ## K0's judge alone: the reference's second boot against the reference (light)
	bin/judge-boot ref/boot-k0.txt ref/k0/boot-a-2.txt

controls: ## K0's judge's negative controls over the committed records (light)
	bin/judge-boot --controls

k1-judge: ## K1's judge alone: the kernel from repr/c's printed C (results/k1/) against the reference (light)
	bin/judge-boot ref/boot-k0.txt results/k1/boot-k1-1.txt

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

ref-k0: ## Level 3: re-record K0's reference into ref/ (oracle tier, by hand; a kernel build, /dev/kvm)
	bin/ref-k0 all

ref-k0-controls: ## Level 3: re-record the controls' builds and boots into ref/k0/ (oracle tier, by hand; three kernel builds)
	bin/ref-k0 controls

check-makefile: ## every bin/ script this Makefile runs exists and is executable
	@st=0; for s in $$(sed -n 's/^\t-\{0,1\}\(bin\/[a-z0-9-]*\).*/\1/p' $(MAKEFILE_LIST) | sort -u); do \
	  [ -x "$$s" ] || { echo "Makefile: $$s is missing or not executable"; st=1; }; done; \
	[ $$st = 0 ] && echo "Makefile: every script it runs exists"; exit $$st
