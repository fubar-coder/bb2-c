# Memory on the 1 MB A500 (task 6.2, design D10)

The memory test of task 6.1 (`tests/memory/`, spec
`testing/memory-measurement`) on the merged groups 1-6a (with L1, design
D11, and L4, design D12), against the prev build of the commit before
group 2 and the CD's BB2 2.10. Measured on 2026-12-12.

## Columns and commands

| Column | What | Files |
|---|---|---|
| port | main `629068c50` | `build/amiga/blitz2/` (`blitz2`, `ted`, `blitz2-compiler`, `acidlibs`, `deflibs`) |
| prev | `d571c63f0`, the state before the change's code | the prev build (`cmake --preset amiga -DBLITZ2_PREV=d571c63f0`, tests/README.md "The prev build"): `build/amiga/prev/blitz2/` |
| original | BB2 2.10 from the CD | `archive/cd/ultimate-blitz-basic-2.1/BLITZ2/` (`BLITZ2`, `TED`, `ACIDLIBS`, `DEFLIBS`) |

Every column gets the CD's `DEFAULTDBUG`, an empty `userlibs` drawer, the
stack 4000 and the source `memsrc.bb2` (19,483 bytes tokenised) on the
`a500` machine with 512 KB chip + 512 KB slow memory (Kickstart 1.3,
booted cold): `amiga_run --machine a500 --cold --set chipmem_size=1 --set
bogomem_size=2`. The driver `memdrv` (about 17.6 KB of the free memory
after boot) plays the session (tests/README.md, "The memory test").

Port and original, in the worktree of this report (built from
`629068c50`):

```
cmake --preset amiga -DBLITZ2_PREV=d571c63f0 && cmake --build --preset amiga
cd build/amiga && ctest -R '^memory_a500'     # 3/3 passed
```

The prev column with the same script, the port's directory replaced by
the prev build's (it runs the original a second time):

```
cmake -DMODE=run -DAMIGA_RUN=build/amiga/host/tools/amiga_run/amiga_run \
  -DMEMDRV=build/amiga/tests/memory/memdrv -DPORT_DIR=build/amiga/prev/blitz2 \
  -DCD=archive/cd/ultimate-blitz-basic-2.1/BLITZ2 \
  -DSOURCE=build/amiga/tests/memory/memsrc.bb2 -DWORK=SCRATCH/work \
  -DSAMPLES=SCRATCH -DTIMEOUT=900 -P tests/memory/memory.cmake
```

## Result

Free memory in KB (chip + slow; bytes / 1024), with the driver loaded:

| Point | Port | Prev | Original | Port - original | Criterion |
|---|---|---|---|---|---|
| after boot | 804.7 | 804.7 | 804.7 | 0 | |
| started, no source | 300.1 | 36.5 | 261.7 | +38.4 | |
| started with source (`loaded`) | 270.1 | not reached: Guru 81000009 | 231.7 | +38.4 | met, 38.4 KB to spare |
| lowest point of the compile (sampled) | 175.9 | not reached | 164.8 | +11.2 | |
| after CREATE EXECUTABLE (`compiled`) | 181.4 | not reached | 170.8 | +10.6 | met, 10.6 KB to spare |
| largest chip block after CREATE EXECUTABLE | 122.4 | not reached | 109.0 | +13.4 | |
| largest slow block after CREATE EXECUTABLE | 0.0 | not reached | 0.0 | 0 | |

The criterion of the spec (the port has at least as much free memory as
the original with the source loaded and after CREATE EXECUTABLE, and its
compile finishes) is met at both points; `memory_a500` passes. The design
expected about 11 KB above the original at "compiled" ("Measured"): 10.6
KB measured. The lowest point is sampled every 2 ticks; the original's
second run (in the prev session) gave 165.7 instead of 164.8; every
sampled free memory figure was the same.

The figures are those of the driver of `629068c50`. Task 6.3 adds three
steps to it (reports/timing.md), 448 bytes more code; a run with that
driver gave totals 448 to 472 bytes lower in both columns and the same
differences (loaded 269.6 / 231.2, +38.4; compiled 181.0 / 170.4, +10.6;
`memory_a500` passes).

Against the estimate of the original analysis
(`decisions/tasks/memory-analysis.md`, main 877a75f16; its driver and
build differ, so the figures are not comparable one to one): the port
then had 27.9 KB after the start and could not load the source; it now
has 38.4 KB more than the original after the start and after loading and
10.6 KB more after CREATE EXECUTABLE.

### The prev column

