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
