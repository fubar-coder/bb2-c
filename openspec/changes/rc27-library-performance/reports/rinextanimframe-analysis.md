# RINextAnimFrame ANIM5 against the original (#1253): analysis of 2026-12-04

Analyst report (static: disassembly, hand-counted 68000 timings and the op
statistics of the benchmark's file; no emulator run, nothing built in
`build/amiga`), reconciled with the measured totals: original 210123
cycles per frame, port 249901 at `-Os`, 227854 at `-O2`.

## Result in short

- 97 % of the port's extra cycles are in the three op paths of `plane5`
  (rianimlib.c:646-677) and are compiler-specific: gcc 16.2-rc27 code for
  the C form, not work the original does not do. The algorithm, the data
  layout and the inner byte loops (26 cycles per run byte, 30 per copy
  byte) are the original's.
- 3 % (about 1230 cycles per frame) are structural: the C call per plane
  (stack arguments, `movem`), the thunk and the frame entry with the
  fixes. The fixes add about 300 cycles per frame, all before the plane
  loop; none is inside it.
- The best C form found (-Os, two `__asm__("")` barriers more) is
  estimated at 1.04 of the original; an assembler block in the form of the
  ANIM7 block at 0.93 to 0.95, with a skip table 0.89, with unrolled
  run/copy loops 0.74 to 0.85.

## Facts

- Benchmark `tests/perf/bench/banim.bas`: INTRO.ANIM is 320 x 256 x 3,
  14 frames, every delta ANHD + DLTA (no CMAP: ILBMPalette is not on the
  path), operation 5, all three planes with data. Frames 3 to 14 have
  DLTA lengths 1220 to 4406 bytes (banim.bas:3 and the brief say 1158 to
  2930: that is frames 2 to 4).
- Means per frame over frames 3 to 14 (scratch script, parse checked
  against the plane offsets of every DLTA): 120 columns, 38.25 empty,
  81.75 with ops; 343.17 skips, 324.58 runs with 2835.08 bytes (8.7 per
  run), 261.75 copies with 1547.58 bytes (5.9 per copy). Every column
  with ops covers all 256 rows and ends with a skip.
- Original source: `archive/aminet/amibl2src/rwelibsrc/ANIMLib/Anim-Library3.bb`
  (tokenised; `.UnpackAnim5` and its `'unpackaplane`). The CD binary
  `archive/cd/ultimate-blitz-basic-2.1/BSS2/REDBLITZLIBS/LIBRARIES/USERLIBS/RIANIMLIB.OBJ`
  is that source: `_NextAnimFrame` code offset 0x4d4-0x5ae, `UnpackAnim5`
  0x72e-0x77c, the plane decoder 0x77e-0x7e2 (file offset + 0x20).
- Port: `libs/userlibs/rwe/rianimlib.c`, `plane5` :646-677, `unpackanim`
  :780-838 (its ANIM5 plane loop :831-837), `c_NextAnimFrame` :927-986,
  the thunk :998. A hand compile with the flags of
  `build/amiga/compile_commands.json` gives the built code (text
  identical to `rwe-1999-rianimlib.dir/rianimlib.c.obj`, the `-O2`
  profile). Text sizes: `-Os` 2396 bytes, `-Os
  -freorder-blocks-algorithm=simple` (the size profile now) 2400, `-O2`
  2568.
- The 249901 was measured with the plain `-Os` of rc27 (STC block
  layout). The size profile of today adds
  `-freorder-blocks-algorithm=simple` (cmake/BlitzLibrary.cmake:95): a run
  loses a `bra` (-10), a skip gains one (+10); the model gives the same
  total within 200 cycles (249.8 k).

## Cycle table: per part

Cycles on a 68000; `mulu.w` with the bitmap's 40 bytes per row as source
is 42 in both. "run" and "copy" are the fixed part of an op, the bytes
come on top.

