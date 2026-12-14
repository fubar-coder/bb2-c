# Summary: the new loops of perf-hot-path-coverage

One row per line this change added to `tests/perf/budgets.txt` (steps 1 to
4, groups 2 to 5; the `emptylong` lines of the new programs and
`btrk.settle` are guard lines without a target). Port: one run of `ctest
--preset perf` on main 9bf554d00 plus the change's commits (2026-12-14; the
values of each step's own runs are in `step1.md` to `step4.md`); Budget: the
highest allowed value (`B + T` for a `B~T` line); Target: the original's
value from `budgets.txt`; Ratio: port / target as `results perf` prints it.
A loop 10 % or more behind its target is marked **behind** with its library
and the form of its code, for the coordinator's issues (one per library,
design.md, "Decisions of the user", 2).

Loops not built (design.md P4): `bchunky.p2c320` (`PlanarToChunky` has no
code, step1.md), `bmisc.agargb` (`AGARGB` is Amiga mode only and needs
graphics V39, step3.md). `bmisc.scale` copies to a new shape number per
call (a hang of the original with the same shape was not reproducible,
#1410; step3.md, "Open points").

| Step | Loop | Port | Budget | Target | Ratio | Note |
|------|------|------|--------|--------|-------|------|
| 1 | `banim.nextframe` | 196372.5 | 198521 | 210305.7 | 0.93 |  |
| 1 | `bgfx.sblit` | 2704.0 | 2734 | 2709.9 | 1.00 |  |
| 1 | `bgfx.stencil` | 189255.2 | 191218 | 189216.7 | 1.00 |  |
| 1 | `bgfx.bblitst` | 26197.6 | 26469 | 26018.2 | 1.01 |  |
| 1 | `bgfx.blockscroll` | 85251.1 | 86038 | 85216.3 | 1.00 |  |
| 1 | `bgfx.copybitmap` | 372278.8 | 376154 | 498221.5 | 0.75 |  |
| 1 | `bgfx.showf` | 619.1 | 629 | 645.9 | 0.96 |  |
| 1 | `bgfx.showb` | 644.9 | 653 | 654.1 | 0.99 |  |
| 1 | `bgfx.shapespritehit` | 370.4 | 377 | 408.7 | 0.91 |  |
| 1 | `bgfx.printq` | 18539.3 | 18729 | 19801.1 | 0.94 |  |
| 1 | `bgfx.printf` | 20939.9 | 21258 | 20812.6 | 1.01 |  |
| 1 | `bmod.vblfx` | 4135.1 | 4157 | 4211.5 | 0.98 |  |
| 2 | `bbomb.emptylong` | -0.2 | 3 | - | - | guard line, no target |
| 2 | `bbomb.starfield` | 11047.7 | 11162 | 7499.5 | 1.47 | **behind**: blitzbomberslibtwo (RWE, C) |
| 2 | `bbomb.drawbullet` | 1050.1 | 1064 | 497.0 | 2.11 | **behind**: blitzbomberslibtwo (RWE, C) |
| 2 | `bbomb.erasebullet` | 1086.7 | 1101 | 497.0 | 2.19 | **behind**: blitzbomberslibtwo (RWE, C) |
| 2 | `bbomb.killinvader` | 1771.5 | 1793 | 1542.3 | 1.15 | **behind**: blitzbomberslibtwo (RWE, C) |
| 2 | `bcopfx.emptylong` | -0.2 | 3 | - | - | guard line, no target |
| 2 | `bcopfx.docolsplit` | 46235.0 | 46700 | 32253.4 | 1.43 | **behind**: ricopperfxlib (RWE, C) |
| 2 | `bcopfx.redocolsplit` | 31458.2 | 31777 | 25432.3 | 1.24 | **behind**: ricopperfxlib (RWE, C) |
| 2 | `bcopfx.coppermove` | 401.9 | 409 | 279.7 | 1.44 | **behind**: ricopperfxlib (RWE, C) |
| 2 | `bfx.emptylong` | -0.5 | 3 | - | - | guard line, no target |
| 2 | `bfx.zoomx2` | 812147.9 | 820362 | 496785.2 | 1.63 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.zoomx4` | 436808.9 | 441206 | 208880.2 | 2.09 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.zoomx8` | 438714.4 | 443394 | 223748.7 | 1.96 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.zoomxy` | 12366248.9 | 12490107 | 10706679.2 | 1.16 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.reducex2` | 963324.9 | 972953 | 631875.2 | 1.52 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.derez` | 1243910.9 | 1256031 | 883426.2 | 1.41 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.clearbitmap` | 2253497.9 | 2276956 | 2110454.2 | 1.07 |  |
| 2 | `bfx.fadeinbitmap` | 3896311.9 | 3935329 | 3374912.2 | 1.15 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.cpucls` | 202885.5 | 205058 | 78694.6 | 2.58 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.mergebitplanes` | 1241.9 | 1258 | 905.7 | 1.37 | **behind**: rifxlib / rigfxlib (RWE, C, no assembler block) |
| 2 | `bfx.paladjust` | 13727.2 | 13861 | 13059.6 | 1.05 |  |
| 2 | `btrk.emptylong` | 0.0 | 3 | - | - | guard line, no target |
| 2 | `btrk.settle` | 1216.2 | 1247 | - | - | guard line, no target |
| 2 | `btrk.ciaint` | 4763.4 | 4780 | 3529.6 | 1.35 | **behind**: ciatrklib (RWE, C) |
| 2 | `btrk.playtracker` | 3332.2 | 3369 | 2246.6 | 1.48 | **behind**: ciatrklib |
| 2 | `btrk.trackplay` | 16873.3 | 17046 | 15999.6 | 1.05 |  |
| 3 | `bdisp.dispscroll` | 165335.7 | 166994 | 110013.4 | 1.50 | **behind**: displaylib (acidlibs, C) |
| 3 | `bdisp.disprainbow` | 73069.8 | 73805 | 65988.0 | 1.11 | **behind**: displaylib (acidlibs, C) |
| 3 | `bdisp.disprgb` | 1041.6 | 1056 | 623.9 | 1.67 | **behind**: displaylib (acidlibs, C) |
| 3 | `bdisp.customcolors` | 2507.3 | 2536 | 1508.5 | 1.66 | **behind**: displaylib (acidlibs, C) |
| 3 | `bdisp.dispcontrols` | 309.6 | 316 | 233.1 | 1.33 | **behind**: displaylib (acidlibs, C) |
| 3 | `bfns.shadowprint` | 195997.9 | 197963 | 255150.9 | 0.77 |  |
| 3 | `bfns.fnswidth` | 316.0 | 323 | 169.1 | 1.87 | **behind**: rifnslib (RWE, C) |
| 3 | `bfns.fnsclipped` | 48333.3 | 48822 | 69438.2 | 0.70 |  |
| 3 | `binput.gameb` | 3858.7 | 3901 | 2165.3 | 1.78 | **behind**: gameiolib (acidlibs, C) |
| 3 | `binput.mouseyspeed` | 87.9 | 92 | 87.7 | 1.00 |  |
| 3 | `binput.blitzkey` | 198.5 | 204 | 195.6 | 1.01 |  |
| 3 | `bmisc.red` | 172.3 | 177 | 164.5 | 1.05 |  |
| 3 | `bmisc.agapalrgb` | 377.6 | 386 | 567.6 | 0.67 |  |
| 3 | `bmisc.cyclepalette` | 1564.7 | 1584 | 1464.3 | 1.07 |  |
| 3 | `bmisc.mixpalette` | 5026.6 | 5081 | 3926.1 | 1.28 | **behind**: palettelib (acidlibs, C) |
| 3 | `bmisc.duplicatepalette` | 6170.7 | 6237 | 6006.8 | 1.03 |  |
| 3 | `bmisc.dofade` | 2844.2 | 2876 | 2389.7 | 1.19 | **behind**: fadelib (acidlibs, C) |
| 3 | `bmisc.xflip` | 70030.2 | 70736 | 43300.8 | 1.62 | **behind**: shapetrixlib (acidlibs, C with a few assembler lines) |
| 3 | `bmisc.scale` | 31508624.9 | 31823699 | 17828889.7 | 1.77 | **behind**: shapetrixlib |
| 3 | `bmisc.rotate` | 979614.5 | 989411 | 819460.7 | 1.20 | **behind**: shapetrixlib |
| 3 | `bmisc.infrontf` | 123.4 | 128 | 124.9 | 0.99 |  |
| 3 | `bmisc.getasprite` | 6254.0 | 6321 | 5807.7 | 1.08 |  |
| 3 | `bmisc.qangle` | 2527.0 | 2556 | 436.2 | 5.79 | **behind**: vallib (acidlibs, C) |
| 3 | `bstr.replace` | 5631.2 | 5691 | 5671.2 | 0.99 |  |
| 3 | `bstr.lcase` | 2624.9 | 2655 | 2958.8 | 0.89 |  |
| 3 | `bstr.striplead` | 2859.3 | 2892 | 2297.8 | 1.24 | **behind**: stringfunclib (acidlibs, C) |
| 3 | `bstr.lset` | 1805.0 | 1827 | 2021.0 | 0.89 |  |
| 3 | `bstr.centre` | 2920.2 | 2955 | 2902.4 | 1.01 |  |
| 3 | `bstr.mkl` | 633.2 | 643 | 619.1 | 1.02 |  |
| 3 | `bstr.cvl` | 582.9 | 592 | 652.0 | 0.89 |  |
| 3 | `bstr.peeks` | 1354.3 | 1372 | 1429.7 | 0.95 |  |
| 3 | `bstr.strq` | 5088.9 | 5143 | 3998.4 | 1.27 | **behind**: printlib (acidlibs, C) |
| 3 | `bstr.strfmt` | 13945.5 | 14090 | 7518.2 | 1.85 | **behind**: printlib |
| 3 | `bstr.sortw` | 66160.6 | 66826 | 70382.3 | 0.94 |  |
| 3 | `bstr.sorts` | 277499.5 | 280278 | 186391.6 | 1.49 | **behind**: sortlib (acidlibs, C with assembler blocks) |
| 3 | `bstr.previtem` | 223.7 | 230 | 227.9 | 0.98 |  |
| 3 | `bstr.lastitem` | 161.2 | 167 | 179.1 | 0.90 |  |
| 3 | `bstr.addlast` | 667.2 | 678 | 843.0 | 0.79 |  |
| 3 | `bstr.pushpop` | 288.5 | 295 | 261.7 | 1.10 | **behind**: linklistlib (acidlibs, C) |
| 3 | `bstr.sortlist` | 5235.1 | 5291 | 4997.7 | 1.05 |  |
| 3 | `bzone.jfire` | 378.0 | 385 | 185.2 | 2.04 | **behind**: rizonejoylib (RWE, C) |
| 3 | `bzone.jvert` | 320.9 | 328 | 169.1 | 1.90 | **behind**: rizonejoylib (RWE, C) |
| 3 | `bzone.jhoriz` | 403.4 | 411 | 149.2 | 2.70 | **behind**: rizonejoylib (RWE, C) |
| 3 | `bzone.allfire` | 511.7 | 520 | 347.9 | 1.47 | **behind**: rizonejoylib (RWE, C) |
| 4 | `blist.emptylong` | -0.2 | 3 | - | - | guard line, no target |
| 4 | `blist.nextlistitem` | 320.8 | 328 | 197.9 | 1.62 | **behind**: rilinkedlistlib (RWE, C) |
| 4 | `blist.getlistitem` | 1169.7 | 1185 | 620.1 | 1.89 | **behind**: rilinkedlistlib |
| 4 | `blist.addlistitem` | 5478.6 | 5537 | 4840.2 | 1.13 | **behind**: rilinkedlistlib |
| 4 | `blist.copylong` | 39415.1 | 39813 | 39287.3 | 1.00 |  |
| 4 | `blist.fillmem` | 140200.4 | 141606 | 107159.9 | 1.31 | **behind**: riamosfunclib (RWE, C) |
| 4 | `blist.minmax` | 213.7 | 219 | 106.5 | 2.01 | **behind**: riamosfunclib |
| 4 | `bpoly.emptylong` | -0.1 | 3 | - | - | guard line, no target |
| 4 | `bpoly.bitmappoly3` | 425915.4 | 430178 | 237158.0 | 1.80 | **behind**: polylib (acidlibs, plain C) |
| 4 | `bpoly.bitmappoly4` | 376492.1 | 380273 | 213305.7 | 1.77 | **behind**: polylib (acidlibs, plain C) |
| 4 | `bpoly.renderpoly` | 425925.5 | 430190 | 237177.9 | 1.80 | **behind**: polylib (acidlibs, plain C) |
| 4 | `bpoly.chunkypoly` | 56001.5 | 56565 | 24870.9 | 2.25 | **behind**: polylib (acidlibs, plain C) |

## Behind by library

| Library | Code | Loops (ratio) |
|---------|------|---------------|
| displaylib | acidlibs, C | dispscroll 1.50, disprainbow 1.11, disprgb 1.67, customcolors 1.66, dispcontrols 1.33 |
| palettelib | acidlibs, C | mixpalette 1.28 |
| fadelib | acidlibs, C | dofade 1.19 |
| shapetrixlib | acidlibs, C with a few assembler lines | xflip 1.62, scale 1.77, rotate 1.20 |
| vallib | acidlibs, C | qangle 5.79 |
| stringfunclib | acidlibs, C | striplead 1.24 |
| printlib | acidlibs, C | strq 1.27, strfmt 1.85 |
| sortlib | acidlibs, C with assembler blocks | sorts 1.49 (string array) |
| linklistlib | acidlibs, C | pushpop 1.10 |
| gameiolib | acidlibs, C | gameb 1.78 |
| polylib | acidlibs, plain C | bitmappoly3 1.80, bitmappoly4 1.77, renderpoly 1.80, chunkypoly 2.25 |
| rizonejoylib | RWE, C | jfire 2.04, jvert 1.90, jhoriz 2.70, allfire 1.47 |
| rifnslib | RWE, C | fnswidth 1.87 |
| rilinkedlistlib | RWE, C | nextlistitem 1.62, getlistitem 1.89, addlistitem 1.13 |
| riamosfunclib | RWE, C | fillmem 1.31, minmax 2.01 |
| rifxlib, rigfxlib | RWE, C, no assembler block | zoomx2 1.63, zoomx4 2.09, zoomx8 1.96, zoomxy 1.16, reducex2 1.52, derez 1.41, fadeinbitmap 1.15, cpucls 2.58, mergebitplanes 1.37 |
| blitzbomberslibtwo | RWE, C | starfield 1.47, drawbullet 2.11, erasebullet 2.19, killinvader 1.15 |
| ricopperfxlib | RWE, C | docolsplit 1.43, redocolsplit 1.24, coppermove 1.44 |
| ciatrklib | RWE, C | ciaint 1.35, playtracker 1.48 |

Step 1's loops (`banim.nextframe` since animlib's assembler decoder,
`bgfx.*`, `bmod.vblfx`) are all within 10 % or faster; `btrk.trackplay`
(ritrackerlib) and `bfx.clearbitmap`, `bfx.paladjust` are within 10 %.
