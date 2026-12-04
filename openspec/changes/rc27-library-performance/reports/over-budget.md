# The lines over budget after groups 3 to 5 (task 6.1)

Measured on 2026-12-04 on main 5ecefc01a (rc27 toolchain, the 32-bit
timer). Cycles per call, `ctest --preset perf -R 'perf_(bgfx|bstr)$'`:
two runs of bstr, five of bgfx, plus one full `ctest --preset perf`. A
budget written `B~T` allows `B + T`.

## Summary

| line | port (runs on 5ecefc01a) | budget | target | before rc27 | cause | proposal |
|---|---|---|---|---|---|---|
| bgfx.blit16 | 2068.2 to 2068.5 | 2051~2 (2053) | 2108.3 | 2050.8, 2051.4 | rc27 code in blitlib (plane loop) | raise to 2069~2 |
| bgfx.polyf3 | 46743.6 to 46747.7 | 46670~21 (46691) | 46969.8 | 46659.9, 46669.8 | rc27 code in polylib | raise to 46748~21 |
| bgfx.scroll32 | 7995.7 to 8002.5 | 7986~8 (7994) | 8075.9 | 7989.9, 7995.9 | its spread; ab8bdfbf2 cut T from 17 to 8 | 8003~17 |
| bgfx.print5 | 11729.9 to 11730.8 | 11686~17 (11703) | 13097.9 | 11683.9, 11685.9 | rc27 code in printlib and fontlib | raise to 11731~17 |
| bgfx.printnum | 15665.6 to 15666.4 | 15610~8 (15618) | 17797.8 | 15573.9 (twice) | rc27 code in printlib and fontlib | raise to 15667~8 |
| bstr.sort201 | 80375.3 to 80378.5 | 78576 | 77694.0 | 77734.0, 77734.1 | rc27 code in sortlib (one more register per level, the pivot index) | code fix in sortlib.c |

No other line is over budget on 5ecefc01a: the full `ctest --preset perf`
failed only perf_bgfx and perf_bstr, on these six lines. bgfx.green: 162.9
and 163.0 in all runs, budget 168.

The handoff said the libraries of these commands are byte-identical to
before. That holds for the commits of this change since f35b6188c, except
polylib (5849b68d7, which made polyf3 faster). It does not hold for the
commits where the budgets were set. The switch to gcc 16.2-rc27 (the
batch 99382ccc9 .. ba0438ad7, 2026-12-03) compiled sortlib, blitlib,
polylib, printlib, fontlib and scrolllib into other code. That switch
added the excess of five of the six lines. The sixth, scroll32, varies
by more than its tolerance.

## Method: the same loops on five builds

Each build was a detached worktree with its own build directory: a clean
build without warnings, then two runs of `ctest --preset perf -R
'perf_(bgfx|bstr)$'`. The library code was compared function by
function: `m68k-amigaos-objdump -d` of `build/amiga/libs/acidlibs/libNAME.a`,
with the instruction text hashed after the addresses were taken out.

