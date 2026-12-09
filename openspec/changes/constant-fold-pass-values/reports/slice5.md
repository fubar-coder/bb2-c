# Slice 5 batch (task 7.7)

Run by the coordinator on 2026-12-09 at main 8021a1f6f (the batch of slice
5 runs once, after the last task, as the tasks 7.2 to 7.6 ran only their own
tests). The count of the warning `constfrac` over the sets was measured
afterwards at 74eed4845 (its `blitz2-compiler` equals that of 8021a1f6f,
212,644 bytes: 74eed4845 changes only `tests/corpus/CMakeLists.txt`).

## The run

`cmake --preset amiga -DBLITZ2_PREV=c1edc6a0f -DPREV_NOTLARGER=ON
-DPREV_INTENDED=<the union of prev-intended/7.2.txt, 7.3.txt, 7.4.txt,
7.4-1297.txt, 7.5.txt, 7.6-978.txt, comment and blank lines removed>`
(c1edc6a0f is the base of slice 5), then a clean rebuild and the presets.

| Step | Result |
|---|---|
| clean rebuild | 0 warnings |
| `ctest --preset all` | 2975 of 2975 passed |
| `ctest --preset bug-orig` | 19 of 26 fail on purpose, the same 19 as at the integration (6.2); 7 pass (library tests); no change |
| `ctest --preset originals` | 1774 of 1777 passed (below) |
| `ctest --preset perf` | 25 of 25 within budget |

