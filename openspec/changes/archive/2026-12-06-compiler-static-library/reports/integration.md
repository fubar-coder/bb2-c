# Integration of compiler-static-library (task 5.1)

## Memory on the 1 MB A500 (design D12)

Measured by hand on 2026-12-06 (there is no `memdrv` tool in the tree;
acidlibs-on-demand is not built). Three builds:

* **port**: main d1efd9ea2 (`cmake --preset amiga
  -DBLITZ2_PREV=30b323aa8 -DTED_AB_COMBOS=R5,Cc`), `build/amiga/blitz2/`:
  the launcher `blitz2` (552 bytes of code), `ted` with the compiler
  linked in (code hunk 184,440 bytes, data 51,916, bss 13,552), the
  port's `deflibs` and `acidlibs`;
* **prev**: 30b323aa8, the prev build of the same configure
  (`build/amiga/prev/blitz2/`): `blitz2` (the compiler, code 141,352),
  `ted` (code 45,692), its `deflibs` and `acidlibs` (byte-identical to
  the port's);
* **original**: `BLITZ2/BLITZ2` 2.10, `DEFLIBS`, `ACIDLIBS` of the CD and
  the CD's `BLITZ2/TED` (see "Findings": the reference build of `ted.s`
  that R5 runs does not start on Kickstart 1.3).

All three get the CD's `DEFAULTDBUG`, `HELP` and `HELP.DAT` as
`blitz2:defaultdbug`, `help`, `help.dat`, so that the start loads the same
debugger in each.

### Method

* Machine: `amiga_run --machine a500 --cold --set chipmem_size=1 --set
  bogomem_size=2`: 68000, Kickstart 1.3, Workbench 1.3.5, 512 KB chip +
  512 KB slow memory (the `a500` machine itself has 1 MB + 1 MB; the
  emulator tools have no 1 MB configuration, the setting is that of
  `tasks/memory-analysis.md`). Slow memory is reported by `AvailMem` as
  `MEMF_FAST`. A 2 MB reference uses the `a500` machine unchanged.
