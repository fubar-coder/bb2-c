# Hot-path coverage of the library benchmark

Question (round `rc27-toolchain`, entry "2026-12-04 rianimlib back to -Os,
RINextAnimFrame analysed, hot-path coverage", Rule (3)): which typical
hot-path commands have neither a benchmark line nor a target of the
original, so that a port slower than the original would go unnoticed. Hot
path as in D-032: called per frame, per character or per element, or such
a loop itself.

State: main 178f5e1e5 (2026-12-04). Nothing was built or run for this
report; it is a reading of `tests/perf/budgets.txt`, `tests/perf/bench/*.bas`,
`site/data/libraries/*/*.json` (the commands per library) and the library
sources.

## Method and limits

* Every command name of `site/data/libraries/{acidlibs,userlibs}/*.json`
  was searched in the LOOP column of `budgets.txt` and in the bench
  programs (a throw-away script; names that are also object words, e.g.
  `Frames`, `Shape`, `Window`, `Type`, were judged by hand).
* "Why hot" is my classification from the command's purpose and its
  source; it is not measured on real programs.
* "Risk that the port is slower" is a judgement from the form of the code
  (plain C CPU loop / assembler block / blitter- or OS-bound / inline
  code). The evidence behind it: the two CPU loops that got a benchmark
  late were both found slower only then (`bfns.fnsprint` 208037 against
  125974.1, `banim.anim5` 230138 budget against 210123.1; budgets.txt),
  while blitter-bound commands sit within 1 to 3 % of their targets.
  Every risk statement below is a guess in that sense.
* Not checked: whether each command exists in the CD's library with the
  same forms (needed for a target), and the exact set-up each new loop
  needs. Marked "to verify" where it matters.

## The benchmark today

310 lines in 20 programs; 91 have no target (`-`):

| Lines without target | Count | Reason (budgets.txt / tests/README.md "The benchmark") | Target possible? |
|---|---|---|---|
| `*.emptylong` | 19 | the subtraction check, no command | n/a |
| `bq48.*` | 37 | the original computes these expressions in other types; the CD compiler's program stops in a Software error (budgets.txt:567-569) | no |
| `bcompilerlib.*` | 22 | the original has no such routines (budgets.txt:408) | no |
| `bmath.mixmul` … `bmath.qqmulc` | 9 | another operation in the original (budgets.txt:138-147) | no |
| `bmapshapes.*` | 4 | the original's init calls `AllocVec` (V36), crashes on Kickstart 1.3 (#1141) | yes, on the a600: values already measured once (budgets.txt:346-355: 8931.2, 9719.8, 8668.2; BlitGroup not comparable, #902); they are in a comment, not in the TARGET column |

So among the existing lines only `bmapshapes` is a hot-path command with a
measurable but unrecorded target. All other gaps are commands without any
line.

## 1. Hot-path commands and their coverage

"Line" = a loop in budgets.txt; "Target" = its TARGET column is a number.
Every RWE userlib has a reference binary (`libs/userlibs/rwe/CMakeLists.txt`,
RWE_LIBS), every acidlib comes from the CD, so a target is measurable for
all rows unless noted.

### Blits, bitmaps, scrolling

| Library | Command | Why hot | Line | Target |
|---|---|---|---|---|
| blitlib | Blit, Block, BlitColl | per object per frame | yes (bgfx.blit16 … blitex, block16, blitcoll) | yes |
| blitlib | Blit after EraseMode / InvMode / SolidMode | same call, other minterms | no | - |
| 2dlib | ClipBlit | per object | yes (clipblit16, clipblitc, clipblitex) | yes |
| qblitlib | QBlit, UnQueue, FlushQueue | per object per frame | yes | yes |
| bblitlib | BBlit, UnBuffer | per object per frame | yes | yes |
| bblitlib | BBlit with a stencil (ShowStencil), FlushBuffer | per frame with foreground masks | no | - |
| stencillib | SBlit, Stencil | per object per frame | **no** | - |
| scrolllib | Scroll, Plot, Point, Cls | per frame / per pixel | yes | yes |
| scrolllib | BlockScroll | per frame (tile scrollers) | **no** | - |
| bitmaplib | CopyBitMap | per frame (restore a background) | **no** | - |
| 2dlib | Line, Box, Boxf, Circle, Circlef, Poly, Polyf | per frame | yes | yes |
| 2dlib | FloodFill, ReMap | a loop per call | no | - |
| shapetrixlib | Scale, Rotate, XFlip, YFlip | CPU loops; per frame in some programs | **no** | - |
| polylib | BitMapPoly, ChunkyPoly, ChunkyVlin, ChunkyPlot, RenderPoly | per polygon per frame (3D) | **no** | - |
| shapeslib | ShapeWidth, ShapeHeight, Handle | per object | yes (bmisc) | yes |
| shapeslib | GetaShape, CopyShape, MakeCookie, MidHandle | set-up, sometimes per frame | no (GetaShape only as set-up) | - |
| bb_blitlib (RWE) | all 12 commands | per tile / per object | yes (bbblit) | yes |
| rimapshapeslib (RWE) | BlitMapShape, BlitMapShapeSize, BlitGroup | per tile | yes | **no** (a600 only, see above) |
| rifxlib (RWE) | ZoomX2, ZoomX4, ZoomX8, ZoomXY, ZoomyZoom, ReduceX2, Derez, FadeInBitmap, ClearBitmap | per frame effects, CPU loops over a bitmap | **no** | - |
| rigfxlib (RWE) | CPUCls, MergeBitplanes | per frame | **no** | - |
| blitzbomberslibtwo (RWE) | DrawStarField, DrawBullet, EraseBullet, KillInvader | per frame | **no** | - |
| risnowlib (RWE) | LDoSnow | per frame | yes | yes |

### Chunky, animation, text

| Library | Command | Why hot | Line | Target |
|---|---|---|---|---|
| richunkylib (RWE) | ChunkyToPlanar, RaycastSky | per frame / per column | yes | yes |
| richunkylib (RWE) | PlanarToChunky | per frame | **no** | - |
| rianimlib (RWE) | RINextAnimFrame | per frame | yes (anim5, anim7) | yes |
| animlib | NextFrame | per frame, the ANIM5 delta loop (`libs/acidlibs/animlib.c:586-665`, plain C) | **no** | - |
| fontlib, printlib | Locate, Colour, Print, NPrint of a string and of a Long | per frame (score) | yes (bgfx.print5, printnum, nprintwv) | yes |
| printlib | Print / Str$ of a Quick or Float, with Format, UStr$ | per frame | **no** (`printlib.c` quick3/pquick2/pfloat2 never run in a loop) | - |
| rifnslib (RWE) | FNSPrint, FNSLength | per frame | yes | yes |
| rifnslib (RWE) | FNSShadowPrint, FNSPrint under FNSClip, FNSWidth, FNSHeight | per frame | no | - |
| windowslib | Print in a window, WPlot, WLine, WBox, WBlit, WScroll, Event | per event / per element in Intuition programs; mostly OS time | no | - |

### Display, copper, palette, sprites, collisions

| Library | Command | Why hot | Line | Target |
|---|---|---|---|---|
| blitzcoplib | Show, Use Slice | per frame | yes | yes |
| blitzcoplib | ShowF, ShowB | per frame (dual playfield scrolling) | **no** | - |
| blitzcoplib | ColSplit, CustomCop | rebuilds the copper list; per frame in some programs | no | - |
| displaylib | DisplayBitMap, DisplaySprite, DisplayPalette | per frame | yes (bdisp) | yes |
| displaylib | DisplayScroll, DisplayRainbow (a loop per line), DisplayRGB, DisplayUser, CustomColors, DisplayControls, DisplayAdjust | per frame copper effects | **no** | - |
| ricopperfxlib (RWE) | DoColSplit, RedoColSplit (a loop per line), CopperMove, CopperWait, CopperAGACol | per frame | **no** | - |
| palettelib | RGB, Green, PalRGB, ShowPalette, Use Palette, FadePalette | per frame fades | yes | yes |
| palettelib | Red, Blue, AGARGB, AGAPalRGB, AGARed/Green/Blue, CyclePalette, DuplicatePalette, MixPalette, PaletteRange | per frame fades and cycling | no | - |
| fadelib | DoFade (ASyncFade On), FadeIn/FadeOut steps | per frame | **no** | - |
| rigfxlib (RWE) | PalAdjust, FillPalette, CopyColour, PalRed … | per frame fades | **no** | - |
| spriteslib | ShowSprite, InFront | per frame | yes | yes |
| spriteslib | InFrontF, InFrontB, GetaSprite | per frame (animated sprites: GetaSprite) | no | - |
| collslib | DoColl, SColl, PColl, ShapesHit, SpritesHit, RectsHit | per object pair | yes | yes |
| collslib | ShapeSpriteHit | per object pair | no | - |
| rizonejoylib (RWE) | Zone, ZoneTest | per frame | yes | yes |

### Input, sound

| Library | Command | Why hot | Line | Target |
|---|---|---|---|---|
| gameiolib | Joyx, Joyy, Joyb, Joyr | per frame | yes | yes |
| gameiolib | Gameb | per frame | no | - |
| blitzkeyslib, editlib | RawStatus, Inkey$ | per frame | yes | yes |
| blitzkeyslib | BlitzKey, BlitzQualifier | per frame | no | - |
| mouselib | MouseX, MouseY, MouseXSpeed | per frame | yes | yes |
| mouselib | MouseYSpeed | per frame | no | - |
| rizonejoylib (RWE) | JFire, JVert, JHoriz, AllFire, ReadJoyPad | per frame | **no** | - |
| audiolib | Sound, LoopSound, Volume | per event | yes | yes |
| trackerlib | PlayModule (interrupt) | per frame | yes (bmod.vblmod) | yes |
| medlib | PlayMed | per frame | yes | yes |
| ciatrklib (RWE) | PlayTracker / the CIA interrupt (mt_music, `ciatrklib.c:1546`) | per frame | **no** | - |
| ritrackerlib (RWE) | TrackPlay (mt_music, `ritrackerlib.c:1443`) | per frame | **no** | - |

### Strings, lists, memory, math, compiler code

| Library | Command | Why hot | Line | Target |
|---|---|---|---|---|
| stringfunclib, strings libs | Left$ Right$ Mid$ Hex$ Bin$ Chr$ Asc String$ Instr Cvi Len UCase$ Str$ Val, assignment, concat, compare | per character / per element | yes (bstr) | yes |
| stringfunclib | Replace$, LCase$, StripLead$, StripTrail$, LSet$, RSet$, Centre$, UnLeft$, UnRight$, Mkl$/Cvl, Mkq$/Cvq | per element | no | - |
| memacclib | Peek, Poke | per element | yes | yes |
| memacclib | Peeks$ | per element | no | - |
| linklistlib | AddItem, NextItem, ResetList, KillItem | per element | yes | yes |
| linklistlib | PrevItem, LastItem, FirstItem, AddFirst, AddLast, PushItem, PopItem, ClearList, SortList | per element | no | - |
| rilinkedlistlib (RWE) | NextListItem, PrevListItem, GetListItem, SetListItem, AddListItem, DelListItem | per element | **no** | - |
| sortlib | Sort of a Long array | a loop | yes (bstr.sort201) | yes |
| sortlib | Sort of Word, Quick, Float and string arrays, SortDown | a loop | no | - |
| riamosfunclib (RWE) | CopyByte, CopyWord, CopyLong, FillMem, Min, Max, Timer, KeyCode, WaitBlitter | memory loops; per frame | **no** | - |
| riarrayslib (RWE) | FillArray | a loop | no | - |
| vallib | Int, Sgn, Frac, Abs, QAbs, QLimit, QWrap, Rnd, VPos, NTSC | per element | yes | yes |
| vallib | QFrac, QAngle | per object | no | - |
| mathtranslib | `^` | - | yes (fpow, fpown) | yes |
| mathtranslib | Sin, Cos, Tan, ATan, Sqr, Exp, Log | per object (also table set-up) | no | - |
| lmullib, ldivlib, ffplib, floatquicklib | `* / Mod` of every type, conversions | everywhere | yes (bmath) | yes, except the 9 mixed-type lines |
| compiler | comparisons, 48.16 expressions | everywhere | yes (bcmp, bq48) | bcmp yes, bq48 no |
| compiler | array element access (one and two dimensions, a NewType field, a list item's field), Gosub/Return, For with Step or a Word counter, Select, shifts and logic operators, a Function's return | everywhere | **no** (`bmath.plocal` and bproc/brec cover calls only) | - |
| fileiolib | Get, Put, ReadMem, WriteMem, Print/Edit$ through a file (the DosBuffLen buffer) | per record / per character | no | - |

### Loading loops (one call, a long loop; precedent `bstc`)

| Library | Command | Line | Target |
|---|---|---|---|
| ristcdecrunchlib (RWE) | STCDecrunch | yes | yes |
| crunchlib | Deplode, CrMDecrunch, PPDecrunch | no | - |
| ripacklib (RWE) | UnpackIFF, UnPackPBM, DeIce, ILBMGrab, PackPBM | no | - |
| ilbmifflib, bitmaplib, shapeslib | DecodeILBM, LoadBitMap, LoadShapes, DecodeShapes | no | - |

## 2. The gaps, ranked

Rank = how likely a game or demo calls it per frame, times how likely the
port is slower (form of the code; a guess, see "Method").

| # | Library: commands | Per frame? | Port's code | Why it ranks here |
|---|---|---|---|---|
| 1 | animlib: NextFrame | yes, the whole frame's cost | plain C, three nested byte loops with a per-byte `anim->eor` test (`animlib.c:586-665`) | the same ANIM5 task as RINextAnimFrame, which measured 8 to 19 % behind the original once it had a line |
| 2 | rifxlib: ZoomX2/X4/X8, ZoomXY, ReduceX2, Derez, ZoomyZoom, FadeInBitmap, ClearBitmap | yes | 1601 lines of C, no assembler block | CPU loops over a whole bitmap; the kind of code where FNSPrint lost 65 % |
| 3 | richunkylib: PlanarToChunky | yes | C beside two assembler blocks | the counterpart of the c2p loop (6.3 M cycles per call), unmeasured |
| 4 | ciatrklib: PlayTracker / CIA interrupt; ritrackerlib: TrackPlay | every frame, in the background | C mt_music | the players of trackerlib and medlib were reworked to reach their targets (budgets.txt:71-73, 84-86: libs-performance tasks 10.10 and 10.12, medlib with an assembler line routine); these two were never measured |
| 5 | stencillib: SBlit, Stencil; bblitlib: BBlit with a stencil | per object | C, no assembler block | a blit set-up path of its own; mostly blitter-bound, so a smaller expected gap |
| 6 | blitzcoplib: ShowF, ShowB | every frame | C | cheap, but called every frame by every dual-playfield scroller; the budget of `bgfx.showxy` is 3 % over its target |
| 7 | displaylib: DisplayScroll, DisplayRainbow, DisplayRGB, CustomColors, DisplayUser, DisplayControls, DisplayAdjust | every frame (AGA effects) | C with a few assembler lines | DisplayScroll and DisplayRainbow loop per display line |
| 8 | compiler: array access, Gosub, For Step, Select, shifts | everywhere | generated code | no library loss possible, but the type-system rework changed code generation and only comparisons and 48.16 expressions are measured |
| 9 | scrolllib: BlockScroll; bitmaplib: CopyBitMap | per frame | C | blitter-bound, set-up in C; easy lines |
| 10 | fadelib: DoFade; palettelib: AGARGB, AGAPalRGB, CyclePalette, MixPalette, DuplicatePalette, Red, Blue | per frame during a fade | C | DoFade loops over the palette per step; `bmisc.fadepalette` is the only fade measured |
| 11 | blitzbomberslibtwo: DrawStarField, DrawBullet, EraseBullet, KillInvader | every frame | C, 207 lines | written as tight assembler for one game; small C routines usually lose on call overhead |
| 12 | ricopperfxlib: DoColSplit, RedoColSplit | per frame | C | a loop per line with 24-bit colour steps |
| 13 | rigfxlib: CPUCls, MergeBitplanes, PalAdjust, FillPalette | per frame | C | CPUCls is a pure CPU clear loop |
| 14 | printlib: Print / Str$ of a Quick and a Float, Format | per frame (scores, timers) | C (quick3, pquick2, pfloat2) | the Long path is 11 to 12 % faster than the original; the Quick and Float paths are unmeasured |
| 15 | polylib: BitMapPoly, ChunkyPoly, RenderPoly | per polygon | plain C, 971 lines | edge stepping with MULS/DIVS in C; needs a display set-up (Chunky commands: a CopList with CustomChunky) |
| 16 | shapetrixlib: Scale, Rotate, XFlip, YFlip | sometimes per frame | C with 5 assembler lines | per-pixel CPU loops |
| 17 | linklistlib: PrevItem, LastItem, FirstItem, AddLast, AddFirst, PushItem/PopItem, SortList | per element | C, 2 assembler lines | siblings of measured commands; low expected gap, cheap to add |
| 18 | stringfunclib: Replace$, LCase$, StripLead$/StripTrail$, LSet$/RSet$/Centre$, Mkl$/Cvl; memacclib: Peeks$ | per element | C | Replace$ is a search-and-copy loop like Instr (2165 against 3513 after its own work) |
| 19 | sortlib: Sort of Word, Quick, Float, string arrays | a loop | C with assembler blocks | only the Long array is measured; `bstr.sort201` is over its target |
| 20 | rilinkedlistlib: NextListItem, GetListItem, SetListItem, AddListItem, DelListItem | per element | C | allocation and copy per node |
| 21 | riamosfunclib: CopyByte/Word/Long, FillMem, Min, Max | per frame / memory loops | C | plain copy loops |
| 22 | rizonejoylib: JFire, JVert, JHoriz, AllFire, ReadJoyPad; gameiolib: Gameb; mouselib: MouseYSpeed; blitzkeyslib: BlitzKey; collslib: ShapeSpriteHit; spriteslib: InFrontF/B, GetaSprite; vallib: QFrac, QAngle | every frame | C | each a few hundred cycles; siblings are measured and close |
| 23 | rifnslib: FNSShadowPrint, clipped FNSPrint, FNSWidth | per frame | C / the planned block | belongs to tasks 5.1 to 5.3 of this change (the clipped rows are the block's edge cases) |
| 24 | crunchlib, ripacklib, ilbmifflib: the unpack loops | once per load | C | long loops (millions of cycles), not per frame; `bstc` is the precedent |
| 25 | mathtranslib: Sin, Cos, Sqr, Tan, ATan | per object | inline `JSR lvo(a6)` into mathtrans.library, the same code the original emits (`mathtranslib.c:13-17`) | hot, but the port cannot be slower by construction; a line would only guard the call code |

Left out on purpose: windowslib and fileiolib (OS time dominates and
varies with the handler task), the requesters, gadgets, menus, ARexx,
serial, CD, registry and debug libraries (event-driven or one-off, off
the hot path by D-032), `VWait` (it waits), SetInt handlers (exec calls
the handler, intlib is not on the path: `intlib.c:11-16`).

## 3. Proposal: what to add first

Each loop gets a budget (two runs, five for a blitter loop) and a target
from `perf-original` or, for an `@rwe` program, from its own pass with the
tag `orig` after `ctest -R rwe_refbuild`.

**Step 1 (small, existing programs, highest ranks)**

| Program | New loops | Data / set-up | Effort |
|---|---|---|---|
| `banim` | `nextframe` (animlib NextFrame on INTRO.ANIM) | the file is already there; LoadAnim + InitAnim as set-up | 1 loop; to verify: the ANIM fits animlib's LoadAnim (same file rianimlib plays) |
| `bchunky` | `p2c320` (PlanarToChunky of 320 x 256) | none | 1 loop |
| `bgfx` | `sblit`, `stencil`, `bblitst` (BBlit under a stencil), `blockscroll`, `copybitmap`, `showf`, `showb`, `shapespritehit`, `printq`, `printf` | a second bitmap and a dual-playfield slice | about 10 loops |
| `bmapshapes` | no loop: record the a600 targets | a `; @machine a600` pass (was temporary, budgets.txt:346) | decision needed, see below |

**Step 2 (new programs for the RWE CPU loops)**

| Program | Loops | Data / set-up | Effort |
|---|---|---|---|
| new `bfx` (`@rwe rifxlib rigfxlib`) | `zoomx2`, `zoomx4`, `zoomx8`, `zoomxy`, `reducex2`, `derez`, `clearbitmap`, `fadeinbitmap`, `cpucls`, `mergebitplanes`, `paladjust` | two bitmaps with a pattern drawn by the program; to verify: ClearBitmap/FadeInBitmap with delay 0 do not wait for frames | new program, about 11 loops |
| new `btrk` (`@rwe ciatrklib ritrackerlib`) | `playtracker`, `trackplay` (per call, as `bmod.playmed`) and, if stable, the CIA interrupt per frame (as `bmod.vblmod`) | `data/t111_song.mod` of bmod | new program, 2 to 3 loops; the frame value needs bmod's layout-independent form |
| new `bbomb` (`@rwe blitzbomberslibtwo`) | `starfield`, `drawbullet`, `erasebullet`, `killinvader` | a star table and sprite data built in memory | new program, 4 loops |
| new `bcopfx` (`@rwe ricopperfxlib`) | `docolsplit`, `redocolsplit`, `coppermove` | a CopList with custom space | new program, 3 loops |

**Step 3 (breadth in existing programs)**

| Program | Loops | Effort |
|---|---|---|
| `bdisp` | `dispscroll`, `disprainbow`, `disprgb`, `customcolors`, `dispcontrols` | 5 loops; to verify: which of them the a500's ECS CopList accepts |
| `bmisc` | `dofade`, `agargb`, `agapalrgb`, `red`, `cyclepalette`, `mixpalette`, `duplicatepalette`, `xflip`, `scale`, `rotate`, `infrontf`, `getasprite`, `qangle` | about 13 loops; to verify: the palette commands exist in the CD's palettelib |
| `bstr` | `replace`, `lcase`, `striplead`, `lset`, `centre`, `mkl`/`cvl`, `peeks`, `strq`, `strfmt`, `sortw`, `sorts` (a string array), `previtem`, `lastitem`, `addlast`, `pushpop`, `sortlist` | about 16 loops |
| `binput` | `gameb`, `mouseyspeed`, `blitzkey` | 3 loops |
| `bzone` | `jfire`, `jvert`, `jhoriz`, `allfire` | 4 loops |
| `bfns` | `shadowprint`, `fnsclipped`, `fnswidth` | with tasks 5.1 to 5.3 |

**Step 4 (other set-ups)**

| Program | Loops | Data / set-up | Effort |
|---|---|---|---|
| new `bcode` (compiler code, no library) | `arr1`, `arr2`, `arrfld`, `listfld`, `gosub`, `forstep`, `forword`, `select`, `shift`, `logic`, `fret` | targets from the CD's blitz2 2.10 with the CD's libraries in a pass of its own, as for `bcmp.ifwlt` (budgets.txt:565-566) | new program, about 11 loops |
| new `blist` (`@rwe rilinkedlistlib riamosfunclib`) | `nextlistitem`, `getlistitem`, `addlistitem`/`dellistitem`, `copylong`, `fillmem`, `minmax` | none | new program, about 6 loops |
| new `bpoly` | `bitmappoly`, `renderpoly` | a bitmap; the Chunky commands only with a CustomChunky CopList | new program, 2 to 4 loops |
| new `bunpack` | `ppdecrunch`, `crmdecrunch`, `deplode`, `unpackiff`, `decodeilbm`, `deice` | packed files: ILBMs from the CD (`@CD@`), PowerPacker/CrunchMania/Ice files from ancient's test files (`@ANCIENT@`; to verify which exist there) | new program, 4 to 6 loops, like `bstc` |

## For the coordinator to decide

1. How far to go: step 1 alone closes ranks 1, 3, 5, 6, 9 and 14 with
   about 12 loops; steps 1 and 2 cover the eleven highest-risk gaps
   except 7, 8 and 10.
2. `bmapshapes`: record the a600 values as targets (the benchmark then
   needs a machine per program in the committed pass), or keep the
   comment as it is.
3. Whether loading loops (rank 24) count as hot path for this change:
   D-032 names "per frame, per character or per element, or such a loop";
   `bstc` measures one, so the precedent says yes, the per-frame criterion
   says later.
4. Whether `bcode` (compiler code) belongs to this change, whose scope is
   the libraries, or to a compiler change.
5. Where the new lines go: tasks of `rc27-library-performance` (a new
   group) or a change of their own; each new loop that comes out 10 % or
   more behind its target needs the analysis and decision the FNSPrint
   and RINextAnimFrame cases got.
