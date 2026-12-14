# Step 3: measured values

Per new loop: port (five runs, main 9bf554d00 plus the task's commit, the
range), target (two runs of `perf_NAME.pass` with the tag `orig`: the CD's
libraries, or for an `@rwe` program the reference build after `ctest
--preset originals -R '^rwe_refbuild$'`; the larger value), ratio port /
target. A loop 10 % or more behind its target is marked **behind**: it is
listed for the coordinator, not fixed (design.md, "Decisions of the user",
2). No new loop spread by more than its budget margin (1 % plus 3 cycles),
so every budget is plain: the larger value plus 1 %, rounded up, plus 3.
The existing lines of each program were measured before (two runs of main
9bf554d00) and after: none left its budget (design.md, P2).

## bdisp

Set-up: two CopLists that are only written in memory (not shown): 1 is
`InitCopList 1,44,256,$10003,8,8,-8` (ECS, smooth scrolling, a per line
custom area of 8 longs), 2 is `InitCopList 2,44,256,$3,8,8,20`; palette 1
has 256 colours (`InitPalette`, PalRGB), the Quick arrays `dx`, `dy` 257
values. The a500's ECS CopList takes all five commands (design.md P4: no
loop dropped).

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bdisp.dispscroll` | 165335.7 to 165337.5 | 110013.4 | 1.50 | 166994 | **behind**: displaylib `scroll` (a BPLCON1 and two modulo moves per line, 255 lines) |
| `bdisp.disprainbow` | 73069.4 to 73070.7 | 65988.0 | 1.11 | 73805 | **behind**: `rainbow` (ECS: a colour move per line) |
| `bdisp.disprgb` | 1041.6 to 1041.9 | 623.9 | 1.67 | 1056 | **behind**: `rgb` |
| `bdisp.customcolors` | 2507.3 | 1508.5 | 1.66 | 2536 | **behind**: `customcols`, `simple` |
| `bdisp.dispcontrols` | 309.6 | 233.1 | 1.33 | 316 | **behind**: `_dobplcons_c` |

Existing lines before and after: the largest change +2.0 cycles
(`dispbitmapxy` 706.2 to 708.2, budget 717).

Library for the coordinator's issue: displaylib (`libs/acidlibs/displaylib.c`,
C with assembler blocks; the five routines are C).

## bmisc

Set-up (Amiga mode, before the older loops' `BLITZ`): palette 3 with 8
colours (`InitPalette 3,8`, PalRGB), its cycle 0 over the colours 1 to 7 at
speed 1 (a step per `CyclePalette`), shape 3 a copy of shape 0 (16 x 16 x
3), the Quicks `q2` = 0.125 and `q3`. The palette object allows 0 to 3
(maximum 4): `MixPalette 3,1,2` and `DuplicatePalette 3,2` reuse palettes 1
and 2 of the older `fadepalette` loop (a first version with palettes 4 to 6
overwrote memory behind the palette objects and ended in a Software error,
port and original alike).

Set-up checks (design.md P4):

* `AGARGB` has no loop: it is Amiga mode only and calls `LoadRGB32`
  (graphics.library V39), which Kickstart 1.3 does not have.
* `CyclePalette` of a palette made by `InitPalette`: the original's
  `InitPalette` writes no end mark into the cycle table (#229, fixed in the
  port), so its `SetCycle` and `CyclePalette` run behind the table; the
  orig session ended in alert `81000009` (FreeMem of memory already free).
  The program writes the end mark itself before `SetCycle` (`Poke.w Addr
  Palette(3)+6,-1`, in Amiga mode, not in the value), the same for the port
  (where it is already there) and the original.
* `Scale`: the planned loop `CopyShape 0,4 : Scale 4,2,2` runs in the port
  (31.5 M cycles per call) but the original's session does not end within
  its 900 s when the loop runs more than once; with one iteration it runs
  (17828619.7). With a new shape number per call (`CopyShape 0,10+i :
  Scale 10+i,2,2`, 4 calls) both run. Not analysed further; see "Open
  points" below.
* `DoFade` is measured as one `FadeIn 3` under `ASyncFade On` and its 16
  `DoFade` steps per iteration, the value per step (the `FadeIn` is in the
  value, a sixteenth per step, for both).

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bmisc.red` | 172.1 to 172.2 | 164.5 | 1.05 | 177 | within 10 % |
| `bmisc.agapalrgb` | 377.7 to 378.4 | 567.6 | 0.67 | 386 | faster |
| `bmisc.cyclepalette` | 1564.5 | 1464.3 | 1.07 | 1584 | within 10 % |
| `bmisc.mixpalette` | 5026.4 to 5027.1 | 3926.1 | 1.28 | 5081 | **behind**: palettelib `_mixpalette_c` |
| `bmisc.duplicatepalette` | 6171.1 to 6171.9 | 6006.8 | 1.03 | 6237 | within 10 % |
| `bmisc.dofade` | 2844.1 to 2844.3 | 2389.7 | 1.19 | 2876 | **behind**: fadelib `doasyncfade`, `calcfade` |
| `bmisc.xflip` | 70028.9 to 70031.9 | 43300.8 | 1.62 | 70736 | **behind**: shapetrixlib `xflip` (the CPU mirror, `flipbyte` a bit at a time) |
| `bmisc.scale` | 31508467.3 to 31508609.8 | 17828889.7 | 1.77 | 31823699 | **behind**: shapetrixlib Scale |
| `bmisc.rotate` | 979607.0 to 979611.0 | 819460.7 | 1.20 | 989411 | **behind**: shapetrixlib Rotate (`rotit`) |
| `bmisc.infrontf` | 123.3 to 123.5 | 124.9 | 0.99 | 128 | |
| `bmisc.getasprite` | 6254.1 to 6254.6 | 5807.7 | 1.08 | 6321 | within 10 % |
| `bmisc.qangle` | 2526.8 to 2527.0 | 436.2 | 5.79 | 2556 | **behind**: vallib QAngle |

