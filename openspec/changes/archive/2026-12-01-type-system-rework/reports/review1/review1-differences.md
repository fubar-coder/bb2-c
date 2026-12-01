# Review 1 of type-system-rework: the differences between the originals (1.95, 2.10) and the port

Analysis of 2026-11-30 for main bb19bc34a (the change is implemented). It
answers the user's review 1 of 2026-11-29 ("Wo gibt es aus welchem Grund
welche Unterschiede zwischen Original (1.95/2.10) und dem aktuellen Stand der
Portierung, bzw. welche Beispiel-/CD-Programme werden dadurch wie
beeinflusst?") and carries out Q10, option (b) (the 318 `^` cells of the
expression matrix). Nothing in the repository was changed. Working data:
`~/.local/share/bb2-c-work/review1/` (section 7).

## Summary

1. **Every difference found has a listed cause.** The port differs from the
   originals in the typing and the values of expressions through the
   mechanisms M1 to M21 of the rework (#1235, section 2.1; M2 and M21
   describe places where the port keeps the originals' value: the wrap of a
   whole value to a Quick, and the exceptions that only warn) and through
   the earlier fixes of original bugs (section 2.2). No measured value is outside them. 1.95 and
   2.10 agree with each other in every measurement.
2. **The CD on main** (2,840 measured lines of the 212 programs whose code
   the rework changed; 4,899 value tests with 24 value sets each, measured
   again for this review): with the port as shipped (its C libraries) 1,496
   lines can give another value than the originals:
   * 1,087 only beyond the Quick or Word range (the port has the exact or
     the clamped value, the originals a wrapped one); 1,246 of the 1,476
     lines with such a difference need an operand at the end of its type,
     230 lines of 45 files are reached with operands up to 1000 (appendix A);
   * 329 only in the last 1/65536 steps (mostly negative values);
   * 80 with another value inside the ranges, in 27 programs: a Quick with a
     fraction under a whole destination (37 lines), a right shift of a
     negative Word (20), a constant with a point beside a whole number (7), a
     Quick shifted with its fraction (4), `Mod` (4), `2^n` beyond the Long
     range (3), a negative Quick rounded down (2), #1208/#1209 (3).
   * 1,344 lines give the same values in all 24 sets; 50 of the 212 programs
     have only such lines, 83 differ only beyond the ranges, 52 at most in
     the last steps.
   With the CD's libraries (the compiler alone) the numbers are 1,479 /
   1,071 / 329 / 79; the libraries' fixes add 17 lines, all but one only at
   -32768.
3. **Since 8.2** (22b8590a7) Q12 of 2026-11-29 brought 107 lines of 39 files
   back to the originals' values (`INTUITOOLS.BB`:262 `fl=$8000` and
   `CCK.BB2`:697 among them, measured in the programs' own context); nothing
   moved away. The 79 lines with another value inside the ranges have exactly
   8.2's values; its per-line table stands.
