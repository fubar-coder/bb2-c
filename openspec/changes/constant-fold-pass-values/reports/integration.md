# Integration (task 6.2)

Run by the coordinator on 2026-12-07 at main 15039b10b, after the last
task's commits (4.1 38fc0648c, 5.1 49776febb, 5.2 665197403, the docs of
6.1 and its follow-ups). The batch of slice 4 ran here, once, by the
user's decision ("one batch run at 6.2, not at 5.2").

## The run

`cmake --preset amiga -DBLITZ2_PREV=80e346690 -DPREV_NOTLARGER=ON
-DPREV_INTENDED=<the union of prev-intended/4.1.txt, 5.1.txt, 5.2.txt>`
(80e346690 is the last pushed commit, after task 3.1; the lists of 2.3 and
3.1 were checked by the batch before that push), then a clean rebuild and
the presets one after another.

| Step | Result |
|---|---|
| clean rebuild | 0 warnings |
| `ctest --preset all` | 2966 of 2966 passed (the prev comparisons with the 10 listed entries, `prev_results`, `corpus_cd_prev`, `ted_ab`, the site examples) |
| `ctest --preset bug-orig` | 19 of 26 fail on purpose, as before the change; 15 REPRODUCED, none FIXED or REGRESSED |
| `ctest --preset originals` | 1768 of 1769 passed; the one failure is `bug_orig_stringfunclib_mid_overflow__len_overflow_originals` (below) |
| `ctest --preset perf` | 25 of 25 within budget |

The one originals failure is an `orig195,cd` cell (the original compiler
and the CD's libraries; nothing of this change takes part): the original's
faulty `Mid$(a$,2,$7FFFFFFF)` of #286 crashes or not depending on the
memory beyond the string. Run alone it gave crash, crash, pass, crash; at
80e346690 the same preset passed. Added to #1287 (cells that do not always
give the same result).

## Size of `blitz2-compiler` per slice

| Step | Bytes | Change |
|---|---|---|
| start (main 29d6eadf7, before the change's code) | 218,296 | |
| 2.3 the Float-class fold by D2f, R1, the fallback | 219,684 | +1,388 |
| 2.4 the cross-reduction | discarded by the user (+772, no value moved) | |
| 3.1 the value decision removed | 219,256 | -428 |
| 4.1 Division by Zero from the pass | 220,228 | +972 |
| 5.1 refused trees by the classes, the build's folds removed | 214,152 | -6,076 |
| 5.2 the build's leaf types, `exprfold.c` removed | 213,872 | -280 |
| comment cleanup | 213,872 | 0 (byte-identical) |
| **total** | | **-4,424** |

Against the design's table ("net about -5.5 to -6.5 KB, low confidence"):
the removals (3.1, 5.1, 5.2) came to -6,784 bytes; the added parts cost
more than estimated: 2.3 +1,388 against +350 to +800 (64-bit arithmetic
on the 68000), 4.1 +972 against +150 to +300. Details: `slice1.md` to `slice4.md`.
