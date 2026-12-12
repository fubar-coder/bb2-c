# Timing from floppy and hard disk (task 6.3, design D10)

The start, one Help press on a library token and CREATE EXECUTABLE of the
memory test's source, timed by the emulated clock, with `Blitz2:` on an
ADF in `DF0:` at real drive speed and on the hard disk, for the port, the
prev build and (for reference) the CD's BB2 2.10. Reported, not judged
(spec `testing/memory-measurement`, "Compile time from floppy and from
hard disk"). Measured on 2026-12-12.

## Columns

| Column | What |
|---|---|
| port | main `2ce171259` (`build/amiga/blitz2/`) |
| prev | `df5692c97`, the state before the change's code (`cmake --preset amiga -DBLITZ2_PREV=df5692c97`, `build/amiga/prev/blitz2/`) |
| original | BB2 2.10 from the CD (`BLITZ2`, `TED`, `ACIDLIBS`, `DEFLIBS`), hard disk only |

Files in `Blitz2:` for every column: `blitz2`, `ted`, `acidlibs`,
`deflibs` (port and prev also `blitz2-compiler`) and an empty `userlibs`
drawer; **no `defaultdbug`** (see "The floppy" below). The source
`memsrc.bb2` (19,483 bytes) is loaded from `TEST:` and the executable
written to `TEST:memexe` in every column, so only `Blitz2:` changes
between the floppy and the hard disk.

## Emulator settings

* Machine `a500` (68000, Kickstart 1.3, Workbench 1.3.5 hardfile, booted
  cold), its default memory: 1 MB chip + 1 MB slow. Not the memory
  test's 512 + 512 KB: the prev build cannot load the source there
  (reports/memory.md), and the memory does not change the speed of the
  68000 or the floppy.
* Real A500 speed: `cpu_speed=real`, `cycle_exact=true`,
  `cpu_cycle_exact=true`, `cpu_memory_cycle_exact=true`,
  `blitter_cycle_exact=true` (as `tests/perf`).
* Floppy at real drive speed: `floppy_speed=100` (the template's value;
  0 would be turbo).
* **No warp** (no `warp=true`): the emulation runs at the speed of the
  real machine; a session's wall time equalled its emulated time (the
  port's floppy session: 276 s emulated, 277 s wall). D-013 (archived
  register, "Warp mode only for timing tests") allows warp only in the
  `perf` timing tests and does not require it; these runs follow the
  brief (no warp). With the cycle-exact CPU, warp would not change the
  emulated seconds, only the wall time.
* The hard disk is `TEST:` (`Assign Blitz2: TEST:blitz2`), a host
  directory mounted by Amiberry's file system (uae filesys). The
  Workbench hardfile is read-only, so the files cannot be put on it; the
  host directory is faster than a real A500 hard disk, so the hard disk
  figures are a lower bound.

## Commands

The driver is `tests/memory/memdrv` with the steps `time NAME` (the
emulated clock, `DateStamp` ticks of 1/50 s), `key CODE N` (RAWKEY to
the editor) and `title` (the screen title), added for this task, and the
`time settled` line of `req` (when the free memory last changed before the
version requester was answered, to 25 ticks).

The session script (`Assign Blitz2: DF0:` for the floppy):

```
FailAt 21
Stack 4000
Assign Blitz2: TEST:blitz2
Cd TEST:
memdrv time.log time r run "Run >NIL: Blitz2:blitz2" req main time s menu 0 1 freq memsrc.bb2 TEST: main time l key 77 24 key 78 7 main time h0 key 95 1 main time h1 title time c0 menu 4 2 freq memexe TEST: cmain time c1
```

(cursor down 24 times and right 7 times puts the cursor on `UCase$` in
line 25, `b$=UCase$(a$)+LCase$(a$)`; Help (`$5F`) shows its help text, in
the port read from `Blitz2:acidlibs`; every column's title after Help was
`UCase$(String$)`.)