Existing lines before and after: the largest change -1.5 cycles
(`fadepalette`).

Libraries for the coordinator's issues: palettelib (MixPalette), fadelib
(DoFade), shapetrixlib (XFlip, Scale, Rotate), vallib (QAngle).

## bstr

Set-up right before the new loops (in Blitz mode, after the older loops,
so that their allocation history stays: design.md P2): `sp$` (five spaces
before `a$`), `ml$=Mkl$(123456)`, `q.q` and `f.f` = 1234.5678, `p=&a$`, a
Word array of 201 values and a string array of 51 strings, both in
descending order (sorted by the first call; every later call sorts sorted
data, as `sort201`). `strfmt` runs under `Format "#####.##"`, reset to
`Format ""` behind it. The list loops use the 50 items of `ll()`.

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bstr.replace` | 5631.2 to 5631.5 | 5671.2 | 0.99 | 5691 | |
| `bstr.lcase` | 2624.9 to 2625.1 | 2958.8 | 0.89 | 2655 | faster |
| `bstr.striplead` | 2859.3 to 2859.6 | 2297.8 | 1.24 | 2892 | **behind**: stringfunclib StripLead$ |
| `bstr.lset` | 1805.0 to 1805.1 | 2021.0 | 0.89 | 1827 | faster |
| `bstr.centre` | 2920.1 to 2921.9 | 2902.4 | 1.01 | 2955 | within 10 % |
| `bstr.mkl` | 631.5 to 633.2 | 619.1 | 1.02 | 643 | within 10 % |
| `bstr.cvl` | 582.9 to 583.0 | 652.0 | 0.89 | 592 | faster |
| `bstr.peeks` | 1354.3 to 1354.6 | 1429.7 | 0.95 | 1372 | |
| `bstr.strq` | 5088.9 to 5089.0 | 3998.4 | 1.27 | 5143 | **behind**: printlib, Str$ of a Quick |
| `bstr.strfmt` | 13945.5 to 13947.5 | 7518.2 | 1.86 | 14090 | **behind**: printlib, Str$ of a Float under Format |
| `bstr.sortw` | 66084.9 to 66160.6 | 70382.3 | 0.94 | 66826 | |
| `bstr.sorts` | 277481.7 to 277499.5 | 186391.6 | 1.49 | 280278 | **behind**: sortlib, Sort of a string array |
| `bstr.previtem` | 223.7 to 223.8 | 227.9 | 0.98 | 230 | per PrevItem |
| `bstr.lastitem` | 161.2 to 161.4 | 179.1 | 0.90 | 167 | faster |
| `bstr.addlast` | 667.2 to 668.1 | 843.0 | 0.79 | 678 | faster |
| `bstr.pushpop` | 288.5 to 288.6 | 261.7 | 1.10 | 295 | **behind** (1.103): linklistlib PushItem/PopItem |
| `bstr.sortlist` | 5234.4 to 5235.1 | 4997.7 | 1.05 | 5291 | within 10 % |

Existing lines before and after (35, the AllocMem-bound `asg_s` to `string`,
`addkill`, `midlong`, `rightlong` and the others): the largest change +1.9
cycles (`sort201`, budget 78024: 77248.6).

Libraries for the coordinator's issues: stringfunclib (StripLead$), printlib
(Str$ of a Quick and of a Float with Format), sortlib (string arrays),
linklistlib (PushItem/PopItem).

## binput and bzone

No set-up: `Gameb(1)`, `MouseYSpeed` and `BlitzKey` (a Word, -1 without a
key; `r$=BlitzKey` does not compile, "Can't Convert Types") behind the
loops of binput, under its `BlitzKeys On` and `Mouse On`; `JFire(1)`,
`JVert(1)`, `JHoriz(1)` and `AllFire` behind the loops of bzone (`; @rwe
rizonejoylib`; `ReadJoyPad` is not in the task).

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `binput.gameb` | 3858.7 to 3859.2 | 2165.3 | 1.78 | 3901 | **behind**: gameiolib Gameb |
| `binput.mouseyspeed` | 87.9 to 88.1 | 87.7 | 1.00 | 92 | |
| `binput.blitzkey` | 198.5 to 198.7 | 195.6 | 1.02 | 204 | |
| `bzone.jfire` | 377.9 to 378.1 | 185.2 | 2.04 | 385 | **behind**: rizonejoylib JFire |
| `bzone.jvert` | 320.8 to 320.9 | 169.1 | 1.90 | 328 | **behind**: rizonejoylib JVert |
| `bzone.jhoriz` | 403.4 to 403.6 | 149.2 | 2.71 | 411 | **behind**: rizonejoylib JHoriz |
| `bzone.allfire` | 511.6 to 511.7 | 347.9 | 1.47 | 520 | **behind**: rizonejoylib AllFire |

Existing lines before and after: binput at most +2.5 cycles (`joyb` 180.3,
budget 178~4), bzone at most +3.3 (`zonemiss` 12157.9, budget 12278).

Libraries for the coordinator's issues: gameiolib (Gameb), rizonejoylib
(JFire, JVert, JHoriz, AllFire).

## bfns

`FNSShadowPrint 0,8,100,t$` (the form without prefs), `c=FNSWidth(0)`, and
`FNSPrint 0,8,100,t$` under `FNSClip 48,103,256,106` (`FNSClipOutput`
behind the loop): the text crosses both x edges of the zone, rows 103 to
105 of its 8 rows (100 to 107) are inside; in the original also row 106
(its ymax is inside the zone, #1128, fixed in the port), one row more for
the target.

| Loop | Port | Target | Ratio | Budget | Note |
|------|------|--------|-------|--------|------|
| `bfns.shadowprint` | 195995.7 to 195999.4 | 255150.9 | 0.77 | 197963 | faster |
| `bfns.fnswidth` | 315.9 to 316.2 | 169.1 | 1.87 | 323 | **behind**: rifnslib FNSWidth (`width_c`, `fontword`) |
| `bfns.fnsclipped` | 48333.4 to 48335.3 | 69438.2 | 0.70 | 48822 | faster |

Existing lines before and after: at most +2.1 cycles (`fnslength`
3461.0, budget 3497).

Library for the coordinator's issue: rifnslib (FNSWidth).

## Open points

* **The original's session hangs in a repeated `Scale`** (bmisc, found
  while building the loop; not analysed). `CopyShape 0,4 : Scale 4,2,2` in
  a loop of 4 (16 x 16 x 3 into 32 x 32): the orig session (the CD's
  acidlibs, a500) did not end within its 900 s (`end=timeout`); with 1
  iteration it ends (17828619.7 cycles for the call), and with a new shape
  number per call (`CopyShape 0,10+i : Scale 10+i,2,2`) 4 calls end. The
  port runs all forms. So the original fails when a shape that `Scale`
  made is the target of `CopyShape` and is scaled again (shapetrixlib's
  `makeshape`, shapeslib's `CopyShape` or the memory they free are the
  candidates). Possibly an original bug the port does not have; it needs
  an analysis before a `BUG(orig)` note and a bug-orig test.
