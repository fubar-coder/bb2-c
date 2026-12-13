# Timing from floppy and hard disk (task 6.3, design D10)

The start, one Help press on a library token and CREATE EXECUTABLE of the
memory test's source, timed by the emulated clock, with `Blitz2:` on an
ADF in `DF0:` at real drive speed and on the hard disk, for the port, the
prev build and (for reference) the CD's BB2 2.10. Reported, not judged
(spec `testing/memory-measurement`, "Compile time from floppy and from
hard disk"). Measured on 2026-12-12 (task 6.3), again after tasks 6.6
and 6.7 (the linear compaction and the entry table, design D13 and D14)
and on 2026-12-13 after task 6.8 (the measuring pass without library
code, design D15).

## Columns

| Column | What |
|---|---|
| port | task 6.8 (the commit "blitz2: measure pass 1 of make smallest code without library code"; `build/amiga/blitz2/`) |
| port after 6.6/6.7 | `b43184630`, before task 6.8 |
| port before 6.6/6.7 | main `2ce171259`, the measurement of task 6.3 |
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
`first-release`, design D1). The ADFs were made with the Workbench's
own tools in the emulator, no new code: an empty 901,120-byte file as
`floppy0`, then in a session `SYS:System/Format <TEST:cr DRIVE DF0: NAME
BB2C NOICONS` (`TEST:cr` a file with one newline, in a script with `.BRA
{`/`.KET }` so that `Execute` leaves the `<` alone), `Copy TEST:files/#?
DF0:`, `MakeDir DF0:userlibs`, and one session more that let the file
system write its bitmap. Checked on the host with `hdftool check` (passes)
and `hdftool cat` (every file byte-identical with the build's). OFS
(`DOS\0`), as Kickstart 1.3 reads without a mounted handler. For the
measurement after 6.7 the port's ADF was made again the same way with
the files of `b43184630` (`ted` and `blitz2-compiler` changed; 14 blocks
free), and for the measurement after 6.8 with the files of that commit
(9 blocks free); the prev's ADF is the one of task 6.3. Where a file lies on the
disk changes the floppy figures (the analysis' own disk took 212.5 s for
the compile that took 183.6 s on the report's).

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

| Step | Port, floppy | Port after 6.6/6.7, floppy | Port before 6.6/6.7, floppy | Prev, floppy | Port, hard disk | Port after 6.6/6.7, hard disk | Port before 6.6/6.7, hard disk | Prev, hard disk | Original, hard disk |
|---|---|---|---|---|---|---|---|---|---|
| start: `Run` to the end of loading (`settled`) | 64.3 | 61.7 | 70.0 | 56.9 | 9.5 | 9.0 | 14.8 | 3.4 | 3.0 |
| start: `Run` to the editor idle after the version requester | 71.1 | 68.5 | 76.9 | 63.8 | 16.4 | 15.9 | 21.8 | 10.4 | 10.0 |
| Help on `UCase$` | 2.00 | 1.86 | 1.96 | 0.44 | 0.48 | 0.48 | 0.52 | 0.46 | 0.44 |
| CREATE EXECUTABLE (menu to the editor idle) | 105.9 | 121.5 | 183.6 | 87.5 | 87.9 | 88.9 | 90.5 | 87.5 | 29.5 |
| the whole session from `Run` | 192.9 | 205.9 | 276.5 | 165.7 | 119.0 | 119.4 | 127.1 | 112.5 | 50.2 |

The prev columns were measured again with the port's new figures each
time; they differ from those of task 6.3 by at most 0.4 s (the table has
those of 2026-12-13). The original was not
measured again (unchanged).

The second start row includes about 7 s of the driver (it waits until
the free memory has not changed for 2 s, answers the requester and waits
until the editor is idle; 6.9 s in every column), the Help and compile
rows about 0.2 s of its idle test. The compile row includes the file
requester for the executable's name. No compile asked a question, but
CREATE EXECUTABLE always compiles twice ("make smallest code" is set for
it, `main.c:928-929`, `compile.c:254-261`).

What task 6.8 changed (port against the port after 6.6/6.7):

* CREATE EXECUTABLE: -15.6 s from floppy (121.5 -> 105.9 s; the
  analysis expected about 104 s), -1.0 s from the hard disk (88.9 ->
  87.9 s, prev 87.5 s). The measuring pass reads no library file: a
  debug count (not committed) in the hard disk session gives pass 1 0
  reads of the library file and 0 copies of a library whose code is in
  the file (7 copies of libraries whose code is in memory: deflibs and
  the `LIBF_CONSTOK` ones), pass 2 39 reads of 80,870 bytes and 46
  copies.
* Start: +0.5 s from the hard disk (9.0 -> 9.5 s; the tokejsr tables are
  built at load, design D15), +2.6 s from floppy (61.7 -> 64.3 s; `ted`
  is 816 bytes larger, and the ADF made anew places the files
  differently: 9 blocks free against 14; see "The ADF"). A first build
  of the table that looked for doubles over all earlier relocations took
  1.2 s at the start from the hard disk; the table builder now keeps the
  first 64 entries of a library to compare with (no library of
  `acidlibs` has more than 33 `tokejsr` relocations).
* Help: unchanged (2.00 against 1.86 s from floppy: the disk's layout).

What the change costs, port against prev, after task 6.8 (after tasks
6.6 and 6.7 in brackets):

* Start: +7.4 s from floppy (+4.7 s), +6.1 s from the hard disk (+5.6 s).
* CREATE EXECUTABLE: +18.4 s from floppy (+33.8 s), +0.4 s from the hard
  disk (+1.5 s): the 39 library reads of pass 2 (about 0.47 s each from
  floppy), which prev does not make (it holds the code from the start).

Before task 6.8, port against prev, after tasks 6.6 and 6.7 (before
them in brackets):

* Start: +4.7 s from floppy (+13.1 s), +5.7 s from the hard disk
  (+11.4 s). Task 6.6 made `libhdr_compact` linear (design D13); what is
  left on the hard disk is the compaction's single walk and checks, the
  loader's split and walk and the entry tables (6.7), and the 246 `Read`
  calls instead of 2 (S2 and S3 of the analysis, not taken). From floppy
  the port reads fewer bytes than prev (no code, relocations or help
  texts), which takes back part of that.
* CREATE EXECUTABLE: +33.8 s from floppy (+96.2 s), +1.5 s from the hard
  disk (+3.5 s). Task 6.7's entry table answers the 525 reads of 2 bytes
  of pass 1 (a debug count, not committed: 525 reads of up to 4 bytes in
  pass 1, all from the table, none from the file; pass 2 has none). What
  is left is the 78 library reads of the two passes (39 libraries,
  about 0.47 s each from floppy: the analysis' floor of prev + 37 s,
  outside the change, design D14).
* Help: 1.86 s from floppy against 0.44 s (the text is in memory in the
  prev build); 0.48 s from the hard disk. Unchanged by 6.6 and 6.7.

For reference, the original compiles this source in 29.5 s; the port and
the prev build need about 87-89 s on the hard disk. That is the port's
compile itself (on 68000 without a cache, not part of this change: prev
and port are equal there).

The causes of the figures before 6.6/6.7 were found by the analysis
`acidlibs-speed-analysis` (decisions repository `tasks/`, main
316020824): of the start's +11.4 s on the hard disk, 9.8 s were
`libhdr_compact` (loops over all relocations per entry, 240,702 turns for
`acidlibs`, and four to five walks of each header), 1.1 s the loader's
split and walk, 0.6 s the 246 `Read` calls; of CREATE EXECUTABLE's
+96.2 s from floppy, the 525 reads of 2 bytes in pass 1 at 102 places in
14 libraries (58-87 s; the default Libs Buffer of 32 KB is smaller than
this source's 70 KB of library code, so the copies of those libraries
are cut) and the 78 library reads (36.5 s).

Raw times (`time NAME TICKS`, ticks since 1978-01-01; the `mem` lines of
the steps are left out). After 6.8:

```
port, floppy:   r 4218657210 settled 4218660423 s 4218660765 l 4218661082 h0 4218661457 h1 4218661557 c0 4218661568 c1 4218666862
prev, floppy:   r 4218618011 settled 4218620858 s 4218621200 l 4218621516 h0 4218621891 h1 4218621913 c0 4218621924 c1 4218626297
port, hard:     r 4218667610 settled 4218668084 s 4218668432 l 4218668754 h0 4218669130 h1 4218669154 c0 4218669164 c1 4218673559
prev, hard:     r 4218633760 settled 4218633929 s 4218634278 l 4218634599 h0 4218634976 h1 4218634999 c0 4218635009 c1 4218639385
```

After 6.6 and 6.7 (`b43184630`):

```
port, floppy:   r 4218184012 settled 4218187097 s 4218187439 l 4218187757 h0 4218188129 h1 4218188222 c0 4218188232 c1 4218194307
prev, floppy:   r 4218184011 settled 4218186863 s 4218187206 l 4218187523 h0 4218187896 h1 4218187918 c0 4218187929 c1 4218192313
port, hard:     r 4218195410 settled 4218195861 s 4218196204 l 4218196528 h0 4218196903 h1 4218196927 c0 4218196937 c1 4218201381
prev, hard:     r 4218195410 settled 4218195578 s 4218195926 l 4218196246 h0 4218196623 h1 4218196646 c0 4218196656 c1 4218201025
```

Task 6.3 (main `2ce171259`):

```
port, floppy:   r 4217336512 settled 4217340012 s 4217340355 l 4217340672 h0 4217341046 h1 4217341144 c0 4217341155 c1 4217350335
prev, floppy:   r 4217336562 settled 4217339409 s 4217339752 l 4217340068 h0 4217340441 h1 4217340463 c0 4217340474 c1 4217344843
port, hard:     r 4217265858 settled 4217266598 s 4217266946 l 4217267255 h0 4217267649 h1 4217267675 c0 4217267685 c1 4217272212
prev, hard:     r 4217273209 settled 4217273380 s 4217273727 l 4217274050 h0 4217274424 h1 4217274447 c0 4217274457 c1 4217278805
original, hard: r 4217301109 settled 4217301260 s 4217301608 l 4217301754 h0 4217302115 h1 4217302137 c0 4217302147 c1 4217303621
```

## Time limits for `first-release`'s floppy tests

Recomputed after task 6.8 from the port's floppy figures above, for the
coordinator; the first-release emulator checks (design D6) run the real
editor from the ADF on the A500 without warp, so emulated and wall time
are the same. With a factor of 2 on the figures above:

| What | Measured (port, floppy) | Limit |
|---|---|---|
| start to the idle editor | 71.1 s | 145 s |
| one Help press on a library token | 2.0 s | 5 s |
| CREATE EXECUTABLE of another program | about 0.5 s per library of `acidlibs` it uses that is not `LIBF_CONSTOK` (read once, in pass 2), plus its compile time from the hard disk | 30 s + 1 s per such library + twice its compile time from the hard disk |
| CREATE EXECUTABLE of this source (39 libraries read from the file, 884 lines) | 105.9 s | 215 s |
| a session with boot, start and one such compile | about 193 s from `Run`, plus the boot | 400 s |

A test that only starts the editor and compiles a small program (a few
libraries) fits in 200 s. On the A1200 machine (3.1, 68020) the CPU part
is shorter; the floppy part is the same. Where the files lie on the disk
moves the floppy figures by seconds to tens of seconds (see "The ADF").