The three `originals` failures: `corpus_originals` and
`corpus_runerr_originals`, both on `t40_print` in a cell that mixes the
two sides (the port's compiler with the CD's libraries, or the original
compiler with the C libraries): 9E+18 is read by one compiler (#1294, now
"Numeric Over Flow") and a whole Quick is printed by the other side's
`Print` (#234); neither expectation file fits that cell. And `ted_ab_originals`
did not run (its fixture is the first). Fixed by the coordinator in
74eed4845 (four "not judged" entries in `tests/corpus/CMakeLists.txt`);
the three tests then passed (5 of 5 with their fixtures).

## Size of `blitz2-compiler` per task

| Step | Bytes | Change | Source |
|---|---|---|---|
| start (c1edc6a0f, the prev build) | 213,872 | | batch |
| 7.2 shift of a constant with a point folded | 213,336 | -536 | Done note, measured by the agent |
| 7.3 #978 for a fold | 213,436 | +100 | Done note, agent |
| 7.5 every Float literal as its nearest FFP value | not measured | (-704, derived) | no figure in its Done note; 212,732 is the base the 7.4 agent names, and 7.4 merged after 7.5 |
| 7.4 constant with a point as count or bit operand, `constfrac` | 212,540 | -192 | Done note, agent, base 212,732 |
| #1297 a constant evaluation takes whole values only | 212,676 | +136 | commit message, agent, base 212,540 |
| 7.6 #978 for a whole constant with a point | 212,644 | -32 | Done note and the batch |
| **total** | **212,644** | **-1,228** | batch (prev 213,872, the build at 8021a1f6f) |

The sum of the per-task changes with the derived 7.5 step (-536 +100 -704
-192 +136 -32) is -1,228, equal to the measured total; the 7.5 step is the
only figure not named by an agent. Against `integration.md` (218,296 at the
start of the change, 213,872 after slice 4, -4,424): the change as a whole
is -5,652 bytes against the start. The removals of 7.2 (`shifts_point`,
`p5shpoint`, the `p5constresult` branch) and 7.4 (the five refusals) and
7.5 (the original's FFP steps and the table `facts`) outweigh the warning,
the whole-value check and the Byte comparison.

## The changed values and their forms

Values are the compile's or the program's results, measured on the
emulator by the task's agent (Done notes in `tasks.md`).

| Task | Form | Old | New |
|---|---|---|---|
| 7.2 | `rb.b=1.5 LSL 2`, `(1.5 LSL 2)+3` | run time shift (code) | folded: 6 and 9, one Quick constant each (the value was equal; the executable is smaller by 12 to 828 bytes) |
| 7.2 | `x.f=1/(0.5 LSL 1 - 1)` | compiled, "computed at run time" | "Division by Zero" at compile time |
| 7.2 | `#c=1.5 LSR 1` | "Illegal Constant Expression" | 0 (the Quick .75 rounded down); replaced by #1297 below |
| 7.3 | `If a=$80+$10`, `$80+$10=a`, `a<>$80+$10`, `a=$100-$70`, `a=(-$70 AND $FF)` (a Byte $90) | 0 / -1 (the fold compared as a Word 144 against -112) | -1 / 0 (the constant is the byte it stands for, as the literal `a=$90`) |
| 7.4 | `NPrint b LSL 2.0`, `b LSL 1.5`, `q LSL 2.5` | "Illegal Operator for Type" | 12, 6, 6 (the original the same) |
| 7.4 | `rq.q=3 LSL 2.5`, `x.w=x LSL 2.0`, `l ASR (3/2.0)` | refused | 12, 12, 50000 |
| 7.4 | `rf.f=vw AND 1.5`, `rf.f=Not 1.5`, `rf.f=vw AND (vq+0.5)`, `rf.f=1.5 LSL b`, `rf.f=q LSR (1.5*q)`, `5 BitSet 1.5` | refused | 1.0, -2.0, 3.0, 12.0, .375, 7 |
| 7.5 | every Float literal (`f.f=1.3`, `f.f=1.3+0`) | the original's FFP steps: `f=1.3` $A6666741 (a different last bit than the fold) | the nearest Float of its text, $A6666641, equal to the fold; seven literals of the sets move by one bit, `9E+18` by 2.4 % |
| 7.5 / #1294 | `9.5E+18` and above | the largest Float $FFFFFF7F | "Numeric Over Flow" (a new compile error, severity 4) |
| 7.4 / #1297 | `#c=1.9`, `#c=Pi`, `#c=32767.9`, `#c=1.5 LSR 1`, `#c=3.5 ASR 1`, `MOVEQ #1.5,d0`, `Dcb.b 1.5,0`, `z.l=~1.5~` | accepted (truncated) | "Illegal Constant Expression", as the originals |
| #1297 stays | `#c=2.0` 2, `#c=1.5 LSL 1` 3, `#c=4 LSL 1.5` 8, `#c=2.5 AND 1` 0 | accepted | accepted (the user: it stays, declared as a deviation; a kind-B row) |
| 7.6 | `If a=144.0`, `143.5+0.5`, `72*2.0`, `1.44E2`, either order, under a Long, Quick or Float destination (a Byte $90) | 0 | -1 as `a=144` (a Long comparison) |

The prev comparison of the batch against c1edc6a0f found no executable
of the CD, no library, no file of TED and no site example changed beyond
the lists below.

## The union of the lists

`prev-intended/*.txt` of slice 5 (the entries are `test:source` or a test
name; comment lines removed):

| List | Entries | What changes |
|---|---|---|
| 7.2 | 30 | tests that held a shifted constant (all smaller), `const-eval`, `const-eval-errors` `div0-point-shift`, `expr-tsr-shift-point`, the bug-orig tests of #1235 with such a shift |
| 7.3 | 1 | `compiler-byte-const-compare` (the test itself, size unchanged) |
| 7.4 | 31 | sources the previous compiler refused (`expr-tsr-shift-count`, `-bitop-float`, `-const-bitshift`, `-shift-float`, bug-orig compare tests) |
| 7.4 (#1297) | 9 | `const-eval-errors` `frac-*`, `over-moveq-point`, `size-point` (a non-whole value refused) |
| 7.5 | 10 | `corpus` and `corpus_runerr` `t40_print`, `const-fold-values*`, `expr-float-point-compare`, `expr-fold-compare-point`, `compiler-point-literal-overflow`, `compiler-exponent-largest*` |
| 7.6 (#978) | 0 | none beyond the others (`prev-intended/7.6-978.txt` has no entry) |
| **union** | **81** | no duplicates between the lists |

`prev-intended/7.5-measured.txt` (task 7.1's measurement, 20 lines of
comment and entries) is not part of the union. No entry is a CD
executable, a library, a TED file or a site example; none is larger
(`PREV_NOTLARGER=ON`).

## The count of `constfrac` over the sets

The warning is on by default and prints on the console only. One-off
analysis (scratch scripts, nothing committed): `blitz2-compiler` of
212,644 bytes, run on the host under volamos 0.25.0 (the port's
`mathffp.library`, 68000 interpreter), one call per source: `-s SOURCE -e
OUT` with the source's directory as current directory and the assigns of
the `corpus_cd` run (`blitz2:`, `blitzlibs:`, `libincs:`, `blitzincs:`,
`includes:`), the lines `SOURCE:LINE: warning: ... [NAME]` collected.

### The CD (the 724 sources of `corpus_cd_prev`)

| | Count |
|---|---|
| sources | 724 (715 tokenised, 9 text sources the runner skips) |
| compiled (return code 0 or 5) | 493 |
| `constfrac` | **0** |

Of the 715 sources the runner compiles, 712 give the result of the table
`tests/data/blitz2-cd.tsv` (493 ok, 219 refused as there); the three that
differ are `DEFENDER.BB2` (here "Can't Load Resident", where the table has the compile ok with the editor's own `.xtra`) and the two `LIBMACS.BB2` (refused here, ok in the table); their sources were not searched for the warning's forms, so they are the one gap of the CD count.

The other type warnings of the CD for comparison: `divfrac` 82,
`floattop` 41, `shiftwrap` 42, `shiftfrac` 9, `divquick` 4, in total 178
(`longwrap` 0). The counts are of the 493 sources that compile; a source
refused earlier gives the warnings before its error only.

### The corpus (`tests/corpus`, 142 sources: tests 74, tests-runerr 64, tests-req 3, tests-serial 1)

All 142 compile. `constfrac` **0**; other warnings: `divfrac`,
`floattop` and `longwrap` together 6 (in `t02_float`, `t10_sort`,
`t13_env`, `t53_fileran`). The matrix of `tests-exprmatrix` is a model, not
a source.

### `tests/blitz2` (148 `.bas` sources)

None compiled: every `.test.bas` needs the harness' macros of the BASIC
test model (`Macro not Found` at the first line of its case) and `.test.bas`
sources are not plain programs, so the count here is a lower bound for
what the sources hold. Before that error the compiler printed `constfrac`
for four places and other warnings for one source:

| Source:line | Form |
|---|---|
| `tests/blitz2/const-eval.test.bas:39` | `#p6=2.5 AND 1` |
| `tests/blitz2/const-eval.test.bas:40` | `#p7=Not 1.5` |
| `tests/blitz2/const-eval.test.bas:41` | `#p9=1.5 AND 2.5` |
| `tests/blitz2/const-eval.test.bas:42` | `#p11=4 LSL 1.5` |

(Those are the constant evaluation's own places, which the test expects.)
The tests written for the warning name their places themselves: the 8 of `compiler-cli/warn_constfrac.bas` (lines 15 to 22, its `.expect`, run by `compiler_cli`) and the cases of `expr-tsr-shift-count`, `expr-tsr-bitop-float`, `expr-tsr-const-bitshift` and `expr-tsr-shift-float` (not counted here).

So: the warning fires **0 times** over the 724 CD sources and **0 times**
over the corpus; the places are in the tests written for it.

## Issues of the slice

| Issue | State | Title |
|---|---|---|
| #1294 | fixed in 796b92403/3e09b0b58 (still open on GitHub until the push) | A number with an exponent from about 9.0E+18 to 9.22E+18 is read as the largest Float (`f.f=9E+18`) |
| #1295 | open | `BitTst`, `BitSet`, `BitClr` and `BitChg`: tests with variables and of their precedence |
| #1296 | closed | A negated constant with a point is "Illegal Constant Expression" in a constant evaluation (`#c=-1.5`), moot by #1297 |
| #1297 | fixed in ca67cfca1 (open on GitHub until the push) | A constant evaluation accepts a value that is not whole (`#c=1.9`), which the original refuses |
| #1298 | open | A word variable compared with a constant from 32768 to 65535 never matches (`If w=$9000`), the Word counterpart of #978 |
| #1299 | open | `BitTst` of a variable under a Long destination is 65535 instead of -1 (`rl.l=a BitTst 2`) |
| #1300 | open | A constant evaluation beyond the Long range gives 0 instead of Numeric Over Flow (`#b1=5000000000000000000.0`) |
| #1301 | open | Probably dead branches of the build side constant code (`constemit` Long/Quick sign extension, `byteconst` `x.0`) |

## Decisions of the slice

In `~/.local/share/bb2-c-work/decisions/rounds/first-release/decisions.md`
(headings `## 2026-12-0[89]`):

* 2026-12-08 A shifted constant with a point: folded like a Quick variable
* 2026-12-08 Fold exceptions (reports/fold-exceptions.md): #978 and the wording
* 2026-12-08 Fold exceptions: point constants as Quick variables; literals read exactly
* 2026-12-08 The fold exceptions as slice 5 of constant-fold-pass-values
* 2026-12-08 Slice 5 of constant-fold-pass-values: GO for the procedure
* 2026-12-08 Slice 5 item 3: the warning, constant expressions, Float constants
* 2026-12-08 Slice 5: a count with a Quick constant; GO for 7.5; 9E+18
* 2026-12-08 Slice 5 item 3 covers BitTst/BitSet/BitClr/BitChg; an issue for their tests
* 2026-12-08 Task 7.2's findings: `#c=1.5 LSR 1`; negative point constants
* 2026-12-08 A non-whole value in a constant evaluation is refused, as the original
* 2026-12-08 #978's width: measured in 7.6
* 2026-12-09 Task 7.4/#1297 findings: whole values with a point; two port bugs
* 2026-12-09 #978: a whole constant written with a point; dead constemit branches
* 2026-12-09 A host-native blitz2: inventory after slice 5 (not of this change)

## Notes

* Tooling: a trailing `;` in the `PREV_INTENDED` string makes
  `prev_results` fail with "PREV is required" (reported by the 7.6
  implementer); the batch's string had none.
* The sync of the delta specs and the archive follow, the user decides
  (round entry "Slice 5 ...: GO for the procedure").