| part | original | port -Os (STC) | port -O2 | per frame (mean) |
|---|---|---|---|---|
| empty column | 38 | 44 | 44 | 38.25 |
| column with ops, outside the ops | 38 | 44 | 48 | 81.75 |
| skip | 114 | 132 | 116 | 343.17 |
| run, fixed | 60 | 108 | 94 | 324.58 |
| copy, fixed | 74 | 130 | 86 | 261.75 |
| per run byte | 26 | 26 | 26 | 2835.08 |
| per copy byte | 30 | 30 | 30 | 1547.58 |
| per plane (loop, call, entry, exit) | 154 | 362 | 370 | 3 |
| per frame outside the planes | 808 | 1416 | about 1416 | 1 |

## Reconciliation

Model = loops + fixed part + 300 (the Blitz call of the benchmark loop,
the same compiled code for both; a guess), times 1.0288 (measured / model
of the original; FNSPrint had 1.037; guess: the interrupts of the
benchmark's Blitz mode).

| | loops | fixed | model | x 1.0288 | measured | off |
|---|---|---|---|---|---|---|
| original | 202665 | 1270 | 204235 | 210123 | 210123 | (fitted) |
| port -Os (STC) | 239800 | 2502 | 242602 | 249596 | 249901 | -0.12 % |
| port -Os simple | 239986 | 2502 | 242788 | 249787 | - | |
| port -O2 | 218575 | 2526 | 221401 | 227784 | 227854 | -0.03 % |

## Where the extra cycles go (-Os against the original, per frame)

| part | diff per unit | per frame | class |
|---|---|---|---|
| run, fixed part | +48 | +15580 | compiler |
| copy, fixed part | +56 | +14658 | compiler |
| skip | +18 | +6177 | compiler |
| columns | +6 | +720 | compiler |
| run and copy bytes | 0 | 0 | - |
| per plane | +208 | +624 | structural (C call convention) |
| per frame | +608 | +608 | structural (thunk, two `movem` frames, fixes) |
| sum (model) | | +38367 | x 1.0288 = 39470; measured 39778 |

The op paths in detail (port -Os, STC):

| cause | run | copy | skip | class |
|---|---|---|---|---|
| the op loop is tested at its top: `tst.b n : beq` plus a `bra` back, against `subq.b : bne` (the `if (!n) continue` and the `do ... while (--n)` are merged into one `while (n)`; -Os does not copy the loop header) | +12 | +12 | +12 | compiler |
| a `bra` to the shared loop tail (block layout) | +10 | +10 | 0 | compiler |
| run: the three `*ops++` become `(a0)`, `1(a0)`, `2(a0)` and a second pointer `d6 = a0 + 3`, moved back after the loop | +24 | | | compiler |
| copy: the source runs in a second register (a2), ops is recomputed behind the loop (`andi.l #255 : lea 1(a0,d0.l)`) | | +32 | | compiler |
| the op is loaded with `move.b (a0),d0` and `addq.l #1,a0` apart (the run path wants a0 unchanged) | | +8 | +8 | compiler |
| the count as a word: `andi.w #255` or `clr.w : move.b`, against one `moveq #0` per op | +4 | +4 | | compiler |
| skip: `andi.l #255,d0` (16) against `moveq : move.w` | | | +8 | compiler |
| dispatch: `tst.b : bge` and short branches against `btst #7 : bne.w`, `beq.w` (here the port is faster) | -2 | -10 | -10 | - |
| sum | +48 | +56 | +18 | |

`-O2` copies the loop header and keeps one pointer in the copy loop: run
+34 (the second pointer stays, +24; `andi.w` +4; `bra` +10; branches -4),
copy +12, skip +2. That is the whole gain of the speed profile here
(21200 cycles per frame for 172 bytes).

Per frame outside the planes (+608): thunk 102 (`movem` of 3 registers,
`jsr`, `rts`); `c_NextAnimFrame` and `unpackanim` save 8 and 5 registers
(248 with the restores; the original saves 14 once, 244); the stack
arguments and the call of `unpackanim` about 60; the rest is the fixes.

## The fixes add no hot-path work

All are per frame, before the plane loop; `plane5` has none.

| fix | where | cycles per frame (ANIM5, hand count) |
|---|---|---|
| #1120 DLTA and plane offsets inside the frame | rianimlib.c:794-805 | about 195 (deviations.md:895 measured +195) |
| #1117 frame and ANHD step inside the frame | :946-947, `framestep` :872-879 | about 80 |
| #505 pad byte, bit test per step | :943, :878 | about 40 (two steps without CMAP) |
| #504 column count by decoder kind | :821 | about 0 (an indexed load against the original's `asr.w #3 : subq` per frame) |
| #507, #509, #511, #512, #1107, #1119 | RIAnimInit or init | 0 |
| #506, #515, #1116 | branch conditions, cold paths | 0 |

Together about 300 cycles, 0.14 % of a frame. Nothing to move out; the
only candidate is the plane call (below, proposal 6).

## Contrast: ANIM7

`plane7`/`plane7short` are the assembler block `ANIM7_PLANE`
(rianimlib.c:687-727), inline in `planes7`, one call per frame. Its op
paths are the original's with `beq`/`bmi` straight from the `move.b`
(skip 92, run 60, copy 60 by the same count; the original's ANIM7 loop has
the `btst #7` form of its ANIM5 loop). deviations.md:886 gives 97440.8
before the fixes #1120 and #1121 (below the original's 98231) and 98288
with them (:895, :896: +463, +130): the block wins about 800 cycles per
frame over the original, the fixes use them up. So the same
per-frame overhead that ANIM5 has is invisible there; ANIM5 differs only
in the decoder being C.

## Scratch experiments (compile only, -Os simple unless noted)

All in `plane5` only, the rest of the file unchanged; cycles by hand
count, totals by the model.

- V1: `__asm__("" : "+a"(ops))` behind every `*ops++` (the trick the
  function has for `dst`): the post-increments stay, one pointer. Run 86,
  copy 102, skip 130; the top-tested op loop stays. At `-O2` the barriers
  make it worse (pointer moved between a1 and a6 around every load).
- V2: the op count as a word, `k--` ... `while (k-- != 0)`: gcc merges the
  guard and the loop again, no `dbf`.
- V3: V2 with a barrier `__asm__("" : "+d"(k))` behind `k--`: the op loop
  becomes a `dbf` (10 instead of `subq : bne` 14). Op as a long: run 70,
  copy 86, skip 114; columns 48 and 54. Estimate 219.7 k, 1.045.
- V4: V3 with the op as a byte: run 62, copy 78, skip 122 (`andi.l
  #255`). Estimate 217.7 k, 1.036; text 2384 bytes (16 less than now at
  -Os). What stays behind the original: `tst.b` behind each `move.b`
  (gcc does not use the flags of the load), `andi.w #255` per count, a
  `bra` in copy and skip, the 16-cycle zero extension of the skip.
- The forms are fragile: V1 to V4 differ by a type or one barrier and
  move by 2 to 9 %; `-O2` and `-Os` want opposite forms.

## Fix proposals (estimates from the model, not measured)

| # | proposal | kind | est. cycles per frame | vs original | size |
|---|---|---|---|---|---|
| 1 | assembler block for the ANIM5 plane in the form of `ANIM7_PLANE` (byte moves, the column step 1, no data pointer; `beq`/`bmi` from the load), inline in the plane loop; rianimlib back to -Os | assembler, original's algorithm | 198800 | 0.946 | about -100 bytes against -O2 |
| 2 | 1 with the copy count by `sub.b` of a register holding $81 and `moveq #0` only behind a run or copy loop (skip 88, copy 52) | assembler, instruction level | 195300 | 0.929 | as 1 |
| 3 | 2 with the skip through a table of 128 longs (op x BytesPerRow; `add.w : add.w : adda.l (table,d0.w)` 28 against `mulu : adda` 50), rebuilt when BytesPerRow differs from the table's (one compare per frame) | structural (data), assembler | 187500 | 0.892 | +512 bytes BSS, about +40 code |
| 4 | 3 with run and copy unrolled by 8 with a computed entry | structural, assembler | 179000 | 0.852 | about +100 bytes |
| 5 | 3 with run and copy as chains of 256 moves entered by a computed jump (16 and 20 cycles per byte, no `dbf`) | structural, assembler | 155700 | 0.741 | about +2 KB code |
| 6 | C only: V4 (word op counter with a barrier, post-increment barriers), -Os | C form | 217700 | 1.036 | -16 bytes against -Os now |
| 7 | as now: C at -O2 | profile | 227854 (measured) | 1.084 | +172 bytes against -Os |
| 8 | add-on to 6 or 7: `plane5` inline in the plane loop | C form | about -600 | -0.003 | not tried: the note at rianimlib.c:753-755 says the loop then loses its registers |

Ranking: 2 (or 1 if the block shall stay textually parallel to
`ANIM7_PLANE`, e.g. one macro with a byte size and without the data
pointer), then 3 as a second step once 2 is measured. 6 does not reach
the requirement's 1 to 2 % and is fragile; 7 is what is built. 4 gains
little for its code (runs average 8.7 bytes, copies 5.9; the entry costs
about 46). 5 is the largest gain and nearly doubles the library; by D-032
a hot-path gain can justify size and few programs link rianimlib, so it
is the user's call, not a technical one.

Not proposed: leaving out the multiply of a column's last skip (every
column of INTRO.ANIM ends with one, 81.75 dead `mulu` per frame). The test
before the multiply costs 8 cycles on every other skip; net -1800 cycles
(0.9 %) for this file, a loss for files without trailing skips, and
nothing once the skip is a table load.