```
amiga_run --machine a500 --cold --set cpu_speed=real --set cpu_cycle_exact=true \
  --set cpu_memory_cycle_exact=true --set blitter_cycle_exact=true \
  --set cycle_exact=true --set floppy_speed=100 [--set floppy0=ADF] \
  --timeout 900 --dir WORK WORK/run.script
```

### The ADF

The build has no ADF yet (`hdftool` gets an ADF writer in the change
`first-release`, design D1). The two ADFs were made with the Workbench's
own tools in the emulator, no new code: an empty 901,120-byte file as
`floppy0`, then in a session `SYS:System/Format <TEST:cr DRIVE DF0: NAME
BB2C NOICONS` (`TEST:cr` a file with one newline, in a script with `.BRA
{`/`.KET }` so that `Execute` leaves the `<` alone), `Copy TEST:files/#?
DF0:`, `MakeDir DF0:userlibs`, and one session more that let the file
system write its bitmap. Checked on the host with `hdftool check` (passes)
and `hdftool cat` (every file byte-identical with the build's). OFS
(`DOS\0`), as Kickstart 1.3 reads without a mounted handler.

### The floppy

The port's files with `defaultdbug` **do not fit on an 880 KB OFS
floppy**: 1,803 blocks are needed, 1,756 are free on an empty disk
(`acidlibs` 589, `ted` 548, `blitz2-compiler` 478, `deflibs` 117,
`defaultdbug` 67, `blitz2` 3, `userlibs` 1; 488 data bytes per block, one
header block per file and one extension block per 72 data blocks). The
port's ADF without `defaultdbug` has 20 blocks (about 9.7 KB) free, the
prev's 43. The estimate in `first-release`'s design ("about 615 KB of 880
KB are used by the four files, so `defaultdbug` (about 32 KB) and the
icons fit") is out of date: `blitz2`, `blitz2-compiler`, `ted`,
`acidlibs` and `deflibs` are 831,844 bytes now (the original's four files
420,384). For the coordinator (first-release, D2 and D7).

Without `defaultdbug` both builds start and CREATE EXECUTABLE without a
message; the prev build, which loads it at the start, would read 32 KB
more there (about 3 s from floppy at the rate below).

## Result

Emulated seconds (ticks / 50):

| Step | Port, floppy | Prev, floppy | Port, hard disk | Prev, hard disk | Original, hard disk |
|---|---|---|---|---|---|
| start: `Run` to the end of loading (`settled`) | 70.0 | 56.9 | 14.8 | 3.4 | 3.0 |
| start: `Run` to the editor idle after the version requester | 76.9 | 63.8 | 21.8 | 10.4 | 10.0 |
| Help on `UCase$` | 1.96 | 0.44 | 0.52 | 0.46 | 0.44 |
| CREATE EXECUTABLE (menu to the editor idle) | 183.6 | 87.4 | 90.5 | 87.0 | 29.5 |
| the whole session from `Run` | 276.5 | 165.6 | 127.1 | 111.9 | 50.2 |

The second start row includes about 7 s of the driver (it waits until
the free memory has not changed for 2 s, answers the requester and waits
until the editor is idle; 6.9 s in every column), the Help and compile
rows about 0.2 s of its idle test. The compile row includes the file
requester for the executable's name. No compile asked a question, but
CREATE EXECUTABLE always compiles twice ("make smallest code" is set for
it, `main.c:928-929`, `compile.c:254-261`): the earlier statement here
that there was no second pass was wrong.

The causes below were found by the analysis `acidlibs-speed-analysis`
(decisions repository `tasks/`, main 316020824; probes in a scratch build
on its own floppy, where the baseline compile took 212.5 s against 183.6
s here), after this report's first version.

What the change costs, port against prev:

* Start: +13.1 s from floppy, +11.4 s from the hard disk. The start reads
  fewer bytes than before (no library code, no relocations, no help
  texts), but takes longer on both media, so the cost is not the floppy's
  transfer rate. It is CPU: of the 11.4 s on the hard disk, 9.8 s are
  `libhdr_compact` (`libhdr.c:335-423`: loops over all relocations per
  entry, 240,702 turns for `acidlibs`, and four to five walks of each
  header), 1.1 s the loader's split and walk, 0.6 s the 246 `Read` calls
  (two per library) instead of two for the file. Task 6.6 (design D13).
* CREATE EXECUTABLE: +96.2 s from floppy (more than double), +3.5 s from
  the hard disk. Per pass the compile reads each of the 39 libraries that
  are not resident (not 46) once, 34 to 10,086 bytes, 80,870 bytes per
  pass, at about 0.47 s each from floppy (not "2 s per library"), and it
  makes two passes: 78 reads, about 36.5 s. The rest is 525 reads of 2
  bytes in pass 1 at 102 places in 14 libraries: the default Libs Buffer
  (32 KB) is smaller than this source's 70 KB of library code, the copy of
  those libraries is cut, and every later read of a code word goes to the
  file (`libread`, `asmlibs.c:2343-2348`). They cost 3.2-3.5 s on the hard
  disk and 58-87 s from floppy (86.7 s on the analysis' disk, about 58 s
  on this report's by subtraction: derived). The design's estimate of
  3-15 s per compile did not count them. Task 6.7 (design D14).
* Help: 1.96 s from floppy against 0.44 s (the text is in memory in the
  prev build); 0.52 s from the hard disk.

For reference, the original compiles this source in 29.5 s; the port and
the prev build need about 87-91 s on the hard disk. That is the port's
compile itself (on 68000 without a cache, not part of this change: prev
and port are equal there).

Raw times (`time NAME TICKS`, ticks since 1978-01-01; the `mem` lines of
the steps are left out):

```
port, floppy:   r 4217336512 settled 4217340012 s 4217340355 l 4217340672 h0 4217341046 h1 4217341144 c0 4217341155 c1 4217350335
prev, floppy:   r 4217336562 settled 4217339409 s 4217339752 l 4217340068 h0 4217340441 h1 4217340463 c0 4217340474 c1 4217344843
port, hard:     r 4217265858 settled 4217266598 s 4217266946 l 4217267255 h0 4217267649 h1 4217267675 c0 4217267685 c1 4217272212
prev, hard:     r 4217273209 settled 4217273380 s 4217273727 l 4217274050 h0 4217274424 h1 4217274447 c0 4217274457 c1 4217278805
original, hard: r 4217301109 settled 4217301260 s 4217301608 l 4217301754 h0 4217302115 h1 4217302137 c0 4217302147 c1 4217303621
```

## Time limits for `first-release`'s floppy tests

**Not valid after tasks 6.6 and 6.7:** the table below is derived from
"about 2 s per library", which the analysis found wrong (0.47 s per
library and pass, 39 libraries, two passes, plus the 525 small reads),
and from the measured 184 s that includes those reads. It needs new
figures after 6.7; task 6.7 repeats this timing.

For the coordinator; the first-release emulator checks (design D6) run
the real editor from the ADF on the A500 without warp, so emulated and
wall time are the same. With a factor of 2 on the figures above:

| What | Measured (port, floppy) | Limit |
|---|---|---|
| start to the idle editor | 77 s | 160 s |
| one Help press on a library token | 2 s | 5 s |
| CREATE EXECUTABLE of another program | about 2 s per library it uses, plus its compile time from the hard disk | 30 s + 4 s per library + twice its compile time from the hard disk |
| CREATE EXECUTABLE of this source (46 libraries, 870 lines) | 184 s | 370 s |
| a session with boot, start and one such compile | about 290 s | 600 s |

A test that only starts the editor and compiles a small program (a few
libraries) fits in 300 s. On the A1200 machine (3.1, 68020) the CPU part
is shorter; the floppy part is the same.