| build | what it isolates | timer |
|---|---|---|
| 5f641ffee, gcc rc25 | the last commit before the rc27 batch | 16 bit |
| ba0438ad7, gcc rc27 | the rc27 batch (5f641ffee with rc27 does not link: checklink fails, the batch's libgcc/varargs commits are needed) | 16 bit |
| ab8bdfbf2, rc27 | `-Os` with the simple block layout | 16 bit |
| f35b6188c, rc27 | the 32-bit timer; the libraries as in ab8bdfbf2 | 32 bit |
| 5ecefc01a (main) | BL_SETW/BL_SETB, Instr, rifnslib, rianimlib since then | 32 bit |

Cycles per call (two runs each; main: the five runs of bgfx):

| line | 08dd rc25 | cc99 rc27 | ab8bdfbf2 | f35b6188c | main |
|---|---|---|---|---|---|
| bgfx.blit16 | 2050.8, 2051.4 | 2079.3, 2078.9 | 2068.2, 2068.3 | 2068.0, 2068.1 | 2068.2 to 2068.5 |
| bgfx.polyf3 | 46669.8, 46659.9 | 46829.8, 46829.9 | 46834.7, 46824.8 | 46832.5, 46848.4 | 46743.6 to 46745.8 |
| bgfx.scroll32 | 7995.9, 7989.9 | 7989.8, 7989.9 | 7983.7, 7997.9 | 7985.4, 8005.4 | 7995.7 to 7996.0 |
| bgfx.print5 | 11685.9, 11683.9 | 11741.8, 11741.9 | 11727.7, 11727.9 | 11728.9, 11722.7 | 11729.9 to 11730.8 |
| bgfx.printnum | 15573.9, 15573.9 | 15771.8, 15771.9 | 15657.7, 15647.9 | 15665.5, 15658.5 | 15665.6 to 15666.4 |
| bgfx.green | 166.3, 166.4 | 191.8, 191.9 | 190.7, 190.3 | 192.6, 192.7 | 162.9, 163.0 |
| bstr.sort201 | 77734.0, 77734.1 | 80434.2, 80434.2 | 80354.1, 80374.1 | 80452.8, 80452.8 | 80378.5, 80375.7 |

The full run on main gave blit16 2068.4, polyf3 46747.7, scroll32 8002.5,
print5 11729.9, printnum 15666.0 and sort201 80375.3. The empty loops are
the same in every build: bgfx 130.1 to 130.3, bstr 125.8 to 126.0.

On rc25 all six lines are within the budgets of their time. scroll32's
budget was then 7998~17; the current 7986~8 would fail its run of 7995.9.
The rc27 batch adds the excess. ab8bdfbf2 (simple layout) takes back part
of it: blit16 -11, print5 -14, printnum -119. BL_SETW (5849b68d7) takes back
85 of polyf3 and settles green.

How much layout and timer move a loop whose code is unchanged: sortlib is
byte-identical from ba0438ad7 to main (instruction hash of every function
the same, 1148 bytes). Over those builds sort201 reads 80354 to 80453, about
±0.06 %. printlib and fontlib are identical from ab8bdfbf2 to main, and
printnum reads 15648 to 15666. The 32-bit timer moved no line by more than
the old timer's resolution, except sort201 (+80, 0.1 %). The old timer's
resolution per call is 1000 cycles / N: 20 for sort201 (50 calls), 5 for
polyf3 (200), 2 for scroll32 and print (500), 0.5 for blit16 (2000). The
timer change edits every bench program (`tod`), so this is a layout effect
of the program. These effects are an order of magnitude below the rc27
steps. They cause none of the six excesses, but they explain the few
cycles between ab8bdfbf2 and main.

## Per line

### bgfx.blit16 (`Blit 0,100,100`, 3 planes)

- Port 2068.2 to 2068.5 (five runs), 2068.4 in the full run. Budget
  2051~2 (2e4615191, 2026-11-16, gcc rc24). Target 2108.3: the port is
  2 % faster than the original.
- Cause: rc27 code in blitlib. `___blitz_entrypoint_b_doblit_c` (154
  bytes, the same size) differs from rc25 only in the plane loop of
  `do { ... } while (n-- != 0)`. rc25 had a `subq.w #1,d0` before the
  loop and `tst.w d0; bne` at the end. rc27 tests `cmpi.w #1,d0; bne`
  and puts the `subq.w #1,d0` after the blitter wait. That costs 4
  cycles more per plane on the serial path between two blits. With the
  STC layout (ba0438ad7) the loop also had a taken branch more (2079).
  The simple layout of ab8bdfbf2 removed it (2068). blitlib is identical
  from ab8bdfbf2 to main.
- Options: (a) raise the budget to `2069~2`: B 2068.5 rounded up, T the
  earlier 2, because twice the spread of 0.3 is less than that. (b) A
  barrier on the plane counter so that gcc keeps `tst`. Expected gain
  about 4 cycles per plane after the first, 8 to 12 per call: 2056 to
  2060, still over 2053. A fix alone does not suffice.
- Recommendation: (a). The excess is 0.8 % and the port stays below the
  original. A code change gains less than the excess.

### bgfx.polyf3 (`Polyf 3,&pts(0),1`)

- Port 46743.6 to 46745.8 (five runs), 46747.7 in the full run. Budget
  46670~21 (1fbad3f18, 2026-11-16). Target 46969.8: the port is 0.5 %
  faster.
- Cause: rc27 code in polylib. `_side`, `_outline`, `_bitmappoly`,
  `_span`, `_edge_start` and `_chunkypoly` all differ from rc25:
  rc25 → rc27 +165 cycles. 5849b68d7 (BL_SETW/BL_SETB, polylib -36
  bytes) gave back 85: 46830 → 46745. polylib is 5664 bytes with rc25,
  5532 on main. The loop also waits for the blitter fill: at f35b6188c
  two runs were 16 cycles apart.
- Options: (a) raise to `46748~21`: B the highest of the six runs on main,
  T kept at 21 because the 32-bit runs of f35b6188c spread by 16. (b)
  Find the instructions that cost the remaining +80 (0.17 %) across six
  polylib functions: work without a clear single target.
- Recommendation: (a).

### bgfx.scroll32 (`Scroll 0,0,32,32,100,100`)

- Port 7995.7 to 7996.0 (five runs), 8002.5 in the full run. Budget
  7986~8 (ab8bdfbf2, 2026-12-03). Target 8075.9.
- Cause: the spread of the loop, not code. scrolllib's `_scroll` is
  identical from ab8bdfbf2 to main. On every build the loop reads in the
  same band: rc25 7989.9 to 7995.9, ab8bdfbf2 7983.7 to 7997.9 (16-bit
  timer, 2 cycles resolution), f35b6188c 7985.4 and 8005.4 (32 bit),
  main 7995.7 to 8002.5. ab8bdfbf2 tightened it from `7998~17` to
  `7986~8` with five runs that fell low in this band.
- Options: (a) `8003~17`: B the highest of the six runs on main, T the
  tolerance before ab8bdfbf2. This covers f35b6188c's 8005.4. (b)
  `7996~17` from the five dedicated runs only: limit 8013, which also
  covers every run seen. (c) B and T by the README rule from the six runs
  alone: `8003~14`.
- Recommendation: (a). T 17 is the measured band of about 20 cycles,
  and the README rule with the runs of one build gives too little (see
  "Contradictions").

### bgfx.print5 (`Locate 0,0 : Print "SCORE"`)

- Port 11729.9 to 11730.8 (five runs and the full run). Budget 11686~17
  (3151b0600, 2026-12-01, gcc rc25). Target 13097.9: the port is 10 %
  faster.
- Cause: rc27 code in fontlib, where the characters are drawn
  (`_bitout_c`, `_bitout2_c`: another register allocation, an extra
  `moveaw`/`addl` in place of a `lea`), and in printlib's `_doprint`.
  rc25 → rc27 +57. The simple layout took back 14. printlib and fontlib
  are identical from ab8bdfbf2 to main.
- Options: (a) raise to `11731~17` (B 11730.8 rounded up, T kept). (b)
  Rewrite fontlib's character loop so that rc27 allocates as rc25 did:
  +45 cycles to win back, spread over several small differences.
- Recommendation: (a).

### bgfx.printnum (`Locate 0,0 : Print a`, a = 123456)

- Port 15665.6 to 15666.4 (five runs), 15666.0 in the full run. Budget
  15610~8 (e5b52e828, 2026-11-16). Target 17797.8: the port is 12 %
  faster.
- Cause: rc27 code in printlib and fontlib: rc25 → rc27 +198, the simple
  layout -119, layout and timer since then +13. Part of it is a new rc27
  pattern. The address of a static object plus a constant offset is
  built with two instructions, `movea.w #k,An; adda.l #sym,An` (8 + 16
  cycles), instead of one `lea` (12 absolute, 8 pc-relative):
  - printlib `_makelong`: the end of `divisors[]`, `movea.w #40,a2;
    adda.l #divisors,a2` instead of `lea divisors+40(pc),a2`: +16 per
    `Print` of a Long.
  - printlib `_doprint`: `PL_NUMBUFF` after makelong, `movea.w #32,a0;
    adda.l #pl+42,a0` instead of `lea`: +12.
  - trackerlib `_mt_music` (once per frame of a playing module): `movea.w
    #124,a2; adda.l #...,a2`.

  rc25 has no such pair in any acidlibs library; main has these three.
  The rest is fontlib's character drawing, as for print5.
- Options: (a) raise to `15667~8` (B 15666.4 rounded up, T kept). (b)
  Write the two printlib addresses so that rc27 emits a `lea`. Expected
  -28 cycles: 15638, still over 15618, so (a) is needed anyway. The
  same fix would apply to trackerlib's per-frame player. (c) A third gcc
  report in `docs/external-bugs/` for the split address, like #459 and
  #461.
- Recommendation: (a). (b) and (c) are optional follow-ups. If they are
  wanted, they need new work (`openspec-update-change`), and (b) would
  then tighten the budget.

### bstr.sort201 (`Sort sa()`, 201 sorted Longs, 50 calls per loop)

- Port 80378.5 and 80375.7 (two runs), 80375.3 in the full run. Budget
  78576 (5a5f51e49, 2026-11-16). Target 77694.0: the port is 3.5 % slower
  than the original. On rc25 it was 77734 (0.05 % above the original).
- Cause: rc27 code in sortlib (1104 → 1148 bytes; `sortbyte`, `sortword`,
  `sortlong`, `sortfloat`, `sortstring` and `strcmpptr` all changed),
  measured 77734 → 80434 (+2700). sortlib has been identical since then.
  In `sortlong`:
  1. rc27 hoists `j = hi + 1` out of the outer loop into a third
     register (d3). The level saves d2, d3 and a2 with `movem.l` (32 +
     36 cycles) where rc25 saved two (2 × 12 + 2 × 12) and recomputed
     `hi + 1` per round. That is +32 cycles per call.
  2. The pivot `lo[(ULONG)(hi - lo) >> 1]` becomes `asr.l #2; lsr.l #1;
     lsl.l #2` (34 cycles) instead of rc25's `asr.l #1; moveq #-4; and.l`
     (22), +12 per round. That is partly offset by the hoisted `hi + 1`
     (-8 per round).

  A sorted array of 201 elements takes 64 calls and 127 rounds per Sort
  (a count of the algorithm). 64 × 32 + 127 × 4 = 2556 cycles, close to
  the measured +2700.
- Options:
  - (a) A code fix in `libs/acidlibs/sortlib.c`, SORT_FN. Write the pivot
    as the byte offset with the mask, as the comment above it already
    describes (LSR.l #1 of the byte distance, AND.l #-size):
    `*(T *)((UBYTE *)lo + (((ULONG)((UBYTE *)hi - (UBYTE *)lo) >> 1) &
    -(ULONG)sizeof(T)))`. Set `j` after an empty asm on `hi`:
    `__asm__("" : "+d"(hi)); j = hi + 1;`. Compiled on its own with rc27
    and the build's options (scratch only, not built into a library),
    this gives rc25's register saves in `sortbyte`, `sortword`,
    `sortlong` and `sortfloat` (`sortstring` saves the same set with
    every build): `sortbyte` identical to rc25, `sortlong` identical except
    `lsr.l #1` for `asr.l #1` (the same cycles). Expected: sort201 back
    to about 77734 (-2640, 3.3 %), under the current budget, which the
    rule would then tighten to 78515. Speed only, sortlib.obj changes
    (PREV_INTENDED). By D-032 it is a hot-path gain (per element)
    without a cost in size. It is new work for this change
    (`openspec-update-change`).
  - (b) Raise the budget to 81186 (80378.5 + 1 %, rounded up, + 3). The
    port stays 3.5 % slower than the original.
- Recommendation: (a). It is the only line where the port is slower than
  the original, and the fix is two source lines with a measured code
  result.

## Contradictions and notes

1. The handoff ("their libraries byte-identical to before") and the
   suspected layout effects: the libraries are not byte-identical to the
   commits where the budgets were set. The rc27 toolchain switch changed
   all six libraries involved. Layout and the timer account for at most
   about ±0.1 % (see "Method").
2. `libs/acidlibs/sortlib.c`, the comment above SORT_FN: "So the integer
   sorts keep two registers of their own per level, as the original
   pushes two longs." With rc27 they keep three (d2, d3, a2). The
   comment no longer matches the generated code. Fix (a) of sort201
   would make it true again.
3. bgfx.scroll32: the budgets.txt header says for the group 10 part B
   lines (scroll32 among them) that "a "B~T" line keeps at least its
   earlier tolerance (from 38 runs)". ab8bdfbf2 lowered scroll32's T
   from 17 to 8. That follows `tests/README.md` ("A step that changes
   such a loop measures five runs again and sets `B` and `T` anew"), so
   the two texts disagree. For this loop five runs of one build
   underestimate the spread between builds and sessions (about 20
   cycles).
4. bgfx.green: the round entry "2026-12-04 bgfx.green budget and closing
   #1251/#1252" records agreement to 169 (and the brief says 169).
   `tests/perf/budgets.txt` has 168, computed by the rule from 163.0 (165
   + 3), with the note "167~3 -> 168". The line passes either way.
5. task 6.1 lists bgfx.green, which is settled, and not bgfx.scroll32.
   The round entry "Remaining over-budget lines ..." lists scroll32 and
   not green. This report covers both.
6. The STC layout of the rc27 batch (ba0438ad7) also cost blit16 +11,
   print5 +14 and printnum +119. ab8bdfbf2's commit message names these
   lines as "still over budget (rc27 code generation, other work)", which
   agrees with this report.
