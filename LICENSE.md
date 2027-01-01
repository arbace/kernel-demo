# Licenses

All licenses of the content in this repository are collected here.

The demo itself, all code, plans, records and documentation in this repository not listed below, is Copyright (c) the
Arbace authors and licensed under the Eclipse Public License 1.0, like Arbace (https://github.com/arbace/arbace) and
ghidra-demo (text below).

## What this repository does not include

- **Linux** (https://www.kernel.org/, Linux 7.3.11, `linux-7.3.11.tar.xz`, SHA-256
  `8113b22d40f3b971283e134e5c666b3ad7f3874d9c1e9bbc0356ca3ff6cfc65e`), the demo's subject, under the GNU General Public
  License version 2 (with the Linux syscall note; the tree's `COPYING` and `LICENSES/`). It is fetched by its pin
  (`pin/linux.edn`, `bin/fetch`) into the store, and is never committed, forked or edited: no kernel source, no kernel build
  product (`.config`, objects, `vmlinux`, `System.map`, `bzImage`) and no translation of the kernel (Arbace's forms, printed C
  or Rust) is in this repository, now or later. The seeded mutant's change (`bin/ref-k0`'s `controls`) is made in the store's
  copy and is named here by its place alone: line, digest, column.
- **The host's build toolchain** (`pin/toolchain.edn`): Alpine's packages (gcc, binutils, flex, bison, elfutils-dev and
  the rest), installed on the host, each under its own license. Nothing of them is in this repository.
- **TamaGo's Go** (https://github.com/usbarmory/tamago-go, go1.27.1, as Arbace pins it), which builds the reference VMM, and
  **Arbace**, which reads and translates the kernel. Each is a checkout of its own, under its own license.

## What here is the kernel's, and what is ours

**No file of this repository is a copy or a translation of a file of Linux.** Every program, script and page was written for the demo and is under the EPL 1.0, as said above. Three groups stand near the kernel:

- **What the kernel printed** (`ref/`, `results/`, `was/`): transcripts of its console. The words in them are Linux's own (GPL-2.0), and in part those of Alpine's OpenRC and busybox, of a virtual machine's firmware, and of our programs. They are quoted as evidence, byte for byte. We claim nothing in them.
- **What is compiled into a kernel or loaded into one:** `rust/rt.rs` with `rust/rt.lds`, the few functions that every Rust unit is linked with; `init/oops-unit.c`, a unit with planted faults. They are our own writing, against the
  kernel's interfaces: `rt.rs` writes a table's entry in the form that the kernel's `BUG()` gives it.
  **A kernel or a module built with them is a work under the GPL, version 2.** The EPL 1.0 and the GPL are not held to be compatible, so do not pass on such a build under these terms. This repository holds none.
  **The two modules of the demo's own that only guests load, every file of `init/deep/inner/` (`Kbuild`, `inner.h`, `main.c`, `text.c`, `bits.c`, `codes.c`, `trees.c`, `memory.c`, `files.c`, `kern.c`, `lines.c`, `disk.c`) and of `init/devs/inner/`
  (`Kbuild`, `inner.h`, `keys.h`, `ids.py`, `keys.py`, `main.c`, `regs.c`, `supplies.c`, `clocks.c`, `props.c`, `codes.c`, `pci.c`, `chars.c`, `disks.c`, `plates.c`, `guard.c`, `deeper.c`, `firm.c`, `nights.c`, `shapes.c`, `walls.c`, `tables.h`), are not under the EPL but, at your choice, under the MIT license or the GPL, version 2 only (`MIT OR GPL-2.0-only`), Copyright (c) the Arbace authors, as each of them says at its head** (the texts: at this page's end).
  **The same holds for the module of `init/smp/inner/` (`Kbuild`, `races.c`), in which processors race on purpose.**
  **The same holds for the module of `init/smash/` (`Makefile`, `main.c`, `look.S`, `unit.c`, `told.h`)**, in which a stack is smashed on purpose. These files don't say it at their heads, only `main.c` names both licenses (`MODULE_LICENSE`): their digests stand in `results/smash/smash.edn`, and a new line would change them. The program that loads the module, `init/smash/init.c`, is under the EPL.
  **It holds too for `init/arm64/module.h`, `init/arm64/faults/fault.c` and `init/arm64/smash/smash.c`**, from which small modules for arm64 are made: five that meet a fault on purpose, and one that looks at the kernel's protections. Only a guest loads them.
  **`init/arm64/protected/init.c`**, a program for a guest, is under the MIT license alone, as it says at its head.
- **What restates an interface:** the first programs (`init/`) and the harness (`harness/`) write down numbers, names and the layout of structures as they must be to speak to the kernel. The options in `plan/*.config` and the names of files, functions and symbols in the tables are facts about it.
- **What must look like the kernel's own selftests:** a critical section that begins anew (rseq) is fixed by its interface, instruction for instruction: its table of 32 bytes, the check of the processor, the signature before the way out. `bump` in
  `init/smp/more.c` and `section` in `init/deep/sigs.c` are written for the demo, and are alike in shape to the macros of Linux's `tools/testing/selftests/rseq/rseq-x86.h`, which is under the LGPL 2.1 or, at your choice, the MIT license.

## What the records describe

- `ref/boot-k0.txt` and the transcripts under `ref/k0/` are the serial console's output of the pinned kernel booting in the
  demo's VMM: the kernel's own boot messages, a few kilobytes each, recorded as the judge's evidence. They are the kernel's
  output, not its source; they are kept byte for byte (CR LF line ends included) because the judge compares them so.
- `ref/boot-b2.txt` and the transcripts under `ref/b2/` are the same of a kernel that runs the demo's own first program (`init/`):
  the kernel's messages, the program's lines, and a few short files of /proc that it prints. `ref/build-b2.edn` and
  `ref/b2/build-*.edn` are as the next line says.
- `ref/boot-b3.txt`, `ref/boot-b4.txt` and what lies under `ref/b3/` and `ref/b4/` are the same of the kernels of `plan/B3.md` and `plan/B4.md`. The
  image of `bin/alpineimage` holds Alpine's packages (busybox and others, under licenses of their own): it is made in the store and
  no part of it is in this repository.
- `ref/arm64/`: the transcripts are the same of the arm64 kernels of `plan/ARM64.md` in an emulator, with the lines of the programs of `init/arm64/`, which are the demo's own; the tables hold digests, counts and
  names of functions. Neither the images nor the units' Rust are in this repository.
- `ref/build-k0.edn` and the `ref/k0/build-*.edn` records hold digests, sizes, the kernel's version string and the values of
  sixteen symbols of each build's `System.map`: facts about the build, not its products.

- `ref/boot-b4c.txt`, `ref/boot-alp.txt`, `ref/alp/`, `ref/wide/`, `ref/input/`, `ref/q35/` and the transcripts under `results/` and `was/7.3.8/` are the same of the other references, of kernels with Rust in them and of the kernel version used before. `results/user/` holds what the Lisp machine's sessions said on kernels with units in Rust.
- The tables (`*.tsv`) and the other records (`*.edn`) hold digests, sizes, counts, addresses and names.

## The demo: Eclipse Public License 1.0

Copyright (c) the Arbace authors.

**Eclipse Public License - v 1.0**

THE ACCOMPANYING PROGRAM IS PROVIDED UNDER THE TERMS OF THIS ECLIPSE PUBLIC LICENSE ("AGREEMENT"). ANY USE, REPRODUCTION OR DISTRIBUTION OF THE PROGRAM CONSTITUTES RECIPIENT'S ACCEPTANCE OF THIS AGREEMENT.

**1. DEFINITIONS**

"Contribution" means:

a) in the case of the initial Contributor, the initial code and documentation distributed under this Agreement, and

b) in the case of each subsequent Contributor:

