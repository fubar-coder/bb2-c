# rifnslib's optimisation profile after the FNSPrint row loop (task 5.4)

Measured 2026-12-04 on main 8cf14efae (after #1251/#1252: ca6ffdc40,
540f1d478, 2ec28aa2e), toolchain m68k-amigaos-gcc 16.2-rc27
(16.2.1b 20261010182711). A measurement for the user's choice; no flag and
no budget changed.

## Method

- Three builds of `rwe-1999-rifnslib` (the variant the perf program links),
  each by a temporary local edit, nothing else rebuilt (the build log shows
  only `rifnslib.c.obj` compiled):
  1. **STC** (current): `-Os -freorder-blocks-algorithm=simple`, then
     `-freorder-blocks-algorithm=stc` (rifnslib in `BLITZLIB_STC_LIBRARIES`).
  2. **simple**: rifnslib taken out of `BLITZLIB_STC_LIBRARIES`
     (`-Os -freorder-blocks-algorithm=simple`).
  3. **speed**: `OPTIMIZE speed` in the `blitz_library` call of rifnslib
     (`-O2 -fno-tree-scev-cprop -fno-inline-small-functions
     -fno-inline-functions`; the command line checked in `build.ninja`).
- `ctest --preset perf -R perf_bfns`, two runs per variant. bfns is the only
  perf program that links rifnslib (`; @rwe rifnslib riamosfunclib`).
- Sizes: the Blitz library file `variants/rwe-1999/userlibs/rwe/rifnslib.obj`
  (what blitz2 copies into a program), the `text` of `rifnslib.c.obj`
  (`m68k-amigaos-size`), per routine `m68k-amigaos-nm --size-sort -S`.

## Cycles per call (two runs each)

Budgets and the original's targets from `tests/perf/budgets.txt`:
fnsprint budget 99292, target 125974.1; fnslength budget 3504, target 3686.2.
The empty loop: `bfns.empty` 125.9 and `bfns.emptylong` -0.2 in all six runs
(within the budget of 3).

| Variant | fnsprint run 1 | run 2 | vs STC | vs target | fnslength run 1 | run 2 | vs STC | vs target |
|---------|---------------:|------:|-------:|----------:|----------------:|------:|-------:|----------:|
| STC     | 98288.6 | 98289.0 |      - | 0.78 | 3473.2 | 3474.8 |    - | 0.94 |
| simple  | 98010.3 | 98010.3 | -279 (-0.28 %) | 0.78 | 3465.8 | 3465.8 | -8 | 0.94 |
| speed   | 98912.6 | 98912.6 | +624 (+0.63 %) | 0.79 | 3450.1 | 3450.1 | -24 | 0.94 |

All three pass their budgets (fnsprint 99292: speed has 379 cycles left).
The runs of one variant differ by at most 1.6 cycles, so both differences
are well outside the noise.

## Size

| Variant | library file | delta | `text` of the object | delta |
|---------|-------------:|------:|---------------------:|------:|
| STC     | 8256 | - | 3924 | - |
| simple  | 8320 | +64 | 3988 | +64 |
| speed   | 8648 | +392 | 4268 | +344 |

The original's `RIFNSLIB.OBJ` (BSS2, the reference of the RWE variant) has
6112 bytes.

Per routine (bytes; only those that change):

| Routine | STC | simple | speed |
|---------|----:|-------:|------:|
| `_print` (FNSPrint's line, character loop, row loop) | 1218 | 1266 | 1406 |
| `_drawchar` (the slow path: other fonts, not 16 pixels) | 404 | 414 | 480 |
| `_underline` | 262 | 258 | 292 |
| `_load_c` | 466 | 474 | 486 |
| `_length_c` (FNSLength) | 134 | 134 | 138 |
| `_drawruns` | 66 | 66 | 76 |
| `_filelast` | 64 | 64 | 68 |
| `_libinit_c` | 68 | 68 | 74 |
| `_sortplanes` | 100 | 100 | 102 |
| `_unload_c` | 90 | 90 | 92 |
| `__fnssettab` | 14 | 16 | 16 |

The data (3548 bytes, the built-in font and `fns`) is the same in all three.

## Causes seen in the generated code (quick look, `_print`)

The row loop is the assembler block and the same instructions in all three
variants; the differences are in the C code per character around it
(32 characters per call):

- **STC**: the drawruns call (the path for fonts that are not 16 pixels wide)
  lies between the end of the row loop and the next character's
  `add_xcord`, so the fast path ends each character with a taken `bra.s`
  over it (10 cycles). simple lays the drawruns call out of line and the
  row loop falls through to `add_xcord`: about 9 cycles per character,
  279 / 32 = 8.7 measured. The 64 bytes are the jumps and the moved
  exits of the simple layout.
- **speed**: `-O2` keeps the text pointer, the font table and the `fast`
  flag in registers in the character loop, but the assembler block takes
  eight registers, so each character stores three of them to the stack
  before the block (`move.l a1,52(sp)`, `move.b d4,42(sp)`,
  `move.l a2,38(sp)`) and loads them again after it: about 20 cycles per
  character more (624 / 32 = 19.5). FNSLength gains 24 cycles (0.7 %) at
  `-O2`, simple 8.

## Recommendation

By D-032 the profile is a non-structural optimisation, judged mainly by the
hot path; FNSPrint is called per text line (here 32 characters per call),
FNSLength per string. Only programs that use FNS pay the size (an RWE
userlib, not an acidlib nearly every program links).

- **speed: not recommended.** FNSPrint, the hot path, is 624 cycles
  (0.63 %) slower, a hot-path loss that outweighs FNSLength's 24 cycles,
  and the library grows by 392 bytes.
- **simple (recommended)**: FNSPrint 279 cycles (0.28 %) and FNSLength 8
  cycles faster, repeatable, for 64 bytes. The gain is small but outside
  the noise and on the hot path. It also takes rifnslib out of the STC
  exception list, so the reason in `cmake/BlitzLibrary.cmake` ("with
  simple, rifnslib's FNSPrint ... get slower") goes; it held for the C
  row loop and no longer holds.
- **keep STC**: the smallest code (64 bytes less); defensible under "where
  it is close, the smaller code wins" if 0.28 % counts as close. Then the
  comment in `cmake/BlitzLibrary.cmake` needs a new reason for rifnslib
  (size, not FNSPrint's speed).

A change of the profile is its own commit with the budgets of bfns
tightened (simple: fnsprint 98010.3, fnslength 3465.8) and the spec updated
through `openspec-update-change`, since `BLITZLIB_STC_LIBRARIES` changes
(task 5.4).