## What a fix has to keep, and what is open

- The requirement "C first, assembler where C stays behind" is met for a
  block: C is measured at 1.084 (-O2) and 1.19 (-Os), the best C form
  found is estimated at 1.036. The block keeps the original's algorithm
  (1, 2) or a faster one to be shown by measurement (3 to 5).
- Fixes at the entry: all stay in `unpackanim` and RIAnimInit; the block
  takes the column count from `deltacolumns` (#507, #504). BUG(orig)
  #508 (a run or copy count of 0 is 256) must stay: `subq.b #1` on a
  register that is 0 above the byte and `dbf` on the word, as in
  `ANIM7_PLANE`; for 5 the chains must have 256 entries or a count of 0 a
  path of its own.
- Registers: a3 to a5 are fixed; the block needs three address registers
  (ops, column, destination; a0 to a2) and for 3 a fourth (a6, free in
  `unpackanim`, saved by `c_NextAnimFrame`'s frame).
- Test under the requirement (a library test case the original and the C
  build both pass): the `libs_emulator` scenario of `rwe_rianimlib`
  decodes ANIM5 skip, copy and run in two planes (libs/tests/rwe/rianimlib.c:187-215).
  Its head names runs of 0 as not covered (:37; #508 has the bug-orig
  test `rianimlib-delta-count-zero`), and its runs and copies are 1 and 2
  rows long: a block with a table (3) needs a second bitmap width in a
  test (the rebuild), a block with unrolled loops or chains (4, 5) the
  counts around the unroll step and 1, 127, 255 and 0.
- The skip table of 3 holds longs so that it is valid for every
  BytesPerRow; a word table (22 instead of 28 cycles) only up to 258
  bytes per row.
- The budget of `banim.anim5` in `tests/perf/budgets.txt` (230138) and
  the profile (`ACIDLIBS_SPEED`-like entry of rianimlib; spec
  "The speed profile" names rianimlib) change with the fix: with a block
  for ANIM5 both decoders are assembler and -O2 gains only about 0 to 30
  cycles per frame on the frame entry, so the library can go back to -Os;
  the spec text then needs the edit.
- Open: the factor 1.029 between model and measurement is fitted, not
  explained; the estimates above carry it. The per-frame part of the
  proposals (1750 to 1770) is a rough count (the plane loop around the
  block is not written).
- For the coordinator: banim.bas:3 gives the DLTA sizes of frames 2 to 4;
  the frames measured are 3 to 14 (1220 to 4406 bytes).