i) changes to the Program, and

ii) additions to the Program;

where such changes and/or additions to the Program originate from and are distributed by that particular Contributor. A Contribution 'originates' from a Contributor if it was added to the Program by such Contributor itself or anyone acting on such Contributor's behalf. Contributions do not include additions to the Program which: (i) are separate modules of software distributed in conjunction with the Program under their own license agreement, and (ii) are not derivative works of the Program.

"Contributor" means any person or entity that distributes the Program.

"Licensed Patents" mean patent claims licensable by a Contributor which are necessarily infringed by the use or sale of its Contribution alone or when combined with the Program.

"Program" means the Contributions distributed in accordance with this Agreement.

"Recipient" means anyone who receives the Program under this Agreement, including all Contributors.

**2. GRANT OF RIGHTS**

a) Subject to the terms of this Agreement, each Contributor hereby grants Recipient a non-exclusive, worldwide, royalty-free copyright license to reproduce, prepare derivative works of, publicly display, publicly perform, distribute and sublicense the Contribution of such Contributor, if any, and such derivative works, in source code and object code form.

b) Subject to the terms of this Agreement, each Contributor hereby grants Recipient a non-exclusive, worldwide, royalty-free patent license under Licensed Patents to make, use, sell, offer to sell, import and otherwise transfer the Contribution of such Contributor, if any, in source code and object code form. This patent license shall apply to the combination of the Contribution and the Program if, at the time the Contribution is added by the Contributor, such addition of the Contribution causes such combination to be covered by the Licensed Patents. The patent license shall not apply to any other combinations which include the Contribution. No hardware per se is licensed hereunder.