The prev build (d571c63f0: all of `acidlibs` read whole and
`defaultdbug` loaded at the start) has 36.5 KB free after the start
(the version requester: 58.7 KB). Loading the source (PROJECT/LOAD of
`TEST:memsrc.bb2`) ends in a "Software Failure" alert, Guru Meditation
`#81000009.00C6FFA8` (exec, dead-end alert `AN_FreeTwice`: memory freed
twice), before the file requester's sample; the session does not reach
"loaded" (`amiga_run` exit 1, the alert in the session's `timeout.png`).
The analysis of 877a75f16 saw the load fail with under 1 KB free and did
not check what the user sees; the alert is what the user sees on that
build. The double free was analysed afterwards (decisions repository
`tasks/freetwice-1mb-analysis.md`, main e7782b3b2): it is not in BB2's
code or the port's but in `layers.library` 34.1 of the Kickstart 1.3 ROM.
When `OpenWindow` of TED's SMART_REFRESH window cannot allocate the chip
memory for the backing store of the obscured part (7,668 bytes, one plane
of 213 rows), the ROM's layer creation frees the new `Layer` (160 bytes)
twice, and exec answers with `AN_FreeTwice`. The crash is at the opening
of the file requester (`shared/filereq/filereq_core.c:776`), not while
the source loads. Main and the original BB2 2.10 meet it the same way
under about 1-30 KB free chip memory; Kickstart 2.04 and 3.1 fail
cleanly (the requester does not open). Decision of 2026-12-12
on the crash: change nothing, only document it. No code change, no task (design.md,
"Findings of the implementation", group 6).

## The figure X of Q1

X, the code of the libraries this compile uses, is **75,334 bytes (73.6
KB)**: the library area of the executable `memexe` (46 libraries: the
copied code of 45 libraries of `acidlibs`/`deflibs`, 72,632 bytes, and
`compilerlib`, 2,702 bytes), measured on the test's executable by
`decisions/tasks/lib-size-and-linking-analysis.md` (section 0). The
executable is byte-identical across this change (the prev comparison of
tasks 6.4 and 6.5), so X holds for the port of `629068c50`. With Q1 (b)
that code would have stayed resident during and after the compile:
roughly 175.9 - 73.6 = about 102 KB at the lowest point and about 108 KB
after CREATE EXECUTABLE (an estimate; the relocations (b) keeps are not
counted), about 63 KB below the original. Q1 (a), as built, frees it.

## Raw samples

`mem NAME total chip fast largestchip largestfast lowtotal lowchip`, in
bytes; `lowtotal`/`lowchip` the lowest free memory since the previous
sample.

Port (`build/amiga/tests/memory/memory-port.log`):

```
mem boot total 824056 chip 451856 fast 372200 largestchip 451856 largestfast 368408 lowtotal 824056 lowchip 451856
mem requester total 300808 chip 300096 fast 712 largestchip 293160 largestfast 128 lowtotal 300808 lowchip 300096
mem started total 307304 chip 305808 fast 1496 largestchip 293160 largestfast 704 lowtotal 300808 lowchip 300096
mem filerequester total 288472 chip 288248 fast 224 largestchip 271016 largestfast 48 lowtotal 288472 lowchip 288248
mem loaded total 276536 chip 276408 fast 128 largestchip 276408 largestfast 48 lowtotal 276536 lowchip 276408
mem filerequester total 257704 chip 257624 fast 80 largestchip 241808 largestfast 8 lowtotal 257704 lowchip 257624
mem compiled total 185776 chip 185576 fast 200 largestchip 125368 largestfast 48 lowtotal 180160 lowchip 180160
done
```

Original (`build/amiga/tests/memory/memory-orig.log`):

```
mem boot total 824056 chip 451856 fast 372200 largestchip 451856 largestfast 368408 lowtotal 824056 lowchip 451856
mem requester total 290720 chip 288696 fast 2024 largestchip 288512 largestfast 1432 lowtotal 290720 lowchip 288696
mem started total 268024 chip 265216 fast 2808 largestchip 259320 largestfast 1808 lowtotal 268024 lowchip 265216
mem filerequester total 249056 chip 248096 fast 960 largestchip 230376 largestfast 408 lowtotal 249056 lowchip 248096
mem loaded total 237256 chip 237144 fast 112 largestchip 237136 largestfast 48 lowtotal 237256 lowchip 237144
mem filerequester total 218288 chip 218192 fast 96 largestchip 202536 largestfast 32 lowtotal 218288 lowchip 218192
mem compiled total 174912 chip 174800 fast 112 largestchip 111632 largestfast 40 lowtotal 168720 lowchip 168704
done
```

Prev (the session's `mem.log`; the alert follows):

```
mem boot total 824056 chip 451856 fast 372200 largestchip 451856 largestfast 368408 lowtotal 824056 lowchip 451856
mem requester total 60112 chip 5816 fast 54296 largestchip 5632 largestfast 54152 lowtotal 60032 lowchip 5816
mem started total 37416 chip 11528 fast 25888 largestchip 5712 largestfast 25168 lowtotal 37416 lowchip 5816
```

The original's second run (prev session) differs only in two sampled
lowest points: `requester ... lowtotal 290640` and `compiled ... lowtotal
169632 lowchip 169632`.
