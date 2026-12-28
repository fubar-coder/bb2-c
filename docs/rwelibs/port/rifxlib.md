# rifxlib (66)

**What it does:** effects on planar bitmaps (Stephen McNamara,
Reflective Images, 1994–96). `ClearBitmap` and `FadeInBitmap` work line
by line with an alternating dither mask and a busy-wait delay; `ZoomX2`,
`ZoomX4` (optional x-only/y-only), `ZoomX8`, `ZoomyZoom` and `ReduceX2`
use lookup tables that init builds (1856 bytes through memlib
`globalloc`: reduce 256 bytes, x2 256 words, x4 256 longs, x8 16 longs;
`GetZoomTables` returns the address of the four table pointers);
`Derez`, `ZoomXY` (after `InitZoomXY`) and their `ScreenCopy` work on
lores bitmaps of 40 bytes per line; `ADDValue` = byte offset of x,y.

**Source / reference:** `rwelibsrc/FXLib/FX-Library13.bb`, BSS2
`RIFXLIB.OBJ` (the source builds to it byte for byte,
[README](../README.md) 3.1). C file: `libs/userlibs/rwe/rifxlib.c`.

**C:** the routines' set-up, with the original's arithmetic: word
arithmetic and the DBRA counts are kept (`do … while (n-- != 0)` = n+1
turns, 65536 for $FFFF), addresses are ULONGs as in the registers, the
variables keep their meaning across calls (e.g. `sbitdepth`, shared by
`Derez` and `ZoomXY`). `bit_add`, `dest_add` and the four `InitZoomXY`
values are one array, as they follow each other in the original, so the
unchecked plane stores run from one into the next the same way. memlib
is called with `BLITZ_ALIBJSR` (`TOK_globalloc`/`TOK_globfree`), 16 × 16
bit products with `bl_mulu_w` (MULU.w). `ClearBitmap` and
`FadeInBitmap` are plain C functions as entries (the original keeps only
a4-a6); `InitZoomXY`, `ZoomXY` and `ZoomyZoom`, whose original keeps
every register (`MOVEM.l d0-d7/a0-a6`), are behind thunks that keep
d0/d1/a0/a1, `Derez` keeps d1/a0/a1, `ADDValue` a0/a1.

**Assembler** (#1393: the library benchmark `bfx` measured the C loops
at 1.15 to 2.1 times the original's cycles; GCC has only a0-a2 and a6
as address registers here and kept line pointers on the stack):

* `ZoomX2`, `ZoomX4` (both entries), `ZoomX8` and `ReduceX2` are
  assembler entries in the original's form that keep every register
  like it (`MOVEM.l d0-d7/a0-a6`). In form only, not in result: a
  table index is doubled by `ADD.w` instead of `ASL`, the counts of a
  plane are in registers (the original's variables `xzoom`/`yzoom`
  have no counterpart), `ZoomX8` takes the two nibbles of a byte from
  one read, and `ReduceX2` runs two bytes per DBRA.
* The line loops of `ClearBitmap`, `FadeInBitmap` and `ZoomXY`, the
  masked line of `Derez` (derez values 3 to 17) and the 40-byte line
  copy of `Derez`, `ZoomXY` and their `ScreenCopy` are assembler blocks
  in the C functions. `ClearBitmap` and `FadeInBitmap` visit the same
  words in the same order as the original, but index the plane
  pointers by the word's offset in the line and move them once per
  line (the original moved every pointer after every word, `SUBQ.l
  #2,(a0)+` / `ADDQ.l #2,(a0)+`); their delay is the original's
  `SUBQ.l #1:BNE`. `ZoomXY` keeps xzoom - 1 in a register for the line
  (the original read `xzoom_value` per source bit).
* Otherwise only the thunks (`BLITZ_THUNK`).

**Fixed** (intended deviations, `docs/libs/deviations.md`, kind F):

* `ClearBitmap`, `FadeInBitmap` and `ZoomyZoom` read the depth as the
  byte `bm_Depth`; the original read the word at 4 (`bm_Flags:bm_Depth`),
  right only while `bm_Flags` is 0 (#670, test
  `rwe/rifxlib-depth-word-at-4`);