c) Recipient understands that although each Contributor grants the licenses to its Contributions set forth herein, no assurances are provided by any Contributor that the Program does not infringe the patent or other intellectual property rights of any other entity. Each Contributor disclaims any liability to Recipient for claims brought by any other entity based on infringement of intellectual property rights or otherwise. As a condition to exercising the rights and licenses granted hereunder, each Recipient hereby assumes sole responsibility to secure any other intellectual property rights needed, if any. For example, if a third party patent license is required to allow Recipient to distribute the Program, it is Recipient's responsibility to acquire that license before distributing the Program.

d) Each Contributor represents that to its knowledge it has sufficient copyright rights in its Contribution, if any, to grant the copyright license set forth in this Agreement.

**3. REQUIREMENTS**

A Contributor may choose to distribute the Program in object code form under its own license agreement, provided that:

a) it complies with the terms and conditions of this Agreement; and

b) its license agreement:

i) effectively disclaims on behalf of all Contributors all warranties and conditions, express and implied, including warranties or conditions of title and non-infringement, and implied warranties or conditions of merchantability and fitness for a particular purpose;

ii) effectively excludes on behalf of all Contributors all liability for damages, including direct, indirect, special, incidental and consequential damages, such as lost profits;

iii) states that any provisions which differ from this Agreement are offered by that Contributor alone and not by any other party; and

iv) states that source code for the Program is available from such Contributor, and informs licensees how to obtain it in a reasonable manner on or through a medium customarily used for software exchange.

When the Program is made available in source code form:

a) it must be made available under this Agreement; and

b) a copy of this Agreement must be included with each copy of the Program.

Contributors may not remove or alter any copyright notices contained within the Program.

Each Contributor must identify itself as the originator of its Contribution, if any, in a manner that reasonably allows subsequent Recipients to identify the originator of the Contribution.

**4. COMMERCIAL DISTRIBUTION**

Commercial distributors of software may accept certain responsibilities with respect to end users, business partners and the like. While this license is intended to facilitate the commercial use of the Program, the Contributor who includes the Program in a commercial product offering should do so in a manner which does not create potential liability for other Contributors. Therefore, if a Contributor includes the Program in a commercial product offering, such Contributor ("Commercial Contributor") hereby agrees to defend and indemnify every other Contributor ("Indemnified Contributor") against any losses, damages and costs (collectively "Losses") arising from claims, lawsuits and other legal actions brought by a third party against the Indemnified Contributor to the extent caused by the acts or omissions of such Commercial Contributor in connection with its distribution of the Program in a commercial product offering. The obligations in this section do not apply to any claims or Losses relating to any actual or alleged intellectual property infringement. In order to qualify, an Indemnified Contributor must: a) promptly notify the Commercial Contributor in writing of such claim, and b) allow the Commercial Contributor to control, and cooperate with the Commercial Contributor in, the defense and any related settlement negotiations. The Indemnified Contributor may participate in any such claim at its own expense.

