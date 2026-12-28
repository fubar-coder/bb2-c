# Step 4 (without bcode and bunpack): measured values

As in `step3.md`: port from five runs of main 9bf554d00 plus the task's
commit (the range), target from two runs of `perf_NAME.pass` with the tag
`orig` (the CD's libraries, or for an `@rwe` program the reference build
after `ctest --preset originals -R '^rwe_refbuild$'`; the larger value),
ratio port / target, **behind** for 10 % or more. Both programs are new, so
there are no earlier lines to measure before and after. No loop spread by
more than its budget margin: every budget is plain (the larger value plus
1 %, rounded up, plus 3).

## blist

`tests/perf/bench/blist.bas`, header `; @rwe rilinkedlistlib
riamosfunclib` (rilinkedlistlib copies with riamosfunclib's `CopyByte`). List
0 holds 50 copies of a NEWTYPE of two Longs (`InitList`, then
`AddLastListItem` and `SetListItem` per node, in Amiga mode); two Long
arrays of 1001 elements for `CopyLong` and `FillMem`.

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `blist.nextlistitem` | 320.8 | 197.9 | 1.62 | 328 | **behind**: rilinkedlistlib NextListItem (per call, 50 per walk) |
| `blist.getlistitem` | 1169.5 to 1169.6 | 620.1 | 1.89 | 1185 | **behind**: GetListItem (the copy through `CopyByte`) |
| `blist.addlistitem` | 5478.3 to 5478.5 | 4840.2 | 1.13 | 5537 | **behind**: AddListItem with DelListItem; the original's DelListItem frees a wrong address (#729, fixed in the port), its value is that of the defect |
| `blist.copylong` | 39415.4 to 39415.6 | 39287.3 | 1.00 | 39813 | |
| `blist.fillmem` | 140200.1 to 140200.4 | 107159.9 | 1.31 | 141606 | **behind**: riamosfunclib FillMem (4000 bytes: 35 cycles per byte against 27) |
| `blist.minmax` | 213.7 | 106.5 | 2.01 | 219 | **behind**: riamosfunclib Min, Max (per call) |

Libraries for the coordinator's issues: rilinkedlistlib
(`libs/userlibs/rwe/rilinkedlistlib.c`: NextListItem, GetListItem,
AddListItem/DelListItem) and riamosfunclib (`libs/userlibs/rwe/riamosfunclib.c`:
FillMem, Min, Max).

## bpoly

`tests/perf/bench/bpoly.bas` (polylib, the CD's acidlibs for the target): a
320 x 256 x 3 bitmap (used in Blitz mode), a triangle (160,20 300,230
20,230: 210 lines) and a quadrangle (40,40 280,60 260,220 60,200: 180
lines), both clockwise and inside the bitmap (polylib has no orientation
test, #419). The Chunky commands (design.md P4, "only if a CustomChunky
CopList works on the a500"): `InitCopList 1,44,200,$10001,0,0,3314` and
`CustomChunky 1,0,10,64,48,2` build the chunky area of 64 x 48 colour moves
in memory on the a500 (the list is not shown; the display of a copper
chunky area needs AGA), and `ChunkyPoly` fills a triangle in it in the port
and the original, so `chunkypoly` is kept. `RenderPoly` draws on bitmap 0
after `RenderToBitmap 0`.

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bpoly.bitmappoly3` | 425902.7 to 425914.9 | 237158.0 | 1.80 | 430178 | **behind**: polylib BitMapPoly (plain C edge stepping, a blit per line and plane) |
| `bpoly.bitmappoly4` | 376495.5 to 376504.2 | 213305.7 | 1.77 | 380273 | **behind**: BitMapPoly |
| `bpoly.renderpoly` | 425923.9 to 425927.0 | 237177.9 | 1.80 | 430190 | **behind**: RenderPoly (BitMapPoly behind it) |
| `bpoly.chunkypoly` | 55999.4 to 56001.3 | 24870.9 | 2.25 | 56565 | **behind**: ChunkyPoly |

Library for the coordinator's issue: polylib (`libs/acidlibs/polylib.c`,
plain C).