* `ClearBitmap` starts at the last word of the area (end-2, as its
  comment says); the original started at end-4, so every pass was one
  word too low, the last word of the area stayed and the last pass
  cleared the word before the area (before the bitplane for offset 0)
  (#668, test `rwe/rifxlib-clearbitmap-last-word`);
* with runtime error checking every command that counts the planes of a
  bitmap (`ClearBitmap`, `FadeInBitmap`, `ZoomX2`, `ZoomX4`, `ZoomX8`,
  `ReduceX2`, `ZoomyZoom`, `Derez`, `ZoomXY` - for `ZoomXY` the bitmaps of
  `InitZoomXY`) refuses a bitmap of depth 0 or more than 8: "Illegal
  BitMap Depth" (bitmaplib's text; the original has no error check
  area). The release code is unchanged (invalid arguments, D-005; the
  manual: "the maximum bitmap depth for these functions is 8"): depth 0
  runs the DBRA loops 65536 times (the word count of `ClearBitmap`,
  `FadeInBitmap`, `ZoomyZoom`, `Derez` and `ZoomXY`, whose
  `store_bitplanes` writes 65536 plane pointers over `bit_add`/`dest_add`
  and what follows) or 256 times (the byte count of the zooms and
  `ReduceX2`, through the plane pointers behind the bitmap object) (#947,
  test `rwe/rifxlib-depth-zero-derez`); the pointer arrays hold 16 longs
  each: `FadeInBitmap` stores two per plane in each, so from 9 planes on
  it runs from `bit_add` into `dest_add` and from `dest_add` over the
  four variables behind it, from 11 planes on beyond the 36 longs of the
  array; `ClearBitmap`, `Derez` and `ZoomXY` (one per plane) reach the
  variables from 17 planes on and go beyond the array from 21 on. Beyond
  the array the original overwrites the code of `InitZoomXY` (#674, test
  `rwe/rifxlib-plane-arrays-unchecked`);
* with runtime error checking `ClearBitmap` and `FadeInBitmap` refuse a
  delay of 0: "Delay must not be 0". The release code is unchanged (the
  manual: "don't pass 0"; D-005): the busy loop decrements before its
  test, so 0 means 2^32 turns per line (#669, tests
  `rwe/rifxlib-delay-zero`, `rwe/rifxlib-fadein-delay-zero`);