4. **Visible in a program** (by reading the sources around the measured
   lines; no program was run as a whole): `EXPLORER1.4.BB`:1540, 1565, 1581
   (a creature's protection 80 % / 75 % instead of 0; kept by Q13),
   `ISOBLASTER.BB`:82, 83, 106 (thrust and movement follow the finer angle),
   `ART5.BB`:114 (one pixel in some sets), the `LINE_TORUS` demos (the angle
   step 0.06 % smaller), `CHECKS.BB2`:40 and `WBSNAKE.BB2`:45, 46 (the last
   digits). The other lines need values their programs do not use (negative
   coordinates under `LSR`, fractions in counters, operands beyond 32767).
5. **Warnings, errors, traps.** 49 of the CD's 496 compiling sources get
   type warnings on the command line, 170 in all (`divfrac` 74, `shiftwrap`
   42, `floattop` 41, `shiftfrac` 9, `divquick` 4; 8.2: 181 in 51); the
   editor shows none. No CD source that compiled before the rework fails
   after it. A division or
   `Mod` of a Long or Quick by a run-time 0 traps in the port where the
   originals go on with $7FFFFFFF or the dividend: not measured on the CD
   (no value set has a divisor 0).
6. **Q10.** All 318 `^` cells are measured (port with both library sets, 2.10,
   1.95). The power itself agrees bit for bit with the originals in every
   measured cell (only the sign of #1189 differs), so no tolerance is needed
   for `^`; proposed anyway for future use: Float relative 2^-22, Quick
   2/65536, whole 1. 66 cells agree exactly; 252 differ by decided rules and
   beyond any tolerance: 108 wrap where the originals saturate (I8), 80 have
   the sign of #1189 and the rounding down (one step in magnitude), 64 index
   cells read another element or raise the runtime error through that sign.
   They can go back into the matrix as #1235/#1189 cells with the originals'
   values as declared deviations; the port's value is exactly the rework's
   conversion of the measured Float power (376 of 376 checked). What to
   change: section 5.4.

## 1. Scope, sources, method

**Question** (the user, 2026-11-29; decision log `rounds/tree/decisions.md`,
"two reviews after the change", review 1): where, and for which reason, does
the port after `type-system-rework` differ from the originals (blitz2 1.95 and
2.10) in the typing and the values of expressions, and which example programs
(the CD, Aminet) does that affect, and how.

**State reviewed:** main bb19bc34a; `build/amiga/blitz2/blitz2` is the build of
5af706d85 (the last commit that changes the compiler). The originals: 1.95 =
`build/amiga/programs/blitz2/ref/blitz2`, 2.10 = the CD's `BLITZ2/BLITZ2`.

**What is taken from the change's documents** (not derived again): the rules
(`specs/compiler/expression-types/spec.md`), the deviation rows of
`docs/blitz2/deviations.md` (rows `exprtyping_classify` to `p5typewarn`, and
the kind-F rows of the earlier expression fixes), design.md ("Q12: the classes
of places that move away from 1.95", "Findings of task 6.1", "Findings of the
whole-to-Quick wrap"), `reports/8.2-cd-aminet-values.md` (the changed lines of
the CD and their classes), `reports/select-case-original.md`,
`reports/1231-severity-and-not-bug.md`.

**What was measured for this review** (Amiberry, at most 4 emulators at once;
all data local under `~/.local/share/bb2-c-work/review1/`):

1. **The CD's changed lines again, with the port of main.** The 8.2 report
   measured the port at 22b8590a7; since then Q12 of 2026-11-29 (cc4770808: a
   whole value converted to a Quick wraps as in the originals) changed values,
   and the report's addendum left its tables as they were. The value tests of
   8.2 were generated again with its generator (`wt82/tools/gen.py`, the list
   of changed lines from `wt82/cd-lines.json`: 3,183 lines of 211 files),
   compiled with four configurations and run: the port with the CD's
   libraries (`post`, as 8.2), **the port with its own C libraries**
   (`postc`, the port as a user runs it; not in 8.2), 1.95 and 2.10 with the
   CD's libraries. 5,041 tests, 24 value sets each (W+ whole 3 to 100, W-
   the same signed, Wk whole to 1000, F+/F- fractions, Fk fractions to 1000, E
   four edge sets at the ends of each type). Classified with 8.2's scripts
   (`ana.py`, `classify.py`, `tag.py`, `report.py`), so the classes are
   comparable with 8.2's.
2. **The command-line warnings of the CD's 496 compiling sources** again
   (`blitz2-ab3 -s SOURCE -e RAM:x`, BB2 mode, the CD's libraries): Q14 to Q16
   of 2026-11-29 changed `shiftwrap` and added `quickwrap`.
3. **The 318 `^` cells** left out of the expression matrix (Q10), and with
   them every `^` cell of nine contexts (section 5).

**Not measured, taken as reported or stated as a limit:**

* Aminet: 8.2's 9 changed lines (16 tests) are not run again; their state is
  inferred (section 3.7).
* The lines 8.2 could not test (26) and the program tails and offset-only
  lines (180 + 137) stay as in 8.2.
* The value sets are not the programs' runs: "same" means the same in 24
  sets, "differs" names the kind of value that is needed. No example program
  was run as a whole and compared on the screen.
* A division or `Mod` by a run-time 0 (the trap, M13) is in no value set.
* AB3 mode (`blitz2-ab3` in AmiBlitz3 mode against AmiBlitz3) is not part of
  the question; `reports/section4-8-report.md` covers it.
* The comparison finds lines whose *code* the change altered (8.2's method,
  Q11 option b). A difference between the port and the originals that existed
  before the rework in a line the rework did not touch (an earlier fix, a
  library fix) is found only by the second comparison (`postc` against `post`)
  where the line is one of the 3,183, and is otherwise known only from its
  issue (section 2.2).

In the tables "measured" marks a value read from an emulator run of this
review or of the named report; "inferred" marks a conclusion from rules or
from source reading.

## 2. The mechanisms

Each mechanism: what the originals do, what the port does, why (issue,
decision), how a program is affected, and where it is pinned (test, matrix
cells). "Original" means 1.95 and 2.10; no difference between the two was
measured anywhere in this review (4,899 CD value tests, 1,814 `^` cell
measurements, the 2,650 rows of the matrix's `measured.tsv`). The decision labels are
those of `docs/blitz2/deviations.md` and of the decision log
(`rounds/tree/decisions.md`); "Q12 of 2026-11-29" and the like are the late
questions, "Q1" to "Q20", "I1" to "I9", "N1", "N2", "D1" to "D7" the
planning rounds of 2026-11-26 to 2026-11-28.

The CD columns name the class of section 3 that counts the mechanism's
lines.

### 2.1 Mechanisms of the rework (#1235, kind B, an extension of the port)

| # | Mechanism | Originals | Port | Why | Effect on a program | Pinned by | CD class (section 3) |
|---|---|---|---|---|---|---|---|
| M1 | A Quick operation leaves the Quick range | every Quick operation is a 16.16 operation that wraps beyond +-32768 (`x.q=q+q` with `q=20000`: $9C400000 = -25536) | computed in 48.16; the conversion of the 48.16 (or Float) result to a Quick rounds down and saturates ($7FFFFFFF / $80000000); a comparison or a whole destination sees the exact value (`If q+q>40000` true, `r.l=q*300` 90000) | spec "An operation with a Quick is computed in 48.16", "The conversion to a Quick rounds down and saturates"; I7, round 1; deviations.md rows `exprtyping_classify` and `floattolong2` | another value only when an operand, an intermediate or the result leaves -32768..32767.99998: the port keeps the exact value or the range end, the original a wrapped one. Programs that count on the wrap of a Quick (none found on the CD) break; programs that overflowed by accident now give the mathematically right or the clamped value | `expr-tsr-quick48`, `expr-tsr-conv-quick` (`saturation`), `expr-tsr-order`; matrix: 764 cells before Q12, 472 of them (whole operands) back at the original's value since Q12 | "beyond the range" |
| M2 | A whole value converted to a Quick | wraps: the whole number modulo 65536 is the signed integer part (`fl.q=$8000` -32768) | the same (since cc4770808; before it the port saturated) | Q12 of 2026-11-29, option (d) | none. Only a compile-time warning `quickwrap` on the command line for a constant that loses bits | `expr-tsr-conv-quick` (`a_whole_constant_wraps`, `a_whole_expression_wraps`, no deviations) | - |
| M3 | A whole operation is one step wider than its operands | a Byte or Word operation is computed in the type of the destination or the type so far (`NPrint w+w` with `w=20000`: -25536); shifts and `NOT` of a Byte or Word are Long operations | Byte to Word, Word to Long, Long stays Long (`NPrint w+v` 40000; `r.l=w*w` exact); a narrow destination wraps the exact value | spec "A whole-number operation is one step wider than its operands"; deviations.md row `exprtyping_classify` | another value only where a Word sum or product leaves the Word range and the place is wider than a Word (Print, a Long or Quick destination, a comparison, an index) | `expr-tsr-whole-width`, `expr-tsr-const-whole`; matrix cells `compiler-expr-1235-*` | "beyond the range" |
| M4 | No destination (`Print`, `Str$`, untyped parameters) | the type so far decides: a Quick sum wraps, a Long beside a Quick drops the fraction (`NPrint 100000+q` 100001) | a 48.16 result is passed at run time as a Quick, a Long or a Float (`NPrint q+l` 100001.5, `NPrint q+20000` 40000) | spec "Without a destination a 48.16 value is a Quick, a Long or a Float"; rounds 2 and 3 | a printed value keeps its fraction or its size; text output can differ | `expr-tsr-print`; 24 matrix cells | "beyond the range" (Print lines) |
| M5 | The last 1/65536 step | `quickmult`/`qdivide` cut towards zero with their own last bit; a Float to a Quick is cut towards zero (`x.q=f/10`, `f=-144`: $FFF1999A) | a 48.16 product or quotient is cut down (towards minus infinity); a Float to a Quick is rounded down ($FFF19999); a whole `/` that keeps its fraction is cut to 16.16 | Q1 "Immer abrunden"; I7; Q12 class G of 2026-11-27 (not restored, it would break as many places as it restores); class C1 | one step (0.000015), almost only for negative values; a few steps where the value goes on through `Sin`/`Cos` or a constant factor. Visible only where such a value is compared for equality or scaled up before it is cut to a whole number | `expr-tsr-conv-quick` (`a_float_rounded_down`), `expr-tsr-div-exception` (`u` $0A3C against $0A3D) | "last steps" |
| M6 | A Quick under a whole destination or beside a Long | a Quick fetched under a Long type so far is cut to a whole number before the operation (`r.l=q*2` with `q=1.5`: 2; `r.l=l-q`: 9 for `l=10`) | the operation is computed with the fraction, the result rounded down at the end (3; 8) | #1235 replacing #1178; spec "The destination does not change the computation" | another whole value whenever a Quick operand has a fraction; none for whole values in Quick variables (the usual case of default-typed counters) | `expr-tsr-destination`, `expr-tsr-quick-whole`; matrix `compiler-expr-1178-*` (362 + 32 cells) | "a Quick is no longer cut before the operation" |
| M7 | A right shift of a negative Byte or Word | shifted as a Long (sign-extended to 32 bits first): `x.w=w LSR 3` with `w=-3`: -1; `NPrint -8 LSR 1` 2147483644 | shifted in the operand's own width: 8191; 32764 | planning Q14 "Eigene Breite" (class F not adopted) | another value only for a negative left operand of `LSR` (for `ASR` only the width of the result) | `expr-tsr-shift`; 144 matrix cells | "a right shift in the operand's own width" |
| M8 | A Quick shifted | under a Long type so far the Quick is rounded down before the shift (`r.l=q LSL 2`, `q=1.5`: 4); a Quick count makes the shifted whole number fractional (`NPrint x LSR h`, `x=3`, `h=2.5`: .75) | the Quick keeps its fraction bits (6); the count is whole (a Quick count rounded down: 0) | round 2 "Bleibt Quick"; planning Q15; class H not adopted | another value when the shifted Quick has a fraction (ISOBLASTER reads its sine table at a finer angle) or when a Quick is shifted right by a count that reaches its fraction | `expr-tsr-shift`, `expr-tsr-shift-count`, `expr-tsr-quick-whole`; 224 + 32 matrix cells | "a Quick keeps its fraction in a shift" |
| M9 | A constant with a point beside a whole number | under a Byte type so far it is cut to a whole number at once (`rb.b=1.5*vb`, `vb=2`: 2; `cprotect.b=swordhit*.8`: 0); in a constant expression without a destination `2.0` is whole (`NPrint 3/2.0` 1); beside a Word it is a Quick or a Float by the type so far | never whole: a Quick when its written value is exact in 16.16 or a Quick is the other operand, else a Float (`rb.b=1.5*vb` 3; `NPrint 3/2.0` 1.5; `r.l=l*0.5` with `l=-3`: -2) | #1231 (kind F); #1235 main row; Q8; question 9 and Q13 of 2026-11-29 | a Byte expression with a fraction factor gives the product instead of 0; `x/180.0` beside a Word is a Quick quotient (5th digit of a Float result); a negative product rounds down | `compiler-point-whole-div` (`fixed-orig = 1231`), `expr-tsr-const-point` (cases `cd_checks_joystick_step`, `cd_wbsnake_angle`); 133 matrix cells | "a constant with a point beside a whole number" |
| M10 | `Mod` | modlib's rule: the remainder of the division towards zero, the divisor added when it is negative (`-7 Mod -3` -4, `7 Mod -3` 1); a Quick `Mod` drops the dividend's fraction; a Float `Mod` cuts both operands with `SPFix` | the floor Mod a - b*floor(a/b), exact with fractions (`-7 Mod -3` -1, `7 Mod -3` -2, `5.25 Mod 2` 1.25); the Float `Mod` exact on the FFP values | #1197, #1198 (kind F; planning Q2 "Floor"; class K); the Float `Mod`: decision of 2026-11-29, point 4; #1237 (modlib: the Word -32768 Mod -1 is -2 instead of 0) | none for whole operands with a positive divisor; another value for a negative divisor or a fractional operand | `expr-tsr-mod`, `expr-constmod-sign`; 522 + 12 + 10 matrix cells | "floor Mod, exact with fractions" |
| M11 | A Float beyond the Long range to a whole number | `SPFix` saturates: `r.l=f` with `f=1e10`: 2147483647; under a Word -1 | cut towards zero and wrapped to the low 32 bits: 1410065408 | I8, planning Q7; deviations.md row `floattolong2` | another value only for Float values of 2^31 and more (`2^n` with n >= 31). Warning `longwrap` for a constant | `expr-tsr-conv-whole`; 31 matrix cells with a known power, 108 of the 318 `^` cells of section 5 | "a Float beyond the Long range wraps" |
| M12 | A negative Quick to a whole number | a top `/` of a Quick under a Long is cut towards zero (`cw/4`, `cw=-3`: 0); `Int` of a negative Quick quotient towards zero | rounded down (-1; `Int((hit/fired)*100)` -160 against -159 for 64/-40) | round 1; class I not adopted; spec "The conversion to a whole destination rounds down and wraps" (a Float is still cut towards zero, class B) | another value (by 1) only for negative values with a fraction | `expr-tsr-conv-whole` | "a negative Quick is rounded down" |
| M13 | A division or `Mod` by a run-time 0 | a Long `/` gives $7FFFFFFF, a Long or Float `Mod` the dividend (ldivlib, modlib); a Byte, Word or Float division traps in the CPU | the CPU's division trap for every type and destination; with runtime error checking the "Division by Zero" error where it was given | D1/D7 of 2026-11-28; deviations.md row `operate, divzerochk` | **a runtime trap** (Software Failure / the debugger) where the original went on with $7FFFFFFF or the dividend. No CD line was run with a zero divisor (the value sets have none), so the affected programs are those that divide a Long or Quick by a variable that can be 0: not counted | `expr-tsr-div0-trap`, `expr-tsr-div0-checked` (10 cases each, the original's values declared) | not measured (section 3.6) |
| M14 | Bit operators, `NOT` and shifts under a Float destination | refused: "Illegal Operator for Type" (`rf.f=b AND 1`, `rf.f=b LSR 1`, `rf.f=Not w`) | whole and Quick operands compile, the whole result is converted at the end (1.0, 1.0, -6.0); a Float operand stays refused | planning Q17, decisions of 2026-11-28 (two entries "under a Float destination"), Q-B "Option (a1)" | **compiles now**: no existing program is affected (it did not compile) | `expr-tsr-bitop-float`, `expr-tsr-shift-float`; matrix `compiler-expr-1235-*-now-*` (2,827 cells: 640 shifts, 496 + 264 bit operators and others) | - |
| M15 | A shift count with a point | a constant with a point as the count compiles under a Byte or a Quick destination (`rq.q=3 LSL 2.5`: 12) | refused whatever its value ("Illegal Operator for Type"); a constant expression that is whole by its value is accepted (`l ASR (3/1.5)`) | Q-A "Option (a)", O1-O3 of 2026-11-29 | **a compile error** for a source that shifts by a literal with a point. None of the CD's 496 compiling sources and of Aminet's 39 gets a new error (8.2: the same errors before and after) | `expr-tsr-shift-point`, `compiler-expr-1235-refused` (152 cells, 32 + 8 + 16 + 8 named in design 6.1) | - |
| M16 | Comparisons, `If`, `While`, `Until` | the type so far reaches both operands: a Quick under a Long is cut (`r.l=(q>1)` 0 for `q=1.5`), a Long under a Quick keeps its low word, a Quick sum wraps before the comparison | both operands are compared with their exact values in the wider format (`If q+q>40000` true for 20000.5; `r.l=(l/3>3.2)` 0) | #1177, #1183 (kind F), then spec "Comparisons compare the full value" | another branch where an operand has a fraction under a whole type so far or leaves its range | `compiler-compare-compound-left`, `expr-tsr-compare`; matrix `fix1177` (296 cells) | in "beyond the range" and "a Quick is no longer cut" (condition lines) |
| M17 | `Select`/`Case` | each `Case` is converted to the type of the `Select` value first (`Select w` with `w=3` matches `Case 3.5`; `Select b` with `b=-1` matches `Case 255`) | compared exactly in the wider type | #1238 (kind F) | another branch for a `Case` that the Select's type cannot hold. Static scan of the CD's 724 and Aminet's 261 sources: no such `Case` (`reports/select-case-original.md`); STARTREK.BB2's `Case -sw` differs only for `sw=-32768` | `select-case-exact` (`fixed-orig = 1238`) | none |
| M18 | Constant expressions | folded by running the generated code: a constant `/`, `Mod` or shift can differ from the variable form (`x.l=1-1.25/3` against `y.l=1-q/3`); a whole constant takes the type so far or `DEFTYPE` | the value of the variable form; a whole constant takes its smallest type (`-8` is a Word) | spec "A constant expression gives the value of its variable form", "A whole constant takes its smallest type"; #1225, #1229, #1230, #1233, #1236 | a constant expression can give another value (the same classes as M5 to M10, at compile time); no CD line was found whose only cause is the fold | `expr-tsr-fold`, `expr-tsr-const-bitshift`, `expr-tsr-const-whole`; 22 + 12 + 6 matrix cells | within the other classes |
| M19 | A later array index | without runtime error checking a Word (`g(1,y*200/2)` with `y=200`: element 52768), with it a Long (20000): two builds, two elements | every index a Long in both builds (20000) | #1179 (kind F); spec "Every array index is evaluated as a Long" | another element where a later index leaves the Word range or has a Quick with a fraction | `expr-tsr-array-index`, `compiler-expr-1179-*` | index lines within the classes above |
| M20 | `Int` and `Frac` of a 48.16 argument | the argument is a wrapped Quick | `Int` is the whole part towards zero as a Long, `Frac` the fraction with the sign; an "OverFlow Error" only with runtime error checking and overflow checking | decisions of 2026-11-28 (4.5) | another value only beyond the Quick range | `expr-tsr-intrinsic`, `expr-tsr-intrinsic-checked` | "beyond the range" |
| M21 | Exceptions that keep the original's reading | - | a whole `/` under a Quick or Float destination keeps its fraction (reached through `+ - *` and the unary minus), a whole `/` beside a Quick keeps it, the top operation under a Float destination runs in Float, a whole shift at the top or through `+ -` under a Quick destination is shifted with fraction bits, a left shift of a Quick that is the whole expression wraps | Q12 classes A, B, C1, C3, D, E, J of 2026-11-27 | **no value difference by design**; each such place gets a warning on the command line (`divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`), none in the editor | `expr-tsr-div-exception`, `expr-tsr-div-beside-quick`, `expr-tsr-float-top`, `expr-tsr-shift-top`; `tests/ab3/model/warn-*` | warnings (section 3.5) |

### 2.2 Earlier fixes of original bugs that change expression values (kind F)

These were fixed before the rework and stay; they are part of the answer
because the port's value is not the original's. All are in
`docs/blitz2/deviations.md` with their tests.

| Issue | Originals | Port | Effect | CD/Aminet |
|---|---|---|---|---|
| #1189 (library) | `^` with a negative base drops the sign: `(-3)^3` is 27 | -27 for a whole odd exponent; a fractional exponent stays the power of the absolute value | another sign; in an index the element or a runtime error (section 5) | not in the changed lines of 8.2 (the three `^` lines have a positive base) |
| #1187 | `If`, `While`, `Until` on a Float test what the code before left in d1 | the value is tested | another branch (the original's is not predictable) | every Float condition; 2 bytes per condition |
| #1208 | a negative whole constant under a Quick type so far is made by `swap`: `q=On` is -1/65536 | -1 | the stored value; truth values the same | `DUAL.BB`:60 `happy=On` (measured) |
| #1209 | `NOT`, `AND`, `OR`, `EOR` of a Quick work on the 16.16 bits (`NOT 3` -3.0000153; `1.5 OR 2.5` 3.5) | on the whole part (rounded down), a whole result (-4; 3) | another value of the flag, the truth value of a toggle kept | `DUAL.BB`:135, 154 `high=NOT high` (measured); matrix 220 cells |
| #1182 | a comparison as the right operand converts the left one down to a Word (`lw AND (a=b)` loses the high word) | the boolean is converted up | another value for a Long, Quick or Float left operand | not found in the changed lines |
| #1217, #1218 | a Byte `AND`/`OR`/`EOR` leaves bits 8-15 of the register (`If (mb AND zb)=zw` false) | Word opcodes | a comparison after a Byte bit operation | not found |
| #978 | `a.b=$90 : If a=$90` never matches | matches | equality of a Byte with a constant 128-255 | not measured here |
| #1070 | a Quick literal that rounds to 32768.0 wraps to -32768 | the nearest Quick that fits | only literals 32767.999.. | none |
| #1044, #1219 | a constant divisor 0 crashes the compiler or gives $7FFFFFFF | compile error "Division by Zero"; `5 Mod 0.5` compiles | **a compile error** instead of a crash or a meaningless value | none (no CD source changes) |
| #1185 | an operator whose left operand is in d7 computes a wrong value | compile error "Expression too Complex" | **a compile error** | none (the closest 49 places stay below it) |
| #9 | `=<` is compiled as `<>` | as `<=` | another branch | `HYPERHELP2.BB2` uses it but does not compile for another reason |
| #146, #199, #234 (libraries) | the CD's `quicktofloat` gives "-0" for 0 and +32768 for -32768 (#146); `quickmult` for products that do not fit (#199); `Print` of a Quick whose fraction rounds to 0 leaves the point ("1.", #234) | fixed in the C libraries | last bits; the Quick -32768 as a Float has the right sign | measured as the difference between the port's two library sets (section 3.7): 69 tests, all in the edge sets |

### 2.3 Counts in the tests (declared deviations = the pinned differences)

Counted from the committed tests (the `[deviations."compiler=orig195"]`
tables; a check that is declared `== fail` for the original is one pinned
difference):

* `tests/blitz2/expr-tsr-*`: 35 tests, 324 checks, 132 of them with a
  declared original value that differs (93 in tables without a case, 39 in
  per-case tables: the division traps, the checked index and the overflow
  check); the other checks pass with 1.95 as well.
* The expression matrix (40,561 cells; counted from the check lines of the
  committed tests, the `Print` sources not included): 24,510 agreement and
  5,450 baseline cells agree with the originals; cells with a declared
  difference: #1177 296, #1187 166, #199 52, #1178 362 (+32 with #1189),
  #1188 57 (+8), #1189 480, #1209 220, #1235 1,695 cells with another value
  and 2,689 cells that compile now. design.md ("Findings of task 6.1") gives
  the named cells of the rework as 5,377 at task 6.1: 2,318 with another
  value, 2,827 that compile now, 152 refused now, 318 left out (section 5);
  Q12 of 2026-11-29 took 472 of the value cells back to the original's value.

## 3. The CD's example programs

All numbers of this section are measured (method: section 1, point 1) unless
marked. "CD libs" is the port's compiler with the CD's libraries (the
configuration of 8.2 and of `corpus_cd`): it shows the compiler alone. "C
libs" is the port's compiler with the port's libraries: the port as a user
runs it; it adds the libraries' fixes. The originals always run with the
CD's libraries. 1.95 and 2.10 gave the same value in every test.

### 3.1 The result in numbers

Of the CD's 724 sources 496 compile with the port, before and after the
rework alike (the same 219 errors; 8.2). The rework changed the code of 212
of them (8.2);
the other 284 have the executable they had before the rework and are not in
this comparison. In the 212 programs 3,183 source lines changed (211 files).

| | 8.2: 22b8590a7, CD libs | main, CD libs | main, C libs |
|---|---|---|---|
| Value tests (valid) | 4,915 | 4,899 | 4,899 |
| ... with the same values in all 24 sets | 3,073 | 3,189 | 3,169 |
| ... with another value in a set | 1,842 | 1,710 | 1,730 |
| Lines measured | 2,840 | 2,840 | 2,840 |
| Lines with the same values in all sets | 1,254 | 1,361 | 1,344 |
| Lines where the port gives another value than the originals | 1,586 | 1,479 | 1,496 |
| ... only beyond the Quick or Word range | 1,182 | 1,071 | 1,087 |
| ... inside the ranges, only the last 1/65536 steps | 325 | 329 | 329 |
| ... inside the ranges, another value | 79 | 79 | 80 |
| Not expressions (program tail / only offsets) / not measured | 180 / 137 / 26 | the same | the same |
| Programs (212): only lines with the same values | 43 | 53 | 50 |
| ... differ only beyond the ranges | 90 | 80 | 83 |
| ... differ at most in the last steps | 52 | 52 | 52 |
| ... have a line with another value inside the ranges | 27 | 27 | 27 |

The generator made 5,041 tests in one pass; merged by line, expression and
kind they are 4,903, each with its partner in 8.2's 4,919 (the 16 fewer were
not looked into). All 286 test programs compiled with all four
configurations and ran to their end marker.

The difference between the first two columns is Q12 of 2026-11-29 (a whole
value converted to a Quick wraps as in the originals): 132 tests and 107
lines of 39 files went from "beyond the range" to "same" (list: appendix B),
4 lines from "beyond the range" to "last steps" (FUN_VECTORS.BB2:110 in two
directories, INTUITOOLS.BB:1334 and 1340). No test moved the other way. The
89 tests of the 79 lines with another value inside the ranges have exactly
the values 8.2 reports: its table "Lines with another value inside the
ranges" (79 lines, with operands, both values and the effect per line) stands
for main and is not repeated here.

### 3.2 By mechanism

Lines, files and programs with at least one test that differs for the cause
(a line can have several causes; port with the C libraries, in brackets the
port with the CD's libraries where it differs):

| Class | Mechanism (section 2) | Lines | Files | Programs | Needs | Effect in the programs |
|---|---|---|---|---|---|---|
| beyond the range | M1, M3, M4, M16, M20 | 1,476 (1,456) | 160 (157) | 162 (159) | an operand at the end of its type (1,246 lines only in the edge sets) or an intermediate result beyond 32767 from operands up to 1000 (230 lines) | none while every Quick stays inside -32768..32767.99998 and every Word sum inside a Word; else the port has the exact or the clamped value, the originals a wrapped one (3.3) |
| last steps | M5 | 338 | 56 | 66 | mostly a negative value | one 1/65536 step lower: entries of sine tables, quotients, products (3.4) |
| a Quick is no longer cut before the operation | M6 | 37 | 14 | 14 | a Quick operand with a fraction | a whole result one higher or lower; none for whole values |
| a right shift in the operand's own width | M7 | 20 | 7 | 10 | a negative left operand | another value (STARTREK, BLITZMAN: a map coordinate; CCK; QUIKASM; DEFAULTDBUG; the GORNY 3D library) |
| a Quick keeps its fraction in a shift | M8 | 4 | 2 | 2 | a fraction in the shifted Quick | ISOBLASTER.BB:82, 83, 106: the thrust and movement follow a finer angle; INTUITOOLS.BB:266 none for the program's widths |
| a constant with a point beside a whole number | M9 | 7 | 4 | 4 | every value (EXPLORER), a negative result (QUIKASM:3079), the 5th digit (WBSNAKE, CHECKS) | EXPLORER1.4.BB:1540, 1565, 1581: a creature's protection is 80 % / 75 % of the sword strength, in the originals 0 (kept: Q13 of 2026-11-29) |
| floor Mod, exact with fractions | M10 | 4 (3) | 4 (3) | 4 (3) | a dividend with a fraction; a negative divisor | none for the values the programs use (BIO, DEFENDER, STARTREK; ZOMBIES.BB2:703 only with the C libraries: the library's part of #1197) |
| a Float beyond the Long range wraps | M11 | 3 | 2 | 2 | `2^n` with n >= 31 | none for the exponents the programs use (ZOMBIES:677, INTUITOOLS2:336, 611) |
| a negative Quick is rounded down | M12 | 2 | 2 | 2 | a negative value | ZOMBIES:953, BSPREAD:550: none for the counts and widths of the programs |
| #1209, #1208 | 2.2 | 3 | 1 | 1 | every value | DUAL.BB: the flags hold -4/-1 instead of -3.00002/-0.00002; they toggle and test as in the originals |

### 3.3 Beyond the range, by shape

The 1,476 lines (C libs) by the shape of the test that differs (a line can
be in several rows; "to 1000": the line also differs in a value set with
operands up to 1000, "edge": only with an operand at the end of its type):

| Shape | Tests | Lines | to 1000 | edge | Example (operands: port / originals) |
|---|---|---|---|---|---|
| R1 Quick destination, the port's result saturates (M1) | 1,081 | 954 | 203 | 751 | `DEFENDER.BB2`:543 `baid=1000-pat*70`: pat=1000.5: -32768 / -3499.00002; `STARTREK.BB2`:730 `sx*m1(z2)`: 319.5, 1000.5: 32767.99998 / -8020.24994 |
| R2 Quick destination, the result is inside the range, an intermediate left it (M1) | 184 | 173 | 5 | 168 | `DEFENDER.BB2`:853 `\ys=QLimit(\ys-\swarmer\ya,-3,3)` at the type's ends |
| R3 whole destination, argument or index with a Quick or Float operand (M1, M19) | 286 | 236 | 18 | 218 | `T-MAPPING.BB2`:273 `x=160+(xs ASL 7)/(425-zs)`: xs=300, zs=200: 330 (exact) / 39 |
| R4 Quick destination, whole operands (M3, M7) | 42 | 41 | 0 | 41 | `STARTREK.BB2`:194 `Int(\y LSR 3)+1`: \y=-32768: 4097 / -4095 |
| R5 a condition (M16) | 23 | 23 | 2 | 21 | `DUAL.BB`:135 `If dx**h\delx+dy**h\dely<0`: 319.5, 1000.5, 64.5, 100.0625: false / true |
| R6 `Print`, `Str$` (M4) | 14 | 13 | 2 | 11 | `SHAPEFORMAT.BB`:85 `XSize*2*YSize` at the ends: -2147450880 / -32768 |
| R7 Float destination, a whole operation (M3) | 23 | 23 | 0 | 23 | `GORNY3DLIB.BB2`:743 `height=y3-y1` with Longs at the ends: the Long difference wraps, the originals subtract as Floats |
| R8 whole destination, whole operands (M3, M11) | 51 | 46 | 0 | 46 | `ZOMBIES.BB2`:677 `score=score+((2^killg)*50)`, killg=20000 |

The 230 lines that differ with operands up to 1000 are the ones a program
can reach with ordinary values (a product of two numbers of a few hundred in
a Quick): appendix A lists them by file with an example. The classes are
those of 8.2's heuristics (`tag.py`): a few of these lines are precision
differences of a large intermediate rather than an overflow (CATHWHEEL.BB2:14
`Tan((n/360)*(2*Pi))` with n=1000.5: -5.39691 / -5.39551).

### 3.4 The last steps

338 lines of 56 files, the lines per file as in 8.2's table "Lines that
differ only in the last steps" (plus the 4 lines of 3.1). By the shape of
the 359 tests (C libs and CD libs alike):

| Shape | Tests | Lines | Cause |
|---|---|---|---|
| a Quick product | 177 | 168 | the 48.16 product is exact and cut down once; the originals' `quickmult` loses low bits earlier. Every one of these tests differs only at negative values or at operands to 1000 |
| a Float value converted to a Quick (`Sin`, `Cos`, `Tan`, `Pi`, a Float operand) | 107 | 106 | the port rounds the Float down, the originals cut it towards zero (I7). In 88 of the 107 tests (87 lines) every differing set outside the edge sets is exactly one step down at a negative value |
| a Quick quotient | 75 | 64 | the 48.16 quotient is cut down; the originals' `qdivide` ends one step higher or lower |

Effects found by 8.2 and still measured: `ART5.BB`:114 (one pixel in some
sets); in `LINE_TORUS1` to `6` the constant `ang1=(2*Pi)*(#sc1/#num)` is
0.12558 against 0.12566 (class C1's quotient cut to 16.16; -0.06 % on the
angle step).

### 3.5 The warnings on the command line

`blitz2-ab3 -s SOURCE -e RAM:x` (BB2 mode, the CD's libraries) over the
CD's 496 compiling sources with the build of main: 446 without a warning, 49
with warnings (return code 5), 1 not compiled in this set-up (DEFENDER.BB2:
"Can't Load Resident", a resident of its `.xtra`). **170 warnings**: `divfrac`
74, `shiftwrap` 42, `floattop` 41, `shiftfrac` 9, `divquick` 4; no
`quickwrap`, `longwrap` or `datafrac` in any CD source. Against 8.2 (181
warnings in 51 sources): 11 `shiftwrap` fewer (Q15 of 2026-11-29: none for a
whole left operand; STARTREK 12 -> 7, CHECKERSCAPE 2 -> 1, SNAKE_FRAC 1 -> 0,
BLITZMAN 2 -> 0, INTUITOOLS 2 -> 0); the other counts are the same. A warning
marks a place where an exception keeps the originals' reading (M21): no
value differs there. The editor shows none.

| Source | Warnings |
|---|---|
| `BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2` | shiftfrac 2, shiftwrap 7 |
| `BSS3/REDMAPEDITOR/EXAMPLES/EXAMPLE_MAP/EXAMPLE.BB` | divfrac 2 |
| `BUI4/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2` | divfrac 2 |
| `BUI5/FADING/AGA_FADE.BB2` | divfrac 2 |
| `BUI6/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2` | divfrac 2 |
| `BUI7/MARBLES/SOURCE/ABALL2.BB2` | floattop 6 |
| `BUI7/MARBLES/SOURCE/CATHWHEEL.BB2` | floattop 5 |
| `BUI7/MARBLES/SOURCE/RCANDLE.BB2` | floattop 5 |
| `BUI7/MARBLES/SOURCE/SCROLL.BB2` | divfrac 1 |
| `BUI7/MARBLES/SOURCE/TOWERGEN.BB2` | divfrac 1 |
| `BUI8/PGC/PGC/PGC.BB` | floattop 1 |
| `BUI8/PGC/PGC/SIN.BB` | floattop 1 |
| `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/LINE_TORUS6.BB2` | divfrac 1 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/CHECKERSCAPE.BB2` | shiftwrap 1 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/T-MAPPING.BB2` | divfrac 2 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO1.BB2` | floattop 4 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO2.BB2` | floattop 4 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO3.BB2` | floattop 4 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2` | floattop 4 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LAVALAMP.BB2` | shiftwrap 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS1.BB2` | divfrac 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS2.BB2` | divfrac 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS3.BB2` | divfrac 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS4.BB2` | divfrac 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS5.BB2` | divfrac 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT1_TO.BB2` | divfrac 2 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT2_TO.BB2` | divfrac 2 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT3_TO.BB2` | divfrac 2 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/TRIPLANES.BB2` | divfrac 24 |
| `BUM9B/BUM9EXAMPLES1/USERGAME/WBSNAKE/WBSNAKE.BB2` | divfrac 4 |
| `EXAMPLES/AMIGAMODE/PALETTE.BB2` | divfrac 6 |
| `EXAMPLES/ANDREWSDEMOS/3DLAND.BB2` | divfrac 1, shiftwrap 1 |
| `EXAMPLES/ANDREWSDEMOS/ART5.BB` | floattop 1 |
| `EXAMPLES/ANDREWSDEMOS/DUAL.BB` | floattop 1 |
| `EXAMPLES/ANDREWSDEMOS/PARJOY.BB` | shiftfrac 4 |
| `EXAMPLES/ANDREWSDEMOS/SCRATCH.BB` | shiftwrap 1 |
| `EXAMPLES/BLITZMODE/DBSCROLLING.BB2` | shiftwrap 7 |
| `EXAMPLES/BLITZMODE/SCROLLING.BB2` | shiftwrap 7 |
| `EXAMPLES/MARKSDEMOS/CCK/CCK.BB2` | divfrac 2, shiftwrap 10 |
| `EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2` | shiftfrac 3, shiftwrap 6 |
| `EXAMPLES/SIMONSDEMOS/DUNGEON.BB` | divfrac 2 |
| `EXAMPLES/SIMONSDEMOS/ISOBLASTER.BB` | divfrac 1 |
| `EXAMPLES/TEDSDEMOS/LAVALAMP.BB2` | shiftwrap 1 |
| `EXAMPLES/TOOLS/INTUITOOLS.BB` | divfrac 6 |
| `EXAMPLES/TOOLS/INTUITOOLS2.BB` | divfrac 2, divquick 4 |
| `EXAMPLES/TOOLS/SHAPEGRABBER.BB` | floattop 1 |
| `INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB` | divfrac 1 |
| `INTERNET/GORNY/3DLIB.BB2` | floattop 4 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/26.GADGETS/PROPGADGET.BB2` | divfrac 1 |

Per line: `~/.local/share/bb2-c-work/review1/warn/cd-warnings.tsv`.

### 3.6 Errors and traps

* **Compile errors:** no CD source that compiled with the port before the
  rework fails after it (8.2 at 22b8590a7: the same 219 errors, line and
  message; on main 495 of the 496 sources of 3.5 compile on the command
  line, and the 286 test programs made from the 212 changed programs compile
  in both library sets). Whether the originals compile the same 496 is
  `corpus_cd`'s comparison in the preset `originals`, not looked at here. The
  mechanisms that can refuse a source the originals compile (M15, #1044,
  #1185) have no place on the CD by their reports (inference from
  deviations.md and 8.2, not a new scan).
* **Runtime traps (M13):** not measured: no value set has a divisor 0. Among
  the changed lines 131 tests on 120 lines of 34 files divide (`/` or `Mod`)
  by something that is not a literal (a static count from the test texts, an
  upper bound: the originals trap for a Byte or Word divisor too, and a
  constant `#name` counts as not literal). Where such a divisor is a Long or
  a Quick and becomes 0, the originals go on with $7FFFFFFF or the dividend
  and the port stops in the division trap.

### 3.7 The libraries' part

74 tests on 71 lines of 34 files give another value with the port's C
libraries than with the CD's (the compiler being the same): 4 are invalid
string tests (`Chr$(...)` printed), 69 differ only in the edge sets, one
(ZOMBIES.BB2:703 `Int(Rnd(level+1)) MOD ammunition`) for a negative divisor
(the library's floor Mod, #1197). In the edge sets the usual case is the
Quick -32768 converted to a Float, which the CD's `quicktofloat` turns into
+32768 (#146; `Sin`, `Cos`, `ATan`, `Sgn` of -32768 then have the other
sign): the C library's value is the mathematically right one and differs
from the originals'. 17 lines move from "same" to a differing class through
it (16 to "beyond the range": GORNY3DLIB.BB2 and 3DLIB.BB2:1652-1670,
DUALPF.BB2:23, 25, DISP_ADJ.BB2:85, SQUIRT.BB2:42, CLOCK.BB:14, SCRATCH.BB:65,
INTUITOOLS2.BB:604, 638; ZOMBIES.BB2:703 to "floor Mod"). This comparison
covers only the 3,183 changed lines; library differences in other lines are
not part of it.

### 3.8 Aminet

Not measured again. 8.2 (at 22b8590a7): 39 of 261 sources compile, 3
executables differ, 9 changed lines with 16 tests: 6 lines the same, 3 only
beyond the range (`Example.bb`:27, the CD's EXAMPLE.BB; `debugger.bb2`:3
`w=WBWidth` and :10 `y=WBHeight-h`, a Long assigned to a Quick, "saturated").
Inference: the two `debugger.bb2` lines are whole values converted to a
Quick and wrap as in the originals since Q12, so they are "same" on main;
`Example.bb`:27 stays (its CD twin BSS3/.../EXAMPLE.BB:27 is still "beyond
the range" in this review's measurement). The 52 sources of the RWE
reference build give the same executables (8.2). Warnings (8.2): `Example.bb`
`divfrac` 2.

## 4. The lines with another value inside the ranges

The per-line table of the 79 lines with another value inside the ranges is `openspec/changes/type-system-rework/reports/8.2-cd-aminet-values.md`, "Lines with another value inside the ranges"; its values are confirmed for main (section 3.1). With the C libraries one line joins it: `BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2`:703 `objects(l)\typ=(Int(Rnd(level+1)) MOD ammunition)`, Rnd=64, ammunition=-40: -16 / 24 (the library's floor Mod, #1197; none in the program, `ammunition` is a count).

## 5. Q10: the 318 `^` cells left out of the expression matrix

Decision: "2026-11-29 type-system-rework: Q10, the 318 `^` cells", option
(b): measure them after the change and take them back; `^` need not agree
bit for bit.

### 5.1 What the cells are

`tests/corpus/tests-exprmatrix/left-out.txt` lists them with the reason
"named cell: no value to compare" (318 of its 385 lines; written by
`exprmatrix expect`, `tools/lib/exprmatrix/expect.c:1245`). They are cells of
`^` whose rework value the model marks `?c` (`tools/lib/exprmatrix/model.c:1820`,
flag `EM_F_POWCONV`, `exprmatrix.h:217`): the model does not compute SPPow, and
the conversion of the power to the destination is not the one of the rules
before the rework, so the value measured before the rework cannot be reused.

| Context | Cells | Which |
|---|---|---|
| `dw`, `pw` (Word destination, Word parameter) | 18 + 18 | set A: base `l`, `cl` (100000) with the 8 whole exponents; set B: `w ^ cf`, `cw ^ cf` |
| `dl`, `pl` (Long) | 36 + 36 | set A: base `l`, `cl` with all 9 exponents; set B: base `l`, `cl` with the 8 whole exponents, `w ^ cf`, `cw ^ cf` |
| `dq`, `pq` (Quick) | 40 + 40 | set B: base `b`, `q`, `f`, `cb`, `cf` (negative) with the 8 whole exponents (3) |
| `i1`, `i2` (first and later array index) | 65 + 65 | checked: set J 48 each (base `b`, `w`, `l`, `cb`, `cw`, `cl` with the 8 whole exponents), set I 1 each (`cl ^ cf`); unchecked: set J 16 each (base `b`, `cb`) |

### 5.2 Measurement

All `^` cells of the contexts `db`, `dw`, `dl`, `dq`, `df`, `pw`, `pl`, `pq`,
`pf`, `i1`, `i2` (1,814 cell measurements, the 318 among them) were run with
`corpusrun case` on both sides in four configurations: the port (build of
main bb19bc34a) with its C libraries, the port with the CD's libraries, 2.10
and 1.95 with the CD's libraries. The sources are the lines `exprmatrix
generate` writes for the cells, in the form of the committed matrix tests
(each cell a `!CheckEq` against a sentinel, the value read from the failure
line). Files (local, `~/.local/share/bb2-c-work/review1/q10/`): `tests/` (24
sources), `logs/`, `measured.tsv` (all 1,814), `measured-318-after.tsv` (the
318 in the format of the matrix's `measured.tsv`).

Measured facts:

1. **1.95 and 2.10 agree in every cell**, and their values are those of the
   committed `measured.tsv` (columns `c210`, `c195`) for all 318.
2. **The power itself agrees bit for bit.** Under a Float destination and a
   Float parameter (`df`, `pf`, 162 + 162 cells, no conversion after the
   power) the port with the C libraries gives the originals' FFP bits in 90 +
   90 cells; the other 72 + 72 differ in the sign bit only (a negative base
   with a whole odd exponent, #1189: `(-3)^3` $D80003C5 against $D8000345).
   No cell differs in the mantissa or the exponent. So no tolerance is needed
   for the value of `^` on these value sets; every difference below comes
   from the conversion after the power or from the sign of #1189.
3. **The port's value in each of the 188 non-index cells is exactly the
   rework's conversion of that Float power**: checked by computing, from the
   measured `df` cell of the same operands, the Long (cut towards zero, low 32
   bits; a Word its low 16) or the Quick (rounded down to 1/65536, saturated):
   376 of 376 values (both library sets) match.
4. The 318 cells, port with the C libraries against the originals:

| Group | Cells | Port (C libraries) | Originals | Cause | Port with the CD's libraries |
|---|---|---|---|---|---|
| a | 66 | runtime error "Array Subscript out of Range" (checked index) | the same | - (they agree bit for bit) | the same |
| b | 80 (`dq`, `pq`, set B) | negative, rounded down: `(-3)^3` $FFE4FFFF (-27.0000153), `(-1.5)^3` $FFFCA000 (-3.375), `(-2.5)^3` $FFF06000 (-15.625) | positive, cut towards zero: $001B0000 (27), $00035FFF (3.37498), $000F9FFF (15.62498) | the sign of #1189, and the conversion to a Quick rounds down (I7): the magnitudes are one 1/65536 step apart in all 80 (the Float power is 27.0000057, 3.3749998, 15.6249952; SPPow itself is inexact in both, `100000^2` is 9999988736) | the originals' bits in all 80 |
| c | 108 (`dl`, `pl` 72; `dw`, `pw` 36) | the Float beyond the Long range cut towards zero and wrapped: `100000^2` $540BB800 (Word: $B800), `100000^2.5` $461C0000, `(-1000)^3.5` $5CDCA800, `(-100000)^3` $10000000 | saturated: $7FFFFFFF (Word: -1) | I8 / planning Q7 (deviations.md row `floattolong2`); in the 32 cells of set B with base `l`, `cl` also the sign of #1189 | the wrapped value too ($F0000000 where the CD's SPPow drops the sign) |
| d | 32 (checked index, set J, base `b`, `cb`) | runtime error (the index is -27) | element 27 (the value 433) | the sign of #1189 | 433 |
| e | 32 (unchecked index, the same cells) | reads outside the array (index -27: $FF783C03 and 0 were read) | element 27 (433) | the sign of #1189 | 433 |

### 5.3 Tolerance

Proposal, per result type, for a comparison of the port's value with the
originals' value of a `^` cell (and for any future measurement of `^` whose
last bits may differ):

| Result | Tolerance | Needed by the measurement |
|---|---|---|
| Float (FFP bits; `df`, `pf`, `Print`) | relative 2^-22 (2 units of the 24-bit mantissa, about 2.4e-7), the sign compared exactly | 0 (bit-identical) |
| Quick (`dq`, `pq`) | absolute 2/65536 | 1/65536 (group b, after the sign) |
| Byte, Word, Long, index, inside the Long range | absolute 1 | 0 |
| a value beyond the range of its conversion | none: the rule decides (wrap or saturate) | - |

What the tolerance does and does not do (measured):

* It makes **66 cells agree** (group a; they agree exactly anyway).
* It does **not** make the other 252 agree, and no tolerance can: they differ
  by decided rules, not by SPPow's last bits. Group b is within the Quick
  tolerance in magnitude but has the opposite sign (#1189, 80 cells); group c
  is wrap against saturation (I8, 108 cells); groups d and e are another
  element or a runtime error through the sign (#1189, 64 cells).
* Against the port with the CD's libraries (the matrix's cell `port,cd`) 210
  cells agree bit for bit with the originals and the 108 of group c differ.

So the 252 cells cannot go back as agreement or baseline cells. They can go
back as what they are: cells of #1235 (groups b, c) and of #1189 (group d)
with the port's exact value as the check and the originals' value as the
declared deviation, as the other `compiler-expr-1235-*` cells. A tolerance
is then not needed either: the port's value is deterministic (fact 3).

The full list of the 252 cells with all four values:
`~/.local/share/bb2-c-work/review1/q10/measured.tsv`, the rows with `L` in
column 3 whose columns 4 and 6 differ.

### 5.4 What a tester must change to take them back

The matrix's tests are generated; no test file is edited by hand
(`exprmatrix_committed` fails on a hand edit). Two ways, both end with
`cmake --build --preset amiga --target expr-matrix-update` and a review of
`git diff`:

**Way 1, by rule (recommended): teach the model the conversion.**
The value of a `?c` cell is the rework's conversion (`tsr_convert`,
model.c) of the measured Float power, with the sign of #1189 for the C
libraries (as the model's `?-` cells take the negation of what the
original's SPPow gives, `classify.c:446`).

* `tools/lib/exprmatrix/model.c` (`em_model`, the branch at line 1813 for
  `EM_F_POW` under `EM_R_TSR`) and/or `expect.c` (`decided_model`, line 982):
  for a cell with `EM_F_POWCONV`, look up the measured Float power of the
  same operands and apply the conversion instead of writing `?c`. For the
  sets A and B the Float power is the measured `df-pow-L-R-SET` row of
  `measured.tsv` (present for every operand pair: `df` is a full context);
  for the index sets I and J there is no `df` row, see below.
* `tools/tests/test_exprmatrix_model.cpp`, `test_exprmatrix_expect.cpp`: the
  cases for it (`dl-pow-l-b-A` 1410054144, `dw-pow-l-b-A` -18432,
  `dq-pow-b-b-B` $FFE4FFFF with the C libraries and $001B0000 with the
  CD's).
* Index cells (130): the Float power of the sets I and J is in no row. Either
  add the powers of these sets to the description as `df` cells of the sets I
  and J (`tests/corpus/tests-exprmatrix/matrix.txt`: a block with `contexts
  df`, `binary ^`, `sets I J`; +162 cells, measured once), or use way 2 for
  them. The 32 unchecked cells of group e stay out by the matrix's own rule
  (an unchecked index cell only where every compiler reads an element;
  `expect.c:1062`): their reason in `left-out.txt` becomes "outside the
  array".

**Way 2, by measurement: record the port's values after the rework.**

* `tests/corpus/tests-exprmatrix/measured.tsv` (format: `tools/exprmatrix/README.md`,
  "The measured cell table": tab separated `key`, `source`, `c210`, `c195`,
  `portcd`, `clib`, `ab3`, `c210_on`, `c195_on`, `portcd_on`, `clib_on`). Its
  columns `portcd` and `clib` hold the port before the rework, which the
  generator still needs as the base of the named cells (`EM_RULES_PORTNOW`).
  The values after the rework therefore need their own place: four new
  columns (`tsr_cd`, `tsr_clib`, `tsr_cd_on`, `tsr_clib_on`; `EM_NCOLS` in
  `exprmatrix.h:251`, the column names in `classify.c:16`, the reader and
  `classify -m`), filled for the 286 keys of the 318 cells.
  `measured-318-after.tsv` holds these rows with the new values in the
  `portcd`/`clib` columns: 220 rows differ from the committed table (`clib`
  220, `portcd` 108, `clib_on` 32; `c210`, `c195`, `ab3` none).
* `expect.c` `decided_model` / the named-cell sort (line 1243): where the
  rework's value is `?c`, take it from the new columns instead of leaving the
  cell out.

**The result of either way** (what `expr-matrix-update` then writes):

* `tests/corpus/tests-exprmatrix/left-out.txt`: 318 lines fewer, 32 new
  ones ("outside the array") for group e, if they are listed at all.
* `tests/bug-orig/compiler/compiler-expr-1235-{dw,dl,dq,pw,pl,pq}-{a,b}-NN.test.bas`
  and `.test.toml`: +188 cells, each `!CheckEq` with the port's value and the
  key, the original's value in `[deviations."compiler=orig195"]`
  (`"check.cells.KEY" = "== fail"`, `"check.cells.KEY.actual" = "== VALUE"`),
  and for the 80 cells of group b and the 32 of group c with the sign also
  under `libs=cd` (the port with the CD's libraries gives another value than
  with the C libraries), as the existing `compiler=port,libs=cd` tables.
* `compiler-expr-1235-{i1,i2}-j-c-NN` (checked index): +64 cells that
  differ (group d: the port -1, the originals 433) and the 66 cells of group
  a, which agree and belong to `i1/i2-*-c-base-01` (baseline: `!CheckEq{vv,-1,KEY}`).
* `tests/corpus/tests-exprmatrix/named-cells.tsv`: the column `rework` of
  these cells gets the value instead of `?c`.
* `tests/ab3/model/exprmatrix/compiler-expr-1235-*`: the AB3 tests of the
  same cells (AmiBlitz3's value is the committed `ab3` column; not measured
  again here).
* `docs/blitz2/expression-type-tables.md` if it lists `?c` cells
  (regenerated with the model; not checked here).
* The prev comparison: the generated sources change, `blitz2` does not; the
  changed `_prev` entries are those of the regenerated tests (as task 6.1,
  `prev-intended/6.1.txt` stayed empty).

A tolerant check (`!CheckFltNear`, or a new tolerant form of the matrix's
checks) is **not** part of either way: it would be new infrastructure in
`tools/lib/exprmatrix` and the test library with nothing to absorb today.

## 6. Open questions for the user

Each with options; (R) marks the analyst's recommendation.

**F1. Q10: how the 318 `^` cells go back into the matrix** (section 5.4).
* (a) (R) By rule: the model converts the measured Float power (`df` rows of
  `measured.tsv`) by the rework's rules; the powers of the index sets I and J
  are added to the matrix as `df` cells (+162 cells, measured once). No
  second set of measured columns.
* (b) By measurement: four new columns in `measured.tsv` with the port's
  values after the rework for the 286 keys (`measured-318-after.tsv` holds
  them).
* (c) By rule for the 188 destination and parameter cells, and the 130 index
  cells stay out with the reason "the sign of #1189 decides between an
  element and the runtime error".

**F2. Q10: the 32 unchecked index cells** (`i1/i2-pow-b|cb-*-J`): the port
reads outside the array (index -27), the originals element 27.
* (a) (R) They stay out, with the reason "outside the array" (the matrix's
  rule for unchecked index cells).
* (b) They are taken as cells of the checked build only (they already are:
  group d).

**F3. Q10: a tolerant comparison.** The measurement needs none; the 252
differing cells differ by rules, not by last bits.
* (a) (R) No tolerant check; the cells are exact checks with declared
  deviations. The proposed tolerances (section 5.3) stay a note for a later
  measurement of `^` with other value sets.
* (b) Add a tolerant form of the matrix's checks now (new code in
  `tools/lib/exprmatrix` and tests), although nothing uses it today.

**F4. A Float converted to a Quick is rounded down (I7), to a whole number
cut towards zero (class B).** Measured consequences: `(-3)^3` assigned to a
Quick is -27.0000153 (the Float power is -27.0000057), and on the CD 106
lines (sine and cosine tables, `x*Pi/180`) are one 1/65536 step lower than
in the originals for negative values; in 88 of these 107 tests that step is
the only difference.
* (a) Keep I7 (decided 2026-11-27): one rule for every conversion to a Quick.
* (b) Cut a Float towards zero also when it becomes a Quick, as the
  originals and as class B does for whole destinations: by the measured
  values 87 CD lines would come back to the originals' values (an inference,
  not a measurement of such a compiler); the 48.16 results (products,
  quotients: 232 lines) keep "rounded down".
* (c) Round a Float to the nearest 1/65536 (neither the originals' nor
  today's values; `(-3)^3` would be -27).
  No recommendation: (a) is the decided state, (b) is the same kind of
  exception as class B; the question is whether the asymmetry is wanted.

**F5. The division trap on the CD (M13).** It is the only mechanism that
turns a running program into a stopped one, and it is not measured.
* (a) (R) A static list first: the changed lines with a `/` or `Mod` whose
  divisor is a Long or Quick variable (at most 120 lines of 34 files), each
  read for whether the divisor can be 0; no emulator needed.
* (b) Leave it: D1/D7 decided the rule, and a division by 0 was wrong in the
  originals too.

**F6. Aminet.** 8.2's 9 changed lines were not run again (section 3.8).
* (a) (R) Accept the inference (two lines back to "same" by Q12, one "beyond
  the range" as its CD twin).
* (b) Run the 16 tests again (needs the Aminet tree of 8.2 set up again).

**F7. Where this report's lists go.** The per-program table (appendix C),
the 230 lines reached with ordinary values (appendix A) and the warnings
table could serve the site's page on the type system.
* (a) Keep them in the change's `reports/` only.
* (b) Also a site page "example programs that behave differently" (D-002
  allows it; the wording would need the site's readability rules).

## 7. Data

Committed in `reports/review1/`: this report and, in `data/`,
`q10-measured.tsv`, `q10-measured-318-after.tsv` and `cd-warnings.tsv`
(the files of the same name below). The rest is local, under
`~/.local/share/bb2-c-work/review1/`, and disposable:

| Path | Content |
|---|---|
| `review1-differences.md` | this report |
| `q10/tests/`, `q10/logs/` | the 24 measurement sources of the `^` cells and the logs of both sides |
| `q10/measured.tsv` | 1,814 `^` cell measurements: key, mode (`c` checked, `u` unchecked), `L` for one of the 318, port with C libs, port with CD libs, 2.10, 1.95 |
| `q10/measured-318-after.tsv` | the 318 cells (286 keys) in the format of the matrix's `measured.tsv`, the port's columns with the values after the rework |
| `cd/g2/` | the regenerated value tests of the CD's changed lines (`tests.json`, `tree*`), the compile tables `c*-{post,postc,o195,o210}.tsv`, the outputs of the test executables (`out*/`; the executables are removed) |
| `cd/tag-cd.json`, `cd/tag-clib.json`, `cd/agg-*.json` | every test with its values for the three or four compilers and its cause tags; the line and program classes |
| `warn/cd/all.log`, `warn/cd-warnings.tsv` | the command-line warnings of the CD's 496 sources |
| `q12check/` | the Q12 value cases run again on main (all pass with the originals' values) |
| `tools/` | the throw-away scripts (Python, `python3 -I`; 8.2's scripts are used from `wt82/tools/`) |

Emulator use: `corpusrun case`, `corpusrun cd` and `amiga_run` only, at
most four emulators at a time; no process is left running.

## Appendix A: the lines "beyond the range" that differ with operands up to 1000

Port with the C libraries; 230 lines of 45 files. The example is the first
such line of the file with the first value set that differs (operands: port
/ originals; Quick values with five decimals).

| File | Lines | Example |
|---|---|---|
| `BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2` | 543, 1866 | 543 `baid=1000-pat*70`: baid=319.5 pat=1000.5: -32768.00000 / -3499.00002 |
| `BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2` | 730, 732, 757, 772, 780 | 730 `sx*m1(z2)`: sx=319.5 m1=1000.5: 32767.99998 / -8020.24994 |
| `BUI7/MARBLES/SOURCE/ABALL2.BB2` | 76-77 | 76 `yforce=-Sin((income)+(2*slope))*(s*total)`: yforce=50 income=300 slope=200 s=1000 total=64: -32768.00000 / 30720.55859 |
| `BUI7/MARBLES/SOURCE/CATHWHEEL.BB2` | 14, 19, 24, 171, 178-180, 187 | 14 `taz(n)=Tan ((n/360)*(2*Pi))`: taz=319.5 n=1000.5: -5.39691 / -5.39551 |
| `BUI7/MARBLES/SOURCE/CUBERENDER.BB2` | 104-105, 107-108, 110-111, 119-120 | 104 `tx=(\y*zin (10*obj(ob)\az))+(\x*coz (10*obj(ob)\az))`: tx=50 \y=300 zin=200 \x=1000 coz=64: 32767.99998 / -7072.00000 |
| `BUI7/MARBLES/SOURCE/RCANDLE.BB2` | 14, 19, 24, 152, 159-161, 168 | 14 `taz(n)=Tan ((n/360)*(2*Pi))`: taz=319.5 n=1000.5: -5.39691 / -5.39551 |
| `BUI8/SHED/SHAPE-ED/SHAPEFORMAT.BB` | 85, 93, 100-101 | 85 `XSize*2*YSize`: XSize=319.5 YSize=1000.5: 639319.5 / -16040.4999 |
| `BUI9/SHED/SHAPE-ED/SHAPEFORMAT.BB` | 85, 93, 100-101 | 85 `XSize*2*YSize`: XSize=319.5 YSize=1000.5: 639319.5 / -16040.4999 |
| `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/LINE_TORUS6.BB2` | 262-270 | 262 `zsxs=zs*xs`: zsxs=50 zs=300 xs=200: 32767.99998 / -5536.00000 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/CHECKERSCAPE.BB2` | 70 | 70 `o.q=si(y+w+80+i)*i`: o=50 si=300 i=200: 32767.99998 / -5536.00000 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_MATRIX.BB2` | 103-104, 108-109, 113-114, 118-119 | 103 `*Result\Column[c]\x=*M1\Column[0]\x**M2\Column[c]\x+*M1\Colu`: *Result\Column[0]\x=50 *M1\Column[0]\x=300 *M2\Column[0]\x=200 *M2\Column[0]\y=1000 *M2\Column[0]\z=64: 32767.99998 / -14015.99994 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_VECTORS.BB2` | 152 | 152 `rhs.q=vector_magnitude{*N}*vector_magnitude{*L}`: rhs=50 vector_magnitude=300: 32767.99998 / 24464.00002 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/T-MAPPING.BB2` | 262-263, 265-266, 268-269, 273-274 | 262 `xs=x*co(anglex) - y*si(anglex)`: xs=319 x=50 co=300 y=200 si=1000: -32768.00000 / 11607.99995 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2` | 1026, 1031, 1036 | 1026 `temp_red(i-fr)=(fc*(lr-i)+lc*i)/lr`: temp_red=50 fc=300 lr=200 i=1000 lc=64: -880 / 103 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4AGA.BB2` | 93 | 93 `e.q=vector_angle{&Normal,&VTemp1}*128+127`: e=50 vector_angle=300: 32767.99998 / -27009.00000 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6AGA.BB2` | 93 | 93 `e.q=vector_angle{&Normal,&VTemp1}*128+127`: e=50 vector_angle=300: 32767.99998 / -27009.00000 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE7AGA.BB2` | 109 | 109 `e.q=vector_angle{&Normal,&VTemp1}*128+127`: e=50 vector_angle=300: 32767.99998 / -27009.00000 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_MATRIX.BB2` | 103-104, 108-109, 113-114, 118-119 | 103 `*Result\Column[c]\x=*M1\Column[0]\x**M2\Column[c]\x+*M1\Colu`: *Result\Column[0]\x=50 *M1\Column[0]\x=300 *M2\Column[0]\x=200 *M2\Column[0]\y=1000 *M2\Column[0]\z=64: 32767.99998 / -14015.99994 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_VECTORS.BB2` | 152 | 152 `rhs.q=vector_magnitude{*N}*vector_magnitude{*L}`: rhs=50 vector_magnitude=300: 32767.99998 / 24464.00002 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LAVALAMP.BB2` | 86-88, 92 | 86 `xp1=xx1*xx1`: xp1=50 xx1=300: 32767.99998 / 24464.00002 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS1.BB2` | 100-113, 123-125, 128-129, 134-136, 139-140 | 100 `zsxs = zs*xs`: zsxs=50 zs=300 xs=200: 32767.99998 / -5536.00000 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS2.BB2` | 101-109, 117-118, 121-122, 127-128 | 101 `zsxs = zs*xs`: zsxs=50 zs=300 xs=200: 32767.99998 / -5536.00000 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS3.BB2` | 68-76, 136-137 | 68 `zsxs=zs*xs`: zsxs=50 zs=300 xs=200: 32767.99998 / -5536.00000 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS4.BB2` | 70-78, 82-83 | 70 `zsxs=zs*xs`: zsxs=50 zs=300 xs=200: 32767.99998 / -5536.00000 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS5.BB2` | 65-73, 77-78 | 65 `zsxs=zs*xs`: zsxs=50 zs=300 xs=200: 32767.99998 / -5536.00000 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SNAKE_FRAC.BB2` | 174-175, 177 | 174 `newx=\a*x + \b*y + \e`: newx=50 \a=300 x=200 \b=1000 y=64 \e=255: 32767.99998 / -6817.00000 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/BEZIER1.BB2` | 40-42, 62-64 | 40 `XS1=X1-((X1-XC)*STE)/S`: XS1=50 X1=300 XC=200 STE=1000 S=64: -1262.50000 / 785.49998 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/SPHERE.BB2` | 67, 71-72, 125, 129, 244, 250 | 67 `*v\x=r**v\x,r**v\y,r**v\z`: *v\x=319.5 r=1000.5 *v\y=64.5 *v\z=100.0625: 32767.99998 / -8020.24994 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/SQUIRT.BB2` | 59-60 | 59 `\dx=\x*\s`: \dx=50 \x=300 \s=200: 32767.99998 / -5536.00000 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/TOONA12.BB2` | 213, 237 | 213 `y+(slen/2)`: y=300.25 slen=319.5: 460 / 459 |
| `BUM9B/BUM9EXAMPLES1/USERGAME/WBSNAKE/WBSNAKE.BB2` | 30 | 30 `w*xf-(xf<1)`: g=319.5 w=17 xf=64.5: 1096.50000 / 1096.00000 |
| `EXAMPLES/AMIGAMODE/TEXTVIEW.BB2` | 103 | 103 `cl=Int(VPropPot(0,3)*(l-vl+1)+1)`: cl=50 VPropPot=300 l=200 vl=1000: 22445.00000 / 22444.00000 |
| `EXAMPLES/AMIGAMODE/WRITE3D.BB2` | 34-35 | 34 `dx=(xx+(s*af))`: dx=50 xx=300 s=200 af=1000: 32767.99998 / 3692.00005 |
| `EXAMPLES/ANDREWSDEMOS/3DLAND.BB2` | 13, 96, 98, 128-129 | 13 `rr=cnt*c`: rr=50 cnt=300 c=200: 32767.99998 / -5536.00000 |
| `EXAMPLES/ANDREWSDEMOS/ART5.BB` | 101, 105 | 101 `dist=dx*dx+dy*dy`: dist=50 dx=300 dy=200: 32767.99998 / -1071.99998 |
| `EXAMPLES/ANDREWSDEMOS/DUAL.BB` | 58, 60, 97, 116, 118-119, 135, 154, 178-181 | 58 `x=Rnd*100-50+160`: x=319.5 Rnd=1000.5: 32767.99998 / -30911.99998 |
| `EXAMPLES/ANDREWSDEMOS/SCRATCH.BB` | 50-52, 63, 92-95, 98 | 50 `xp1=(x-pos1)*(x-pos1)`: xp1=319 x=50 pos1=300: 32767.99998 / -3036.00000 |
| `EXAMPLES/BLITZMODE/DISPLAY_TEST.BB` | 101 | 101 `cols=2^bp`: cols=50 bp=300: 32767.99998 / -0.00002 |
| `EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2` | 42, 465-466, 519 | 42 `c+(Asc(Right$(i$,k))-64)*m`: c=300.25 k=319.5 m=1000.5: -32768.00000 / 803.75000 |
| `EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2` | 3319 | 3319 `y+Int(vl(w)LSR 1)LSL 3`: y=25 vl=-3: 32767.99998 / 9.00000 |
| `EXAMPLES/SIMONSDEMOS/EDIT.BB` | 7, 26-27 | 7 `size=width*height`: size=50 width=300 height=200: 32767.99998 / -5536.00000 |
| `EXAMPLES/SIMONSDEMOS/ISORENDER.BB` | 48-49 | 48 `\x=tx*rsin+ty*rcos`: \x=50 tx=300 rsin=200 ty=1000 rcos=64: 32767.99998 / -7072.00000 |
| `EXAMPLES/TEDSDEMOS/LAVALAMP.BB2` | 83-85, 89 | 83 `xp1=(x-pos1)*(x-pos1)`: xp1=319 x=50 pos1=300: 32767.99998 / -3036.00000 |
| `EXAMPLES/TOOLS/SHAPEGRABBER.BB` | 122 | 122 `tx=tx*gx+xo`: tx=319.5 gx=1000.5 xo=64.5: 32767.99998 / -7955.74994 |
| `INTERNET/GORNY/3DLIB.BB2` | 1026, 1031, 1036 | 1026 `temp_red(i-fr)=(fc*(lr-i)+lc*i)/lr`: temp_red=50 fc=300 lr=200 i=1000 lc=64: -880 / 103 |

## Appendix B: the lines that are back at the originals' values since 8.2 (Q12 of 2026-11-29)

107 lines of 39 files, "beyond the range" in 8.2, the same values in all 24
sets on main (port with the CD's libraries):

- `BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2`: 459
- `BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2`: 584, 602, 604, 623-624, 705, 717, 735, 749, 754, 820, 864
- `BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2`: 703
- `BUI4/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2`: 53
- `BUI5/FLAG/FLAG.BB2`: 50
- `BUI5/FLAG/FLAG_WITH_TEXT.BB2`: 54, 87
- `BUI5/MAKEFILE/INCLUDES/BOLT/GETLINK_ADDR.BB`: 18
- `BUI5/MAKEFILE/INCLUDES/BOLT/GETLINK_NAME.BB`: 5
- `BUI6/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2`: 53
- `BUI8/SHED/SHAPE-ED/SHAPEFORMAT.BB`: 56
- `BUI9/SHED/SHAPE-ED/SHAPEFORMAT.BB`: 56
- `BUM10B/BUM10EXAMPLES1/USERCODE1/DIR.BB2`: 8, 15, 20, 24
- `BUM10B/BUM10EXAMPLES1/USERCODE1/P61_PLAYER.BB2`: 67-68
- `BUM10B/BUM10EXAMPLES1/USERCODE1/VOICECONTROL.BB2`: 101, 109, 112-113
- `BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2`: 450, 503, 507, 511, 516, 518, 961
- `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE9.BB2`: 144
- `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS5.BB2`: 55-56
- `BUM9B/BUM9EXAMPLES1/USERCODE/GT_LIST+GADGET.BB2`: 87
- `BUM9B/BUM9EXAMPLES1/USERCODE/SPHERE.BB2`: 270, 283
- `BUM9B/BUM9EXAMPLES1/USERCODE/SQUIRT.BB2`: 38
- `BUM9B/BUM9EXAMPLES1/USERCODE/TOONA12.BB2`: 154, 161, 167
- `BUM9B/BUM9EXAMPLES1/USERGAME/BLITZMAN/BLITZMAN.BB2`: 375, 389, 690, 798, 895, 990, 992
- `EXAMPLES/AMIGAMODE/AMIGAABALLS.BB2`: 50
- `EXAMPLES/AMIGAMODE/GREP.BB`: 109
- `EXAMPLES/AMIGAMODE/PALETTE.BB2`: 28
- `EXAMPLES/AMIGAMODE/TERMINAL.BB`: 10
- `EXAMPLES/BLITZMODE/BLITZBALLS.BB2`: 55
- `EXAMPLES/BLITZMODE/DBSCROLLING.BB2`: 85, 92
- `EXAMPLES/BLITZMODE/SCROLLING.BB2`: 89, 96
- `EXAMPLES/MARKSDEMOS/CCK/CCK.BB2`: 697, 703
- `EXAMPLES/SIMONSDEMOS/EDIT.BB`: 30
- `EXAMPLES/TOOLS/INTUITOOLS.BB`: 262, 264, 1116, 1119-1120, 1122, 1128, 1318, 1335, 1341
- `EXAMPLES/TOOLS/INTUITOOLS2.BB`: 137, 140, 260, 266, 282-285
- `EXAMPLES/TOOLS/SHAPEGRABBER.BB`: 97, 156, 170, 218, 264, 294, 425, 441, 449
- `EXAMPLES/TOOLS/SHAPESMAKER.BB`: 90
- `INTERNET/DUNGEN/DUNGEONEX.SRC/EXPL.EDITOR1.1.BB`: 130
- `INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB`: 191
- `INTERNET/GORNY/3DLIB.BB2`: 450, 503, 507, 511, 516, 518, 961
- `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/COPLOC.BB2`: 7

## Appendix C: every program whose code the rework changed

Port with the C libraries. Columns: lines with the same values in all sets;
lines that differ only beyond the ranges, with an operand at the end of its
type ("edge") or already with operands up to 1000 ("to 1000"); lines that
differ only in the last steps; lines with another value inside the ranges
(the mechanisms of section 2 in brackets); lines that are no expression or
were not measured (program tail, offsets only, not testable). A line of an
include counts for every program that includes it.

| Program | same | beyond: edge | beyond: to 1000 | last steps | other | not measured |
|---|---|---|---|---|---|---|
| `BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2` | 88 | 163 | 2 | 7 | 10 (M10, M6) | 1 |
| `BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2` | 66 | 42 | 0 | 5 | 3 (M10, M11, M12) | 1 |
| `BLITZ2_PDDISK_3/CAFFEINEFREE/CAFFEINEFREE.BB` | 82 | 4 | 0 | 0 | 0  | 1 |
| `BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2` | 96 | 69 | 0 | 7 | 3 (M10, M7) | 6 |
| `BLITZ2_PDDISK_3/TURBOHOCKEY/TURBOHOCKEY.BB2` | 4 | 48 | 0 | 3 | 0  | 1 |
| `BSS3/REDMAPEDITOR/EXAMPLES/EXAMPLE_MAP/EXAMPLE.BB` | 5 | 1 | 0 | 0 | 0  | 1 |
| `BUI4/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2` | 9 | 3 | 0 | 0 | 0  | 1 |
| `BUI5/FADING/AGA_FADE.BB2` | 0 | 0 | 0 | 2 | 0  | 1 |
| `BUI5/FLAG/FLAG.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUI5/FLAG/FLAG_WITH_TEXT.BB2` | 7 | 0 | 0 | 0 | 0  | 0 |
| `BUI5/MAKEFILE/INCLUDES/BOLT/GETLINK_ADDR.BB` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUI5/MAKEFILE/INCLUDES/BOLT/GETLINK_NAME.BB` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUI5/MAKEFILE/INCLUDES/STRING/EQUALS.BB` | 1 | 1 | 0 | 0 | 0  | 1 |
| `BUI5/MAKEFILE/INCLUDES/STRING/REMOVE.BB` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUI5/MAKEFILE/INCLUDES/STRING/SEMISORT.BB` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUI5/MAKEFILE/INCLUDES/STRING/SPACESORT.BB` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUI5/MAKEFILE/INCLUDES/STRING/TABSORT.BB` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUI6/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2` | 9 | 3 | 0 | 0 | 0  | 1 |
| `BUI6/PACKHAMEXPLAINSSOURCE/AREXXEXAMPLE.BB2` | 0 | 1 | 0 | 0 | 0  | 4 |
| `BUI7/DAVE_W/SCROLL_TEXT/SCROLL_TEXT.BB2` | 5 | 0 | 0 | 0 | 0  | 1 |
| `BUI7/KEVEXPLAINS/REQUESTERS.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `BUI7/MARBLES/SOURCE/ABALL2.BB2` | 9 | 8 | 0 | 17 | 3 (M6) | 1 |
| `BUI7/MARBLES/SOURCE/CATHWHEEL.BB2` | 10 | 8 | 2 | 13 | 1 (M6) | 1 |
| `BUI7/MARBLES/SOURCE/CHECKS.BB2` | 2 | 7 | 0 | 1 | 1 (M9) | 1 |
| `BUI7/MARBLES/SOURCE/CUBERENDER.BB2` | 2 | 4 | 0 | 5 | 6 (M6) | 1 |
| `BUI7/MARBLES/SOURCE/RCANDLE.BB2` | 8 | 8 | 2 | 10 | 1 (M6) | 1 |
| `BUI7/MARBLES/SOURCE/SCROLL.BB2` | 7 | 23 | 0 | 1 | 0  | 2 |
| `BUI7/MARBLES/SOURCE/TOWERGEN.BB2` | 10 | 4 | 0 | 1 | 0  | 1 |
| `BUI8/PGC/LINK/LINK.BB2` | 2 | 15 | 0 | 0 | 0  | 0 |
| `BUI8/PGC/LOADMAP/LOADMAP.BB2` | 6 | 0 | 0 | 0 | 0  | 0 |
| `BUI8/PGC/PGC/PGC.BB` | 12 | 0 | 0 | 0 | 0  | 1 |
| `BUI8/PGC/PGC/SIN.BB` | 1 | 0 | 0 | 0 | 0  | 1 |
| `BUI8/SHED/SHAPE-ED/SHAPEFORMAT.BB` | 4 | 9 | 1 | 3 | 0  | 1 |
| `BUI9/PROJECTBUI/MAPMAKER.BB` | 5 | 5 | 0 | 0 | 0  | 1 |
| `BUI9/SHED/SHAPE-ED/SHAPEFORMAT.BB` | 4 | 9 | 1 | 3 | 0  | 1 |
| `BUM10A/BLITZLIBS/VIEWLIBS.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/CHECKBOARD.BB2` | 1 | 5 | 0 | 0 | 0  | 1 |
| `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/DISPCONTROL.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/LINE_TORUS6.BB2` | 8 | 3 | 0 | 14 | 0  | 1 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/CHECKERSCAPE.BB2` | 4 | 3 | 1 | 4 | 0  | 1 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_MATRIX.BB2` | 6 | 2 | 1 | 18 | 0  | 1 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_VECTORS.BB2` | 0 | 2 | 1 | 3 | 0  | 1 |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/T-MAPPING.BB2` | 8 | 2 | 4 | 11 | 0  | 1 |
| `BUM10B/BUM10EXAMPLES1/USERCODE1/ALIENWINDOW.BB2` | 8 | 4 | 0 | 0 | 0  | 1 |
| `BUM10B/BUM10EXAMPLES1/USERCODE1/DIR.BB2` | 4 | 1 | 0 | 0 | 0  | 1 |
| `BUM10B/BUM10EXAMPLES1/USERCODE1/DYNAMICMEM.BB2` | 2 | 0 | 0 | 0 | 0  | 1 |
| `BUM10B/BUM10EXAMPLES1/USERCODE1/KEYMON.BB2` | 1 | 1 | 0 | 0 | 0  | 0 |
| `BUM10B/BUM10EXAMPLES1/USERCODE1/P61_PLAYER.BB2` | 2 | 0 | 0 | 0 | 0  | 0 |
| `BUM10B/BUM10EXAMPLES1/USERCODE1/VOICECONTROL.BB2` | 14 | 0 | 0 | 0 | 0  | 8 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO1.BB2` | 46 | 39 | 3 | 0 | 3 (M6, M7) | 3 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO2.BB2` | 48 | 39 | 3 | 0 | 3 (M6, M7) | 3 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO3.BB2` | 47 | 40 | 3 | 0 | 3 (M6, M7) | 3 |
| `BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2` | 46 | 37 | 3 | 0 | 2 (M7) | 3 |
| `BUM9B/BLITZLIBS/VIEWLIBS.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE1.BB2` | 6 | 2 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE2.BB2` | 7 | 4 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE3.BB2` | 7 | 4 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4.BB2` | 8 | 5 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4AGA.BB2` | 7 | 2 | 2 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE5.BB2` | 10 | 3 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6.BB2` | 8 | 3 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6AGA.BB2` | 8 | 2 | 2 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE7AGA.BB2` | 14 | 2 | 2 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE9.BB2` | 15 | 3 | 1 | 20 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_MATRIX.BB2` | 6 | 2 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_OBJECTS.BB2` | 10 | 3 | 1 | 18 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_VECTORS.BB2` | 0 | 2 | 1 | 3 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/AGACHUNKYMESS.BB2` | 3 | 1 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/AGADUAL_PF.BB2` | 6 | 7 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/BENDY.BB2` | 0 | 1 | 0 | 1 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/DISP_ADJ.BB2` | 4 | 1 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LAVALAMP.BB2` | 6 | 5 | 3 | 3 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS1.BB2` | 7 | 2 | 0 | 30 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS2.BB2` | 5 | 2 | 0 | 21 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS3.BB2` | 5 | 4 | 2 | 15 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS4.BB2` | 5 | 1 | 2 | 14 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS5.BB2` | 7 | 1 | 2 | 13 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/PSCYHO_C.BB2` | 9 | 6 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SNAKE_FRAC.BB2` | 9 | 2 | 1 | 2 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT1_TO.BB2` | 10 | 1 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT2_TO.BB2` | 9 | 1 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT3_TO.BB2` | 9 | 1 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/TRIPLANES.BB2` | 15 | 16 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/BEZIER1.BB2` | 2 | 2 | 0 | 6 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/DISK_HEM.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/DYNALIST.BB2` | 0 | 1 | 0 | 0 | 0  | 0 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/GT_DEMO.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/GT_LIST+GADGET.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/SET_PERIOD.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/SPHERE.BB2` | 10 | 9 | 5 | 6 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/SQUIRT.BB2` | 6 | 3 | 1 | 1 | 0  | 1 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/TOONA12.BB2` | 5 | 1 | 1 | 0 | 1 (M6) | 0 |
| `BUM9B/BUM9EXAMPLES1/USERGAME/BLITZMAN/BLITZMAN.BB2` | 30 | 6 | 0 | 0 | 4 (M7) | 2 |
| `BUM9B/BUM9EXAMPLES1/USERGAME/BLITZMAN/BMMAKEPATHS.BB2` | 0 | 1 | 0 | 0 | 0  | 0 |
| `BUM9B/BUM9EXAMPLES1/USERGAME/WBSNAKE/WBSNAKE.BB2` | 10 | 5 | 0 | 0 | 3 (M6, M9) | 1 |
| `EXAMPLES/AMIGAMODE/AMIGAABALLS.BB2` | 2 | 0 | 0 | 0 | 0  | 1 |
| `EXAMPLES/AMIGAMODE/BIO.BB2` | 0 | 3 | 0 | 1 | 1 (M10) | 1 |
| `EXAMPLES/AMIGAMODE/CLOCK.BB` | 1 | 1 | 0 | 0 | 0  | 1 |
| `EXAMPLES/AMIGAMODE/CONVERTER.BB2` | 4 | 3 | 0 | 0 | 0  | 1 |
| `EXAMPLES/AMIGAMODE/CONVERTH.BB2` | 2 | 5 | 0 | 0 | 0  | 2 |
| `EXAMPLES/AMIGAMODE/GREP.BB` | 3 | 0 | 0 | 0 | 0  | 1 |
| `EXAMPLES/AMIGAMODE/PALETTE.BB2` | 5 | 5 | 0 | 3 | 0  | 1 |
| `EXAMPLES/AMIGAMODE/STICKERS.BB` | 0 | 1 | 0 | 0 | 0  | 1 |
| `EXAMPLES/AMIGAMODE/TERMINAL.BB` | 3 | 5 | 0 | 0 | 0  | 1 |
| `EXAMPLES/AMIGAMODE/TEXTVIEW.BB2` | 11 | 9 | 1 | 2 | 0  | 3 |
| `EXAMPLES/AMIGAMODE/WRITE3D.BB2` | 3 | 3 | 0 | 2 | 0  | 1 |
| `EXAMPLES/ANDREWSDEMOS/3DLAND.BB2` | 7 | 8 | 1 | 12 | 0  | 1 |
| `EXAMPLES/ANDREWSDEMOS/ART5.BB` | 6 | 7 | 1 | 11 | 0  | 1 |
| `EXAMPLES/ANDREWSDEMOS/BELLCURVE.BB` | 1 | 1 | 0 | 0 | 0  | 1 |
| `EXAMPLES/ANDREWSDEMOS/DUAL.BB` | 1 | 14 | 2 | 8 | 3 (#1208, #1209) | 1 |
| `EXAMPLES/ANDREWSDEMOS/PARJOY.BB` | 4 | 1 | 0 | 0 | 0  | 1 |
| `EXAMPLES/ANDREWSDEMOS/SCRATCH.BB` | 4 | 3 | 5 | 5 | 0  | 1 |
| `EXAMPLES/BLITZMODE/BBLITS.BB2` | 3 | 3 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/BLITS.BB2` | 2 | 3 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/BLITZBALLS.BB2` | 2 | 1 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/DBSCROLLING.BB2` | 6 | 8 | 0 | 0 | 0  | 0 |
| `EXAMPLES/BLITZMODE/DISPLAY1.BB` | 2 | 0 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/DISPLAY2.BB` | 0 | 1 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/DISPLAY_TEST.BB` | 2 | 1 | 1 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/DOUBLEBUFFER.BB2` | 2 | 4 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/DUALPF.BB2` | 3 | 2 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/DUALPLAYFIELD.BB2` | 2 | 1 | 0 | 0 | 0  | 0 |
| `EXAMPLES/BLITZMODE/QBLITS.BB2` | 2 | 3 | 0 | 0 | 0  | 1 |
| `EXAMPLES/BLITZMODE/SCROLLER.BB2` | 5 | 0 | 0 | 0 | 0  | 0 |
| `EXAMPLES/BLITZMODE/SCROLLING.BB2` | 8 | 8 | 0 | 0 | 0  | 0 |
| `EXAMPLES/BLITZMODE/SMOOTHSCROLLING.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2` | 31 | 26 | 1 | 4 | 9 (M12, M6) | 2 |
| `EXAMPLES/MARKSDEMOS/CCK/CCK.BB2` | 45 | 29 | 0 | 0 | 4 (M7) | 2 |
| `EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2` | 49 | 23 | 1 | 0 | 7 (M6, M7, M9) | 2 |
| `EXAMPLES/SIMONSDEMOS/DUNGEON.BB` | 0 | 3 | 0 | 0 | 0  | 1 |
| `EXAMPLES/SIMONSDEMOS/EDIT.BB` | 3 | 11 | 2 | 3 | 0  | 1 |
| `EXAMPLES/SIMONSDEMOS/ISOBLASTER.BB` | 15 | 7 | 0 | 1 | 3 (M8) | 3 |
| `EXAMPLES/SIMONSDEMOS/ISORENDER.BB` | 5 | 8 | 0 | 4 | 1 (M6) | 1 |
| `EXAMPLES/TEDSDEMOS/BENDY.BB2` | 0 | 2 | 0 | 1 | 0  | 1 |
| `EXAMPLES/TEDSDEMOS/LAVALAMP.BB2` | 3 | 8 | 4 | 0 | 0  | 1 |
| `EXAMPLES/TEDSDEMOS/PSCYHOC.BB2` | 1 | 5 | 0 | 0 | 0  | 1 |
| `EXAMPLES/TEDSDEMOS/TRIPLANES.BB2` | 13 | 19 | 0 | 0 | 0  | 1 |
| `EXAMPLES/TOOLS/INTUITOOLS.BB` | 57 | 37 | 0 | 6 | 1 (M8) | 2 |
| `EXAMPLES/TOOLS/INTUITOOLS2.BB` | 35 | 13 | 0 | 0 | 4 (M11, M6) | 3 |
| `EXAMPLES/TOOLS/SHAPEGRABBER.BB` | 24 | 26 | 0 | 1 | 0  | 1 |
| `EXAMPLES/TOOLS/SHAPESMAKER.BB` | 9 | 12 | 0 | 0 | 0  | 1 |
| `EXTRAS/LIBSDEV/ACIDLIBSRC/DEFAULTDBUG.BB2` | 0 | 0 | 0 | 0 | 1 (M7) | 1 |
| `EXTRAS/LIBSDEV/TOOLSSRC/FDCONVERT.BB2` | 6 | 0 | 0 | 0 | 0  | 3 |
| `EXTRAS/LIBSDEV/TOOLSSRC/VIEWLIBS.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/DUNGEN/DUNGEONEX.SRC/EXPL.EDITOR1.1.BB` | 13 | 7 | 0 | 0 | 0  | 1 |
| `INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB` | 83 | 7 | 0 | 0 | 3 (M9) | 97 |
| `INTERNET/GMODPLAY/GMODPLAY/GMOD.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/GORNY/3DLIB.BB2` | 46 | 37 | 3 | 0 | 2 (M7) | 3 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/END.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/ENDSETINT.BB2` | 0 | 1 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/IFELSEENDIF.BB2` | 0 | 0 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/POP.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/REPEATUNTIL.BB2` | 1 | 0 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/SELECTCASE.BB2` | 0 | 0 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/STOP.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/VBSETINT.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/WHILEWEND.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/ADDFIRST.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/ARRAY.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/FIRSTITEM.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/KILLITEM.BB2` | 1 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/LASTITEM.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/LET.BB2` | 0 | 3 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/NEXTITEM.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/PREVITEM.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/PUSHITEM.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/RESETLIST.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/03.PROCEDURES/FUNCTIONRETURN.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/03.PROCEDURES/SHARED.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/03.PROCEDURES/STATEMENTRETURN.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/04.INPUT_OUTPUT/EDIT.BB2` | 0 | 0 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/COS.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/SIN.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/SQR.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/TAN.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/BIN$.BB2` | 0 | 0 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/CHR$.BB2` | 0 | 0 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/HEX$.BB2` | 0 | 0 | 0 | 1 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/STRIPLEAD$.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/STRIPTRAIL$.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/07.FILE_ACCESS/EOF.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/07.FILE_ACCESS/FIELDPUTGET.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/12.OBJECT_HANDLING/FREE.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/14.SHAPES/GETASHAPE.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/14.SHAPES/ROTATE.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/14.SHAPES/SCALE.BB2` | 1 | 2 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/BOX.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/CIRCLE.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/CIRCLEF.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/LINE.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/17.PAL_FADES_CYCLING/FADEIN.BB2` | 2 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/18.SOUND/INITSOUND.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/COLSPLIT.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/COPLOC.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/CUSTOMCOP.BB2` | 1 | 2 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/20.SPRITES/GETASPRITE.BB2` | 0 | 3 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/20.SPRITES/INFRONT.BB2` | 0 | 3 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/20.SPRITES/INFRONTF_INFRONTB.BB2` | 0 | 3 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/BLITMODE.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/QUEUE.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/SBLIT.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/STENCIL.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/UNQUEUE.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/22.COLLISIONS/SETCOLL.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/23.BLITZ_IO/LOCATEXY.BB2` | 1 | 0 | 0 | 0 | 0  | 0 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/23.BLITZ_IO/MOUSEXY.BB2` | 1 | 0 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/EDITFROM.BB2` | 0 | 4 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/26.GADGETS/PROPGADGET.BB2` | 0 | 2 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/26.GADGETS/SHAPEGADGET.BB2` | 0 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/28.BREXX/MOUSEBUTTON.BB2` | 1 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/28.BREXX/PLAYBACK.BB2` | 1 | 1 | 0 | 0 | 0  | 1 |
| `INTERNET/MUSIC.PREF.SRC/MUSIC.PREFS.BB` | 3 | 0 | 0 | 0 | 0  | 33 |
