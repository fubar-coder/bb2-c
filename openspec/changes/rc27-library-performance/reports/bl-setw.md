# BL_SETW and BL_SETB through a union: state of 2026-12-04

Working data of task 3.1. The change is not committed: it lies in the
worktree `.claude/worktrees/agent-a84341f3c6de5d2f4` (branch
`worktree-agent-a84341f3c6de5d2f4`, base 72a6f98b1), four modified files.

## The changes

1. `libs/include/blitzhelp.h`: BL_SETW and BL_SETB are statement
   expressions. They read `v` into a local first, copy `r` into a union,
   write `w[1]` (BL_SETW) or `b[3]` (BL_SETB) and assign the union back to
   `r`. The comment names the reason (gcc 16.2-rc27's cost model,
   AmigaPorts/m68k-amigaos-gcc#459, docs/external-bugs/gcc-rc27-setw-or.md).
   All 176 uses checked: no side effect in `r`; a `v` with side effects
   (`*cur++`, `*s->pos++`) is evaluated once; uses as a value keep the type
   and value of `r`. No warnings.
2. `libs/acidlibs/printlib.c`, makeval3 (Print's digit loop, hot path):
   `BL_SETW(v, (UWORD)v | 48)` becomes `v |= 48;` (the same meaning); the
   union form cost 4 cycles more per digit. printlib.obj byte-identical to
   the base.
3. `libs/acidlibs/scrolllib.c`, b_cls (Cls, hot path): `part &=
   0xffffffc0UL;` replaces the first BL_SETW; the second keeps the old
   expression `left = (left & 0xffff0000UL) | (UWORD)(left | 64);` with a
   comment (this form gives or.w, `left |= 64` gives moveq + or.l). The
   union form had saved one more register in the movem. scrolllib.obj
   byte-identical to the base.
4. `tests/perf/budgets.txt`: bgfx.green `167~3` -> `165~5`, with a note
   after the modlib #1237 note: "BL_SETW and BL_SETB through a union ...:
   bgfx.green 190.4 -> 164.3; seven runs (two of ctest --preset perf, five
   of ctest -R perf_bgfx) 162.2 to 164.3: 167~3 -> 165~5."
   Open: by the rule for a `B~T` line (B the highest of five runs, T twice
   the spread) B+T stays 170, so the limit does not go down; the plain rule
   (larger of two runs +1 %, +3) would give 169. The form is to be
   decided.

## Tested

- Clean build with rc27, no warnings; `ctest --preset host` 244/244.
- `prev_results` with -DBLITZ2_PREV=72a6f98b1 and the 75 files below:
  passed. `ctest -j4 -R '^(corpus.*|.*_prev)$'` with PREV_INTENDED=ON:
  937/937.
- Emulator tests of the changed libraries: stopped after 62 of 647 for a
  restart, no failure up to then.
- perf: base 1 full run plus 3 runs of perf_bgfx/perf_binput; final state 2
  full runs plus 5 runs of perf_bgfx.

## Intended changes (75 files)

- `blitz2/acidlibs`
- `libs/acidlibs/{2dlib,blitzoslib,datelib,displaylib,iffiolib,medlib,palettelib,polylib,rawkeylib,trackerlib}.obj`
- the same ten as `libs/acidlibs/variants/{rwe-1999,rwe-1999-ahi,rwe-1999-eval,selftest-renumbered,selftest-same}-NAME.obj` (50 files)
- `variants/rwe-1999/userlibs/rwe/{ciatrklib,riamosfunclib,riarexxlib,riencryptlib,rigfxlib,rigtmenulib,rilesdebuglib,rimapeditorlib,ripacklib,rishapeslib,risoundlib,ritrackdisklib}.obj`
- `variants/rwe-1999-ahi/userlibs/rwe/risoundlib2.obj`, `variants/rwe-1999-eval/userlibs/rwe/rievallib.obj`

(The list as a `;`-string: run prev_results without it and collect the
DIFFERS lines.)

## Sizes (text, base -> final)

acidlibs, -360 bytes: displaylib 7944 -> 7776 (-168), blitzoslib 8052 ->
7940 (-112), polylib 3932 -> 3896 (-36), palettelib 3684 -> 3652 (-32),
2dlib 8668 -> 8652 (-16), iffiolib 840 -> 828 (-12), trackerlib 2476 ->
2468 (-8), medlib 7244 -> 7240 (-4), datelib 1024 -> 1044 (+20), rawkeylib
624 -> 632 (+8); scrolllib, printlib unchanged.

RWE userlibs, -276 bytes: rievallib 3136 -> 3068 (-68), rimapeditorlib
1968 -> 1912 (-56), ciatrklib 6948 -> 6924 (-24), riencryptlib 472 -> 452,
rigfxlib 1548 -> 1528, rilesdebuglib 8080 -> 8060 (-20 each), riarexxlib
3564 -> 3548 (-16), rigtmenulib 3084 -> 3072 (-12), riamosfunclib,
rishapeslib, risoundlib, ritrackdisklib (-8 each), ripacklib, risoundlib2
(-4 each).

Per function: larger, all off the hot path: datelib calcdays_c +26
(NumDays), rawkeylib qconvertkey_c +6, rievallib ctp_loop +12 (r a struct
member in memory). Smaller: palettelib dored_b/dogreen_b/doblue_b -10 each,
2dlib polyf -16, trackerlib mt_music -10 (PlayModule's interrupt), displaylib
scroll -46 and dobplcons -32, polylib chunkypoly -28, blitzoslib drawbox -48.

## perf (cycles per call)

Faster from the change:
- bgfx.green 190.4 -> 164.3 / 163.8 (base runs 190.2 to 190.4; seven final
  runs 162.2 to 164.3). Red and Blue use the same code.
- bgfx.polyf3 46824.9 -> 46739.8 (five extra runs 46734.9 to 46739.8);
  still over its budget 46670~21, as at the base; budget not changed.
- bmod.vblmod: base 2157.3, final 2201.9 / 2313.3, inside its tolerance
  (120).

Slower beyond +-2 in both final runs, none from changed code:
- bgfx.printnum (hot path): base 15647.7 to 15649.8 (4 runs), final
  15655.7 to 15661.8 (8 runs), inside its tolerance 8; over budget (15610)
  already at the base; printlib.obj and fontlib.obj byte-identical, so a
  layout effect.
- bstr.sort201: 80374 -> 80434 / 80414; sortlib unchanged; over budget at
  the base.
- binput.joyb (177.4 -> 180.2), binput.rawstatus (145.4 -> 148.2): bimodal
  at the base too; gameiolib, blitzkeyslib unchanged.
- bbblit.btblockimage4u (+8/+16), bbblit.tblockimage (+1.4/+8.5):
  blitter-bound, bblitlib unchanged.

Noise: bmisc.fadepalette, bgfx.cls (84249 to 84650 base and final),
bgfx.circlef, bgfx.poly3, bmath.fpow/fpown (+-8), bmisc.ntsc, bsnow.snowfall;
everything else within +-2.6.

Hot-path losses of the union form, both fixed locally: Cls (scrolllib
b_cls), Print's digit loop (printlib makeval3).

## Remaining steps

1. In the worktree (PATH with rc27 first), rebuild and run the emulator
   tests of the changed libraries:
   `ctest -j2 -R '2dlib|blitzoslib|datelib|displaylib|iffiolib|medlib|palettelib|polylib|rawkeylib|trackerlib|scrolllib|printlib|rieval|ciatrk|riamosfunc|riarexx|riencrypt|rigfx|rigtmenu|rilesdebug|rimapeditor|ripack|rishapes|risound|ritrackdisk|libs_emulator' -LE perf`
2. Settle the green budget form (165~5 or plain 169) with the user.
3. Commit the four files by name ("libs: BL_SETW and BL_SETB through a
   union": the reason #459; the value read first; the two hot-path
   exceptions with their libraries byte-identical; the 75 intended files;
   sizes; green and polyf3).
4. After the commit, rebased on main: `ctest -R '^perf_bgfx$'`; prev_results
   with the 75 files and the program comparisons with PREV_INTENDED=ON
   again if the base moved; reset the cache to OFF.