* with runtime error checking `ZoomyZoom` refuses a bitmap smaller than
  640 x 32 (fewer than 80 bytes per row or 32 rows): "ZoomyZoom needs a
  bitmap of at least 640 x 32". The release code is unchanged (D-005):
  it ignores the bitmap's size and always doubles 32 lines of 80 bytes
  in place (the left 40 bytes of each), so on a narrower bitmap the
  lines are not its rows and on a smaller one it writes behind the plane
  (#676, test `rwe/rifxlib-zoomyzoom-small`);
* `Derez` with a value ≥ 3 builds its mask table `myline` with 20 words
  (21 for some values); the source reserves 18, so in the original the
  19th goes over `myflag` and its pad byte, the 20th (and 21st) over the
  first instruction(s) of `ZoomXY` (`TST.w d0`, `BEQ …`; checked in the
  CD binary: `myline` at $F84, `_AsmZoom` at $FAA of the file). After
  such a `Derez`, `ZoomXY` of the original runs a mask word as its first
  instruction: for 3 `MOVE.l (a2),(a2)` ($2492, harmless while the long
  at a2 is not 0), for 5 `CLR.b (a0)` ($4210: a byte cleared wherever a0
  points, and the `BEQ` behind it leaves `ZoomXY` at once). The port's
  `myline` has room for 21 words (DIFF below), so its `ZoomXY` stays
  intact (#671: the port never had the defect, W6 decision Q6; test
  `rwe/rifxlib-derez-zoomxy`, `Derez` 5);
* `Derez`, declared with a result (`!acommand{#long}`), returns -1 when it
  worked and 0 when it did nothing (derez value 0); the original set
  none: d0 was whatever the routine left there (its d0 on entry for 0,
  the upper word of it and $FFFF for 1, the last long for 2, the last
  mask word swapped/the last source word for the others) (#672, W6
  decision Q3, test `rwe/rifxlib-derez-result`);
* with runtime error checking `ZoomXY` refuses to run without an
  `InitZoomXY`: "ZoomXY needs InitZoomXY". The release code is unchanged
  (D-005): with no bitmaps stored (before the first `InitZoomXY` of a
  run) `ZoomXY` reads a struct BitMap at address 0 (its depth a byte of
  the ExecBase pointer, its plane pointers the exception vectors) and
  writes through it (#1131, test `rwe/rifxlib-zoomxy-no-init`);
* init clears the `InitZoomXY` state (source and destination bitmap, the
  two offsets), as at the first load; the original kept the values of the
  run before, so a second run of a program from the editor used the
  bitmaps of the run before (perhaps freed) with a `ZoomXY` before its
  `InitZoomXY` (#1127; the libs test's second run);
* `Derez` and `ZoomXY` load the depth into `sbitdepth` as a whole word;
  the original set only its low byte (`MOVE.b` into `sbitdepth+1`), so
  after a depth-0 bitmap the upper byte stayed $FF for every later call
  (#675; seen only after a depth-0 call, which itself overruns the
  arrays: no test of its own).

Not bugs but limits the source names: `ZoomXY` and `Derez` (and
`ScreenCopy`) only for lores bitmaps (40 bytes per line).

Not a defect (#673): finit frees the tables but keeps the pointers. Every
init sets them anew, because memlib's `globalloc` never returns 0
(without memory it ends the program with "Out of Memory!"), so the stale
pointers are never used and finit never frees twice.

**DIFF:** `myline` has room for 21 words, so `ZoomXY` stays intact after
a `Derez` ≥ 3 (code that corrupts code cannot be translated; the mask
words read back are the same; #671 above). The overflow of the 36 pointer longs
(`FadeInBitmap` from 11 planes, the others from 21) lands on other
variables of the C build.

**Test** (`libs/tests/rwe/rifxlib.c`, snitch case "rwe rifxlib", with
memlib): each run loads one library set (the C build or the CD
original); the scenario writes its observations as cases, compared with
the expected data `libs/tests/expected/rwe_rifxlib.txt` recorded from the
original. Every routine is called – bitmaps in an arena (the same
pseudo-random contents before every call, 64-byte gaps around the
planes), the other registers markers; observed are the whole arena
afterwards, d0 where there is a result, and the kept registers (348
checks):

* the zooms and `GetZoomTables` before init (no tables: nothing
  happens);
* `GetZoomTables` after init: offsets of the four tables and their 1856
  bytes;
* `ADDValue` with x/y values including $8000/$FFFF (ASR.w) and garbage in
  the upper words;
* `ClearBitmap` and `FadeInBitmap`, both forms, with height/offset,
  depths 1–3, delay 1–3 (the word before the area included);
* `ZoomX2`, `ZoomX4` (both forms, `xy_select` 0–3 from -1(a2)), `ZoomX8`,
  `ReduceX2` with source/dest offsets (also odd), and with widths/heights
  that end them early (width < 8, -1, height 0, `ReduceX2` height 1);
* `ZoomyZoom` (also on a bitmap of another size);
* `InitZoomXY` + `ZoomXY` with 1,1 (screen copy) and factors up to 5,4,
  0 factors, garbage in the upper words;
* `Derez` 0, 1, 2 (two heights), 3, 4, 5, 7, 16, 17 (mask table), 18, 25,
  40 (bit by bit, 40 with the 21-word table), $FFFF0003 – after the
  `ZoomXY` tests (see above).

**Not covered:** delay 0 (2^32 turns; the error check of #669 has its
bug-orig tests), bitmaps with `bm_Flags` ≠ 0 (in
the original the depth word gives thousands of planes; the bug-orig test
`rwe/rifxlib-depth-word-at-4` covers the case), more than 8 planes, `ZoomXY`
after `Derez` ≥ 3 (the original's code is corrupt then; the bug-orig
test `rwe/rifxlib-derez-zoomxy` covers it, #671).
