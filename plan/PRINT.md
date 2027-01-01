# Alpine's kernel read and printed back: 5,123 units

Asked for on 2026-12-27: Alpine's x86-64 kernel 7.3.11 with its modules, read into Arbace's forms, printed back to C, compiled by the pinned gcc and compared with the original objects.
K1 did it for the 539 units of the minimal kernel (`plan/K1.md`). `bin/print-units` is the tool. **The whole run has not been started.**

**What is read.** gcc's preprocessed text (`gcc -E`) of each unit, by the unit's own command. Arbace reads it into forms and prints those forms in its own spelling; gcc compiles the print with the unit's own
flags, the unit's own objtool step follows. The text itself also comes back from the forms byte for byte (column `full`). A second column reads the source file with its directives and prints it back; no compiler.

**The units.** 2,229 of vmlinux: the 2,225 that `ref/units-alp.tsv` calls C and four whose objects go in renamed (`.pi`). 2,894 of the 889 modules. Tree `a` of `bin/ref-alp` has vmlinux and three modules, so the modules'
commands come from Kbuild itself (`make -n modules`), and a module's original object is made on the spot, by its own command from its own source, compared and removed. Kbuild's own that are at hand, 34, are equal to the ones
made so (`control`: 18, the other 16 being those of the next sentence). Sixteen units read files that the build makes and tree `a` has not. Kbuild makes these in a plain copy of tree `a` without the kernel's
objects, which goes afterwards, and the sixteen are compiled in a tree of links to tree `a`'s files with the made ones laid in. Nothing is mounted, and nothing is written into tree `a`: a command whose output
cannot be sent elsewhere is refused, and each `run` compares the tree's listing before and after.

**The verdicts.** `equal`: every byte. `equal-code`: every byte but the debugging sections, which hold lines and columns, and the print stands on others than the source. That this is all is checked for each unit: print and original
text, each put on one line, are compiled alike, and the two objects must be equal with their debugging sections, so names, types and scopes are the same (cause `lines`). gcc's marks of where a statement begins are left out of that comparison: the
print has braces the source has not. Everything else is `differs`, `refused`, `too-slow`, `read-error` or `cc-error`, with its cause.

**The controls** (`make print-units-control`): one number changed in a print, and another unit's object, must each give `differs`.

## The sample of 2026-12-27 and -28

Of each kind every K-th of the list sorted by source, 60 and 60, and the ten largest texts. **All 130 were read, printed back and compiled: every one
is `equal-code` with cause `lines`, `full` is equal in all; none differs, none was refused.**
`results/k4/print-units.tsv` has a row a unit; besides the sample it has `lib/bcd`, units of `lib/raid/raid6` and eleven of the sixteen that need files
of Kbuild's. `results/k4/print-source.tsv` has 18 source files, all equal.

| | of the sample | judged | equal (code; debugging sections but for lines) | differs | refused, errors |
|---|---|---|---|---|---|
| vmlinux | 60 | 60 | 60 | 0 | 0 |
| modules | 60 | 60 | 60 | 0 | 0 |
| the ten largest (10.0 to 17.4 MB) | 10 | 10 | 10 | 0 | 0 |

Three versions of Arbace read it, two of them the first 55 of the sample, the third the other units. From the second to the third nothing of `arbace/repr/c` changed; between the
first and the second `convert.ae` and `arbace/c/target.ae` did, and those 55 were not read again.

## What the whole run costs

The texts are 20.9 GB, a median of 3.8 MB. Measured on this host of 64 threads at a load of 20 to 36, one or two processes at a time; hours are those of one process, all units of the class reckoned at the measured rate:

| texts | units | MB | measured | limit | peak | s a MB | gcc, s a unit | hours |
|---|---|---|---|---|---|---|---|---|
| to 2.5 MB | 460 | 653 | 3 | 3,000 MiB | 2.6 GiB | 22.6 | 3 | 4.6 |
| to 3.6 | 1,745 | 5,410 | 7 | 3,000 | 3.1 | 24.3 | 8 | 41.3 |
| to 4.5 | 1,090 | 4,328 | 24 | 3,000, 3,400 | 3.5 | 20.6 | 8 | 27.8 |
| to 5.0 | 461 | 2,204 | 13 | 3,400 | 3.5 | 22.0 | 10 | 15.0 |
| to 5.5 | 519 | 2,714 | 16 | 3,400 | 3.6 | 24.3 | 13 | 20.6 |
| to 6.0 | 407 | 2,362 | 6 | 3,400 | 3.6 | 27.8 | 12 | 20.0 |
| to 7.1 | 299 | 1,903 | 7 | 3,400 | 3.8 | 34.9 | 23 | 20.8 |
| to 12 | 141 | 1,297 | 14 | 5,200 | 5.4 | 26.8 | 53 | 12.0 |
| 17.4 | 1 | 17 | 1 | 6,600 | 6.9 | 39.6 | 139 | 0.2 |

**162 hours of one process.** From 5.5 MB on, 3,400 MiB is too little and the collector takes the time; 4,400 should bring those 700 units back to about 24 s a MB, some eight hours less (not measured).

With 44 GiB and the host else nearly idle: 11 processes to 5.0 MB, 9 to 7.1 MB, 7 to 12 MB: 8.1 + 6.8 + 1.7 hours, **about 17 hours, two runs of a night each**, with some hours to spare for a slower pace.
That eleven run as fast as two is not measured. On the disk about 65 MB for each process while it works, under 1 GB in all, and 1 MB of results.

    export PU_HOST_EXE=EXE PU_BASE=COMMIT     # or neither, once stage 0 has this code compiled in: then about twice the time
    bin/print-units list && PU_JOBS=6 bin/print-units sizes && bin/print-units control
    # the first night, 8 hours; PU_MINUTES: no unit begins after so many, the last ends some four minutes later
    HEAVY_MEM_GIB=44 $ARBACE/bin/heavy-lock env PU_MINUTES=660 PU_JOBS=11 PU_GOMAXPROCS=3 PU_GOMEMLIMIT=3400MiB bin/print-units run --max-kb 5000     # 3,756 units
    # the second, 9 hours
    HEAVY_MEM_GIB=47 $ARBACE/bin/heavy-lock env PU_MINUTES=480 PU_JOBS=9 PU_GOMAXPROCS=3 PU_GOMEMLIMIT=4400MiB bin/print-units run --max-kb 7100      # 1,225 more
    HEAVY_MEM_GIB=44 $ARBACE/bin/heavy-lock env PU_MINUTES=180 PU_JOBS=7 PU_GOMAXPROCS=3 PU_GOMEMLIMIT=5200MiB bin/print-units run --max-kb 12000     # 141 more
    HEAVY_MEM_GIB=11 $ARBACE/bin/heavy-lock env PU_TIMEOUT=3600 PU_GOMEMLIMIT=9000MiB bin/print-units run                                               # the last, 17.4 MB
    bin/print-units faults; bin/print-units record results/k4

A stopped run goes on where it was. **Beside other work:** 8 GiB hold two processes, two of the 162 hours an hour, so 1.2 % of the run; ten hours of it are an eighth, some 850 of the units to 5 MB.