For example, a Contributor might include the Program in a commercial product offering, Product X. That Contributor is then a Commercial Contributor. If that Commercial Contributor then makes performance claims, or offers warranties related to Product X, those performance claims and warranties are such Commercial Contributor's responsibility alone. Under this section, the Commercial Contributor would have to defend claims against the other Contributors related to those performance claims and warranties, and if a court requires any other Contributor to pay any damages as a result, the Commercial Contributor must pay those damages.

**5. NO WARRANTY**

EXCEPT AS EXPRESSLY SET FORTH IN THIS AGREEMENT, THE PROGRAM IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED INCLUDING, WITHOUT LIMITATION, ANY WARRANTIES OR CONDITIONS OF TITLE, NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE. Each Recipient is solely responsible for determining the appropriateness of using and distributing the Program and assumes all risks associated with its exercise of rights under this Agreement , including but not limited to the risks and costs of program errors, compliance with applicable laws, damage to or loss of data, programs or equipment, and unavailability or interruption of operations.

**6. DISCLAIMER OF LIABILITY**

EXCEPT AS EXPRESSLY SET FORTH IN THIS AGREEMENT, NEITHER RECIPIENT NOR ANY CONTRIBUTORS SHALL HAVE ANY LIABILITY FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING WITHOUT LIMITATION LOST PROFITS), HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OR DISTRIBUTION OF THE PROGRAM OR THE EXERCISE OF ANY RIGHTS GRANTED HEREUNDER, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.

**7. GENERAL**

If any provision of this Agreement is invalid or unenforceable under applicable law, it shall not affect the validity or enforceability of the remainder of the terms of this Agreement, and without further action by the parties hereto, such provision shall be reformed to the minimum extent necessary to make such provision valid and enforceable.

If Recipient institutes patent litigation against any entity (including a cross-claim or counterclaim in a lawsuit) alleging that the Program itself (excluding combinations of the Program with other software or hardware) infringes such Recipient's patent(s), then such Recipient's rights granted under Section 2(b) shall terminate as of the date such litigation is filed.

All Recipient's rights under this Agreement shall terminate if it fails to comply with any of the material terms or conditions of this Agreement and does not cure such failure in a reasonable period of time after becoming aware of such noncompliance. If all Recipient's rights under this Agreement terminate, Recipient agrees to cease use and distribution of the Program as soon as reasonably practicable. However, Recipient's obligations under this Agreement and any licenses granted by Recipient relating to the Program shall continue and survive.

Everyone is permitted to copy and distribute copies of this Agreement, but in order to avoid inconsistency the Agreement is copyrighted and may only be modified in the following manner. The Agreement Steward reserves the right to publish new versions (including revisions) of this Agreement from time to time. No one other than the Agreement Steward has the right to modify this Agreement. The Eclipse Foundation is the initial Agreement Steward. The Eclipse Foundation may assign the responsibility to serve as the Agreement Steward to a suitable separate entity. Each new version of the Agreement will be given a distinguishing version number. The Program (including Contributions) may always be distributed subject to the version of the Agreement under which it was received. In addition, after a new version of the Agreement is published, Contributor may elect to distribute the Program (including its Contributions) under the new version. Except as expressly stated in Sections 2(a) and 2(b) above, Recipient receives no rights or licenses to the intellectual property of any Contributor under this Agreement, whether expressly, by implication, estoppel or otherwise. All rights in the Program not expressly granted under this Agreement are reserved.

This Agreement is governed by the laws of the State of New York and the intellectual property laws of the United States of America. No party to this Agreement will bring a legal action under this Agreement more than one year after the cause of action arose. Each party waives its rights to a jury trial in any resulting litigation.

## The modules, `init/deep/inner/`, `init/devs/inner/`, `init/smp/inner/`, `init/smash/` without `init.c`, and of `init/arm64/` `module.h`, `faults/fault.c` and `smash/smash.c`: MIT or GPL-2.0-only

(`init/arm64/protected/init.c`: the MIT license below, without the choice.)

Copyright (c) the Arbace authors

At your choice, under the GNU General Public License, version 2 only (its text: https://www.gnu.org/licenses/old-licenses/gpl-2.0.txt, and `COPYING` with `LICENSES/preferred/GPL-2.0` in the kernel's tree that `bin/fetch` brings), or under the MIT license:

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
