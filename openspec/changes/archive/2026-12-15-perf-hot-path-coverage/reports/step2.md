# Step 2: measured values

Per new loop: port (two runs, main d828b5115 plus the task's commit), target
(`perf_NAME.pass`, tag `orig`, two runs, after the reference build of the RWE
libraries), ratio port / target. A loop 10 % or more behind its target is
marked **behind**: it is listed for the coordinator, not fixed (design.md,
"Decisions of the user", 2).

## bfx

`tests/perf/bench/bfx.bas`, header `; @rwe rifxlib rigfxlib riamosfunclib`
(rigfxlib's token table needs riamosfunclib; without it the compiler says
"Token Not Found" at `FillPalette`). Two 320 x 256 x 3 bitmaps, the first
with a pattern the program draws, the second the target of every loop.

Set-up checks (design.md P4): `ClearBitmap`/`FadeInBitmap` with delay 0 do
not wait for frames, they hang (the delay is a busy loop of 2^32 turns,
#669, a refused value with runtime error checking); a delay of 1 is a
busy loop of one turn per line and measures the loops themselves, so
both loops are kept with delay 1. `MergeBitplanes` works only on a bitmap
object whose word 62 is 0 (it sets it to 1): bitmap 2 is freed with
`Free BitMap` and `Poke.w o+62,0` runs before each call (the Poke is in the
loop's value, in the port's and the original's alike); checked once by a
temporary program that the depth and the plane pointers of the target are
those of the merge.

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bfx.zoomx2` | 812236.1, 812229.0 | 496785.2 | 1.63 | 820362 | **behind**: rifxlib `zoomx2_c` |
| `bfx.zoomx4` | 453175.6, 453180.0 | 208880.2 | 2.17 | 457715 | **behind**: `zoomx4_c` |
| `bfx.zoomx8` | 469793.6, 469793.0 | 223748.7 | 2.10 | 474495 | **behind**: `zoomx8_c` |
| `bfx.zoomxy` | 24957499.1, 24959584.0 | 10706679.2 | 2.33 | 25209183 | **behind**: `asmzoom_c` (a bit at a time with gotos) |
| `bfx.reducex2` | 1064892.1, 1064520.0 | 631875.2 | 1.69 | 1075545 | **behind**: `reducex2_c` |
| `bfx.derez` | 1510334.1, 1509933.0 | 883426.2 | 1.71 | 1525441 | **behind**: `asmderez_c` (value 4) |
| `bfx.clearbitmap` | 2290852.1, 2290900.0 | 2110454.2 | 1.09 | 2313812 | within 10 % |
| `bfx.fadeinbitmap` | 3934100.1, 3934102.0 | 3374912.2 | 1.17 | 3973447 | **behind**: `fadein_c` |
| `bfx.cpucls` | 203025.7, 203025.4 | 78694.6 | 2.58 | 205059 | **behind**: rigfxlib `cpucls` |
| `bfx.mergebitplanes` | 1242.1, 1243.8 | 905.7 | 1.37 | 1260 | **behind**: rigfxlib `mergebitplanes_c` (with the Poke) |
| `bfx.paladjust` | 13720.0, 13719.9 | 13059.6 | 1.05 | 13861 | within 10 % |

Library for the coordinator's issues: rifxlib (`libs/userlibs/rwe/rifxlib.c`;
zoomx2, zoomx4, zoomx8, zoomxy, reducex2, derez, fadeinbitmap) and rigfxlib
(`libs/userlibs/rwe/rigfxlib.c`; cpucls, mergebitplanes). All C, no assembler
block (hot-path-coverage.md, rank 2).

## bbomb

`tests/perf/bench/bbomb.bas`, header `; @rwe blitzbomberslibtwo`. A
320 x 256 x 4 bitmap; the star table (64 stars, 6 bytes each: speed 40, 80
or 120, bit, offset; a negative speed ends it) and the 8 KB sprite image
(chip memory, eight table entries pointing at it) are built in memory by
`AllocMem_`. The target has no binary on the CD: it is the reference build
of the source (`ctest --preset originals -R '^rwe_refbuild$'`, 42 s, makes
`build/amiga/libs/userlibs/rwe/ref/blitzbomberslibtwo.obj`; without it the
orig pass is skipped).

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bbomb.starfield` | 11701.9, 11699.9 | 7499.5, 7499.3 | 1.56 | 11822 | **behind**: `drawstarfield_c` |
| `bbomb.drawbullet` | 1169.9, 1171.7 | 497.0, 496.8 | 2.36 | 1187 | **behind**: `bullet` (three rows of read-modify-write on four planes) |
| `bbomb.erasebullet` | 1215.5, 1215.4 | 497.0, 496.8 | 2.45 | 1231 | **behind**: `bullet` |
| `bbomb.killinvader` | 1773.6, 1773.6 | 1542.3, 1542.2 | 1.15 | 1795 | **behind**: `killinvader_c` |

Library for the coordinator's issue: blitzbomberslibtwo
(`libs/userlibs/rwe/blitzbomberslibtwo.c`, 207 lines of C, no assembler).

## bcopfx

`tests/perf/bench/bcopfx.bas`, header `; @rwe ricopperfxlib`. A CopList
(`InitCopList 0,44,256,3,8,32,4096`: 4096 custom copper instructions, no
display is shown; checked once with a temporary program: `GetCCOffset` is
2000 after 2000 `CopperMove`, the first instruction written is `$180,$fff`),
a split of 50 lines from `$000000` to `$FF8040`. `docolsplit` is
`CopperReset 0,0 : DoColSplit` (it appends to the custom space, so the space
starts again per call; the `CopperReset` is in the value, in the port's and
the original's alike), `redocolsplit` is `RedoColSplit` at offset 0, which
writes at a given offset and needs no reset. Targets: the reference build of
the source (no binary on the CD; `ctest --preset originals -R
'^rwe_refbuild$'`), the larger of two runs (`docolsplit` 32235.4 and 32253.4,
`coppermove` 279.7 and 277.7).

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bcopfx.docolsplit` | 50344.8, 50345.3 | 32253.4 | 1.56 | 50852 | **behind**: `c_docolsplit`, a 24 bit colour step per line |
| `bcopfx.redocolsplit` | 36744.2, 36743.1 | 25432.3 | 1.44 | 37115 | **behind**: `redocolsplit` |
| `bcopfx.coppermove` | 401.8, 401.8 | 279.7 | 1.44 | 409 | **behind**: `CustomMove` (a thunk and `getcustom` per call) |

Library for the coordinator's issue: ricopperfxlib
(`libs/userlibs/rwe/ricopperfxlib.c`, C, no assembler).

## btrk

`tests/perf/bench/btrk.bas`, header `; @rwe ciatrklib ritrackerlib`. The
module of bmod (`t111_song.mod`, speed 6: a new row every sixth call) is
read by the program into two chip buffers: the first for ciatrklib
(`DecodeModule 0,m0`, `ChangeTrackerVBlank`, `StartTracker`; ciatrklib's CIA
interrupt is switched off because its CIA timer is the benchmark's), the
second for ritrackerlib (`TrackInit`). `playtracker` and `trackplay` are one
tick per call, 2000 calls, the value per call (the mean over the ticks).

**The CIA interrupt's per-frame loop (task 3.2a, #1257):** `btrk.ciaint`
is bmod.vblmod's form for ciatrklib's CIA interrupt (`StartTracker` before
`ChangeTrackerVBlank`, the empty loop `lp` of 150200 iterations while the
interrupt plays `t111_song.mod`), with bmod's settle pattern: `VWait 300`
after the timer set-up, the guard line `btrk.settle`, `empty` last (after
`StopTracker`). The interrupt exists from the start of the program, so the
guard measures the idle interrupt (1218 to 1228 cycles per frame, the original
1311.5 to 1318.6; budget `1222~25`). The count 150200 is on a plateau
(150000 is on a step of 50). `btrk.ciaint` 5158.7 to 5163.0 over four
fresh-snapshot states (budget `5163~10`), the original with the fix of #450's
init 3529.6, 3529.6, 3529.4: the port is **1.46 times the original, behind**
(an issue by the round rule for gaps of 10 % or more). `playtracker` 3658.6 to
3659.0 (budget 3699, target 2246.6, 1.63) and `trackplay` 17193.9 to 17194.2
(budget 17370, target 15999.6, 1.07; before 17219 and 16025.2) were measured
again with the new baseline.

**Set-up that does not work (design.md P4), for the original only:**
`LoadTrackerModule` (the planned set-up) crashes the original on the a500
(`OpenFromLock`, dos.library V36, Kickstart 1.3: #1146), so the module is
read by the program and given to `DecodeModule`.

**The original's ciatrklib ends at its start on the a500: #450.** Its init
(`_inittrackerlib`, `SetCIAInt`, `'TryTimerA`; `CIATrackerLib1.bb` lines 336,
718, 748-749, 768) reads a long at address 1 (`2039 0000 0001` at offset
0xc8a of the reference `ciatrklib.obj`): an address error on a 68000/68010,
so every program that links the original ciatrklib dies at start
("Software error - task held"), whichever command the program calls first.
With only those 6 bytes replaced
by `MOVEQ #0,D0; NOP; NOP` (`70004e714e71`) the original runs on the a500,
the whole program included. By the user's decision (perf-follow-ups, entry
"ciatrklib: a patched original as target, #450 completed") the target of
`playtracker` is the original with exactly that fix, the play routine
untouched: the header line `; @orig-patch` of `btrk.bas` gives the orig pass
a copy made by `tools/bytepatch` (target `perf_orig_patched`; the tool fails
if the reference's bytes at 0xc8a are not the expected ones). Two runs of the
pass `perf_btrk.pass` with the tag orig: `playtracker` 2245.8, 2245.9;
`trackplay` 16025.2, 16025.2 (the whole program).

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `btrk.ciaint` | 5158.7 to 5163.0 | 3529.6 | 1.46 | 5163~10 | **behind** (per frame; the CIA interrupt of ciatrklib, the original with the fix of #450's init) |
| `btrk.playtracker` | 3658.6 to 3659.0 | 2246.6 | 1.63 | 3699 | **behind**: the original with the fix of #450's init (patched reference) |
| `btrk.trackplay` | 17193.9 to 17194.2 | 15999.6 | 1.07 | 17370 | within 10 % |