* Source: `BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2` of the CD (21,564 bytes
  tokenised, a game, compiles with all three; about the size of the
  analysis' synthetic 19.8 KB source). It is read from a read-only
  volume, the executable is written to `TEST:` (not to `RAM:`, which
  would take memory).
* Driver: the throw-away `memdrv.c` of `tasks/memory-analysis.md`
  ("The measuring driver"), built unchanged in the scratchpad with
  libnix13 (8,488 bytes), started with `Run` before `blitz2:blitz2
  IN:src/ZOMBIES.BB2` from the CLI (stack 4000) with the steps `req main
  mem loaded menu 4 2 freq zombies TEST: cmain mem afterexe menu 0 9`.
  A sample is `AvailMem(MEMF_CHIP)`, `AvailMem(MEMF_FAST)` and both with
  `MEMF_LARGEST`. The driver's own process, seglist and stack stay
  allocated during the session (raw figures below; one instance costs about
  6.5 KB, the one running beside the program about 11 KB), equal for all three builds.
* Sample points:
  * **after start** (`requester`): the version requester is open and
    idle and the free memory has not changed for 2 s; the start is over
    (compiler, `ted`, deflibs, acidlibs, object, macro and constant
    buffers, the TED screen), the source is not loaded yet (TED loads
    it after OKEE DOKEE);
  * **after start and load** (`loaded`): OKEE DOKEE answered, no
    requester open, the main window idle (the source is in the editor);
  * **after CREATE EXECUTABLE** (`afterexe`): COMPILER/CREATE EXECUTABLE
    to `TEST:zombies`, the compile has ended and the main window is idle
    again;
  * **largest free block before `ted` is loaded**: a separate session
    with a stand-in for `blitz2:ted` (`memprobe`, 1,276 bytes, no
    startup code): at its entry it writes `AvailMem` (with
    `MEMF_LARGEST`) to `TEST:probe.txt` and returns failure. So the
    figure is taken at the moment `LoadSeg("blitz2:ted")` has returned,
    with only the stand-in's own seglist (one hunk of about 1.2 KB)
    allocated in place of `ted`, and without the driver. For the
    **port** this is inside the launcher: the launcher's seglist and
    process are there, nothing else of the program. For **prev** and the
    **original** this is inside the compiler at blitz2.s:1392
    (`main.c` `begin` of 30b323aa8): the compiler's hunks, its stack and
    the constant and macro buffers are allocated; deflibs, acidlibs, the
    object buffers and DEFAULTDBUG come after `ted`.

### Figures, 1 MB (512 KB chip + 512 KB slow), bytes (KB = 1024)

| Point | port | prev 30b323aa8 | port - prev | original |
|---|---|---|---|---|
| after boot, driver loaded: total (chip / fast) | 816,136 (451,856 / 364,280) | 816,160 (451,856 / 364,304) | -24 | 816,160 (451,856 / 364,304) |
| after start: total (chip / fast) | 59,512 (5,664 / 53,848) = 58.1 KB | 57,112 (5,664 / 51,448) = 55.8 KB | **+2,400** | 282,632 (182,608 / 100,024) = 276.0 KB |
| after start and load | not reached: "Not enough memory for operation!" | not reached: the same | - | 224,696 (188,320 / 36,376) = 219.4 KB |
| after CREATE EXECUTABLE | not reached | not reached | - | 157,016 (87,920 / 69,096) = 153.3 KB |
| largest free block before `ted` is loaded: chip / fast | 451,856 / 367,560 (358.9 KB) | 451,792 / 146,864 (143.4 KB) | (different moments, see method) | 451,792 / 285,728 (279.0 KB) |
| total free at that moment | 823,176 | 601,736 | | 740,904 |

At 1 MB the port and prev both end the start with about 5.5 KB of chip
memory and about 50 KB of slow memory free; loading the 21.5 KB source
then fails in both with TED's notice "Not enough memory for operation!"
(screen dump of both sessions) and the session goes no further. This is
the state `tasks/memory-analysis.md` measured (port 46 KB free after
start, the source does not load); it is unchanged by this change.

The largest free block for the port's `ted` is the whole slow memory
less the launcher (367,560 bytes), twice the code hunk of 184,440 bytes
that `LoadSeg` needs in one piece (D12's open point); chip memory has
one block of 451,856 bytes as well.

### Figures, 2 MB reference (1 MB chip + 1 MB slow), bytes

The same session on the unchanged `a500` machine, to compare the later
points that 1 MB does not reach:

| Point | port | prev | port - prev | original |
|---|---|---|---|---|
| after boot, driver loaded | 1,864,712 | 1,864,736 | -24 | 1,864,736 |
| after start | 1,108,088 (925,920 / 182,168) | 1,105,688 (925,920 / 179,768) | **+2,400** | 1,331,184 (925,920 / 405,264) |
| after start and load | 1,050,176 (931,632 / 118,544) | 1,047,752 (931,632 / 116,120) | **+2,424** | 1,273,224 (931,632 / 341,592) |
| after CREATE EXECUTABLE | 946,712 (800,272 / 146,440) | 944,288 (800,272 / 144,016) | **+2,424** | 1,205,544 (931,632 / 273,912) |
| lowest total during the compile (driver's `lowtotal`) | 941,792 | 939,576 | +2,216 | 1,204,224 |
| after quit | 1,853,632 | 1,853,632 | 0 | 1,853,608 |

The port has about 2.4 KB more free memory than prev at every point
(chip the same, the difference is in fast/slow memory), within the 3 KB
of task 5.1; the start is the only place it arises (load and compile
use the same amounts). Both give back everything at the end (no leak).
The original has about 218-260 KB more (acidlibs 219,020 against
282,800 bytes, compiler and TED smaller, no 48 KB compiler stack), as
in `tasks/memory-analysis.md`.

### Findings

* **R5's TED on Kickstart 1.3**: the reference build of `ted.s`
  (`build/amiga/programs/ted/ref/ted`, 57,060 bytes, the TED of the R5
  combination of `ted_ab_originals`) does not start on the A500 with
  Kickstart 1.3: with the CD's BLITZ2 2.10 the session returns at once
  to the CLI, without a version requester or screen (1 MB, driver
  running; reproduced once). The CD's own `BLITZ2/TED` (59,556 bytes)
  starts and was used for the original's column. Not analysed further;
  R5 runs on the A1200 in `ted_ab_originals`, so no test is affected.
* The two executables `TEST:zombies` of port and prev (144,412 bytes
  each, written from TED with runtime error checks on) differ in 1,808
  bytes: 32-bit values that follow the session's memory layout (the
  first at offset 44, after `TRAP #1`, `$00C66298` against `$00C19838`;
  the trap blocks the corpus masks). Not a result difference of the
  build; not checked further.
* After quit the total free memory is the same, but the largest slow
  block is 619,936 bytes for the port against 695,088 for prev
  (fragmentation of the free list, 2 MB run); no effect on a later start
  measured.

Logs and the driver sources: in the scratchpad of the measuring agent
(disposable, not kept).

## Acceptance

Clean rebuild of main without warnings; prev 30b323aa8, no PREV_INTENDED. `ctest --preset all`: 2870 of 2870 passed (1050 s). `ctest --preset bug-orig`: 19 failing on purpose (REPRODUCED or libs tests that fail by design), none in the areas this batch changed. `ctest --preset originals`: 1737 of 1739; `bug_orig_riseriallib_receiveblock_stop__receiveblock_stop_originals` passed on rerun; `bug_orig_freqlib_64_lines__tall_screen_originals` fails deterministically (the original's cell crashes, V4) and is being analysed.

### The freqlib case, settled

`bug_orig_freqlib_64_lines__tall_screen_originals` was not caused by this
batch: the tools of 30b323aa8 fail and pass exactly as main's. The
original overwrites the test driver's code (#160), and its end depends on
the saved machine state of the emulator session. The test and
`riseriallib-receiveblock-stop`, of the same class, now declare the end as
not defined (`abnormal = ["any"]`, tests/README.md "An original that
corrupts memory"), commit ea02f6b73; both sides pass, also on fresh
machine states.
