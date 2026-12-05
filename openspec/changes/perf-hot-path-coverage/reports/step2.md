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
