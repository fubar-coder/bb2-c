# Review 2 of type-system-rework: the speed of the operators, original against port

Asked by the user on 2026-11-29 (rounds/tree/decisions.md, "2026-11-29
type-system-rework: two reviews after the change", point 2): "Messung der
Geschwindigkeit der Operatoren von Original vs Port, inklusive einer
Analyse, was die Ursache ist, damit wir eine Entscheidung treffen können,
wie wir die Performance verbessern können." Task 5.1 of the change (the
perf budgets) waits for it.

State measured: main `bb19bc34a` (blitz2 as built from `5af706d85`, the
last code commit of the change), 2026-11-30. All numbers are 68000 cycles
per loop iteration on the cycle-exact A500 of the perf harness, the empty
loop subtracted (measured unless a line says "estimated").

## 1. Summary

* **The count.** Of the 356 statements measured with the original and
  the port (without the `Print` rows) 208 cost the same within 3 cycles,
  93 are faster in the port and 55 slower.

* **Whole numbers and Float: no slowdown but two spots.** Byte, Word and
  Long `+ - * /`, shifts, bit operators and comparisons are compiled to
  the original's instructions and cost the same; Long `* / Mod` are 1.3 to
  5 times faster (the port's libraries). The two spots: `Mod` of Words
  and Bytes +40 cycles (1.16; the floor rule in modlib), and a Float
  compared with a whole constant, +115 to +418 cycles (`If f>5`: 359 ->
  777, 2.2 times): the constant is converted with `SPFlt` at run time on
  every pass, which looks like an oversight and is cheap to fix.
* **Quick: the operations the rework moved to 48.16 are 1.2 to 2.7 times
  slower, the divisions and constant factors faster.**

  | statement | original | port | ratio |
  |---|---:|---:|---:|
  | `q3=q1+q2`, `n=n+1` | 57.5 / 55.0 | 67.8 / 64.7 | 1.18 |
  | `q3=q1*q2` | 434 | 652 | 1.50 |
  | `q3=-q1` | 39 | 103 | 2.65 |
  | `q3=q1+q2+q1` | 83 | 202 | 2.44 |
  | `q3=q1*q2+q1` | 459 | 708 | 1.54 |
  | `If q1+q2>q4 Then` | 118 | 219 | 1.85 |
  | `q3=q1 MOD q2` | 278 | 668 | 2.40 (another value: the original takes the whole parts) |
  | `q3=q1/q2` | 3820 | 1915 | 0.50 |
  | `q3=q1/2` | 3702 | 376 | 0.10 |
  | `q3=q1*2` | 423 | 269 | 0.64 |
  | `q3=w1/w2` | 3709 | 1200 | 0.32 |
  | `q3=f1` | 1764 | 178 | 0.10 |

* **The causes are in the generated code, not in the libraries**: the
  widening of every Quick operand to a 48.16 pair, the 64-bit product
  routine, and the saturation test at the conversion back to a Quick. The
  port's compiler with the CD's libraries gives the same values for these
  loops. -Os and the typing pass as such are not causes (section 4).
* **Options** (section 5): three small, value-neutral fixes (the constant
  of a comparison, the negation, modlib's Word Mod) and one medium one (a
  16.16 product routine with the saturation inside, measured as a
  candidate: 652 -> about 512) remove most of the single-operation cost;
  the chains need a 16.16 fast path with the 48.16 code as fallback
  (`q+q+q` 202 -> about 108 measured as a candidate; large effort, code
  size). The 10 cycles of the saturating `+`/`-` cannot be removed
  without changing the rule. The largest absolute cost in the tables is
  not a regression: a Quick converted to a Float costs 1900 cycles in the
  original and the port alike; a direct conversion measured at 190 to 270
  would make every mixed Quick/Float operation 2 to 6 times faster than
  the original, if its values can be shown identical.
* **Task 5.1**: 28 loops of bmath, bq48 and bcompilerlib are over their
  budgets with the code as it is (section 3.4).

## 2. Method

* **Harness.** The perf benchmark's own method (tests/README.md, "The
  benchmark"; `tests/perf/perf.cmake`): machine `a500` (68000, Kickstart
  1.3, cycle-exact CPU, memory and blitter, warp mode), runtime error
  checking off, one `For i=1 To N ... Next` loop per statement in Blitz
  mode, timed with the CIA-B cascade (one unit = 1000 cycles), the
  program's empty loop (126 cycles) subtracted. N = 10000 for the short
  loops (resolution 0.1 cycle), 2000 for the long ones (0.5), 500 for `^`
  and `Print`.
* **Programs.** Eleven generated programs, one statement per loop, 371
  statements: `rob`, `row`, `rol`, `roq`, `rof` (the operators with two
  operands of one type, the result of that type), `rconv` (the 20
  conversions), `rmixl`, `rmixq`, `rmixf` (mixed operands under a whole,
  Quick and Float destination), `rmixc` (comparisons, the default-typed
  variable, array indices), `rprint` (no destination); and the project's
  `bmath`, `bq48`, `bcmp`, `bcompilerlib`. Sources: `bench/` (generator
  `gen/gen.py`; throw-away analysis, not project infrastructure).
* **Compilers.** `tests/perf`'s target `perf-original` runs the *port's*
  compiler with the CD's libraries; it does not measure the original's
  code. A pass file can name any compiler (`config=TAG|KIND|BLITZ2|
  DEFLIBS|ACIDLIBS`, `tests/corpus/runner/corpus.h`), as the corpus and
  bug-orig passes do, so each program ran in four configurations:

  | tag | compiler | libraries |
  |---|---|---|
  | `cd210` ("orig" in the tables) | the CD's `BLITZ2` 2.10 | the CD's ACIDLIBS, DEFLIBS |
  | `ref195` | blitz2 1.95 built from `blitz2.s` (`build/amiga/programs/blitz2/ref/blitz2`) | the CD's |
  | `port` | this build's `blitz2` | this build's `acidlibs`, `deflibs` |
  | `portcdlibs` | this build's `blitz2` | the CD's |

  The column "compiler" of the tables is `portcdlibs - cd210` (the
  generated code, compilerlib included: it is embedded in blitz2), the
  column "libraries" is `port - portcdlibs`.
* **1.95 = 2.10.** The loop bodies of the eleven programs and of bmath,
  disassembled, are the same instructions for 1.95 and 2.10, and both run
  with the CD's libraries: their mean cycles differ by at most 1.3 (within
  the run-to-run spread).
  The tables show 2.10; both columns are in `data/cycles.tsv`.
* **Runs and spread.** Two runs of every program and configuration
  (`exe/r1`, `exe/r2`), the mean in the tables. A loop's two runs differ
  by at most 2.6 cycles (the timer phase), `Print` and `^` by up to 10.
  The A500's chip bus aligns memory accesses, so a sequence can cost 2 to
  4 cycles more or less than the sum of its instruction times (`w3=w1+w2`
  45.4 against `w3=w1-w2` 40.6 in the original and the port alike);
  differences below 3 cycles carry no cause.
* **Code.** The executables of every run are kept (`exe/r*/PROG/run-*/
  TAG/vol/out/PROG`); the loop bodies were cut out of the disassembly
  (`gen/bodies.py`) and compared per loop. The causes of section 4 are
  read from these bodies and from `programs/blitz2/src/eval.c`.
* **Candidates.** The code sequences of the options (section 5) were
  written as inline assembler and run in the same harness with the port's
  compiler (`bench/rcand.bas`, `data/rcand.out`): today's sequence and the
  candidate with the same immediate operands, so their difference is the
  expected gain.

## 3. Results

Columns: `orig` the CD's blitz2 2.10 with the CD's libraries, `port` this
build, `ratio` port / orig, `diff` port - orig, of which `compiler` (the
generated code) and `libraries`; `cause`: the codes of section 4, only for
a difference above 3 cycles. "VALUE" marks a loop where the original
computes another value than the rules (its cost is not comparable).

### 3.1 Operators with operands of one type

#### Byte (`b1=11`, `b2=7`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `b3=b1` | 29.6 | 29.5 | 1.00 | -0.1 | -0 | -0 |  |
| `b3=b1+b2` | 49.0 | 48.9 | 1.00 | -0.1 | +0 | -0 |  |
| `b3=b1-b2` | 49.1 | 49.1 | 1.00 | -0.1 | -0 | +0 |  |
| `b3=b1*b2` | 88.7 | 88.5 | 1.00 | -0.1 | +0 | -0 |  |
| `b3=b1/b2` | 210.4 | 210.6 | 1.00 | +0.2 | +0 | -0 |  |
| `b3=b1 MOD b2` | 260.4 | 300.3 | 1.15 | +39.9 | -0 | +40 | FLOORMOD |
| `b3=-b1` | 32.6 | 32.7 | 1.00 | +0.1 | +0 | +0 |  |
| `b3=b1+1` | 41.0 | 40.7 | 0.99 | -0.3 | +0 | -0 |  |
| `b3=b1*2` | 80.0 | 80.2 | 1.00 | +0.2 | +0 | +0 |  |
| `b3=b1*10` | 84.2 | 84.0 | 1.00 | -0.3 | -0 | -0 |  |
| `b3=b1/2` | 202.4 | 201.3 | 0.99 | -1.1 | -1 | -0 |  |
| `b3=b1/10` | 202.4 | 204.1 | 1.01 | +1.7 | +0 | +1 |  |
| `b3=b1 MOD 10` | 251.6 | 292.3 | 1.16 | +40.7 | -0 | +41 | FLOORMOD |
| `b3=b1+b2+b1` | 74.2 | 74.0 | 1.00 | -0.2 | +0 | -0 |  |
| `b3=b1*b2+b1` | 113.0 | 113.3 | 1.00 | +0.3 | -0 | +0 |  |
| `b3=b1^b2` | 14730.2 | 14745.1 | 1.00 | +14.9 | -2 | +17 | lib (mathtranslib) |
| `b3=b1 LSL 3` | 55.4 | 55.6 | 1.00 | +0.1 | -0 | +0 |  |
| `b3=b1 LSR 3` | 55.4 | 53.3 | 0.96 | -2.2 | -2 | -0 |  |
| `b3=b1 ASR 3` | 55.6 | 55.5 | 1.00 | -0.1 | +0 | -0 |  |
| `b3=b1 LSL sh` | 59.6 | 59.6 | 1.00 | -0.1 | +0 | -0 |  |
| `b3=b1 LSR sh` | 59.6 | 57.4 | 0.96 | -2.3 | -2 | -0 |  |
| `b3=b1 ASR sh` | 59.6 | 59.6 | 1.00 | -0.1 | +0 | -0 |  |
| `b3=b1 AND b2` | 49.1 | 49.1 | 1.00 | -0.1 | -0 | +0 |  |
| `b3=b1 OR b2` | 49.1 | 49.1 | 1.00 | -0.1 | +0 | -0 |  |
| `b3=b1 EOR b2` | 49.0 | 48.9 | 1.00 | -0.1 | +0 | -0 |  |
| `b3=b1&b2` | 49.1 | 48.9 | 0.99 | -0.3 | -0 | -0 |  |
| `b3=b1\|b2` | 49.1 | 49.3 | 1.00 | +0.1 | -0 | +0 |  |
| `b3=NOT b1` | 32.6 | 32.5 | 0.99 | -0.2 | +0 | -0 |  |
| `b3=b1 AND 15` | 41.0 | 40.9 | 1.00 | -0.1 | -0 | +0 |  |
| `If b1<b2 Then c=1` | 59.7 | 59.7 | 1.00 | -0.1 | -0 | -0 |  |
| `If b1>b2 Then c=1` | 92.7 | 92.6 | 1.00 | -0.1 | +0 | -0 |  |
| `If b1=b2 Then c=1` | 59.8 | 59.7 | 1.00 | -0.1 | -0 | -0 |  |
| `If b1<>b2 Then c=1` | 93.1 | 92.7 | 1.00 | -0.3 | -0 | +0 |  |
| `If b1<=b2 Then c=1` | 59.7 | 59.9 | 1.00 | +0.1 | +0 | +0 |  |
| `If b1>5 Then c=1` | 83.9 | 83.8 | 1.00 | -0.1 | +0 | -0 |  |
| `If b1=0 Then c=1` | 51.6 | 51.5 | 1.00 | -0.1 | +0 | -0 |  |
| `If b1 Then c=1` | 61.6 | 61.5 | 1.00 | -0.1 | +0 | -0 |  |
| `c=b1<b2` | 76.0 | 65.8 | 0.87 | -10.2 | -10 | +0 | NARROW |
| `If b1>b2 AND b2<b1 Then c=1` | 144.1 | 144.1 | 1.00 | -0.1 | +0 | -0 |  |


#### Word (`w1=1234`, `w2=57`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `w3=w1` | 24.5 | 24.2 | 0.99 | -0.3 | +0 | -0 |  |
| `w3=w1+w2` | 45.4 | 45.0 | 0.99 | -0.4 | -0 | -0 |  |
| `w3=w1-w2` | 40.6 | 40.6 | 1.00 | -0.0 | -0 | +0 |  |
| `w3=w1*w2` | 84.2 | 84.0 | 1.00 | -0.2 | -0 | -0 |  |
| `w3=w1/w2` | 191.5 | 191.0 | 1.00 | -0.5 | +1 | -1 |  |
| `w3=w1 MOD w2` | 248.2 | 288.2 | 1.16 | +40.0 | -1 | +41 | FLOORMOD |
| `w3=-w1` | 29.6 | 29.2 | 0.99 | -0.4 | +0 | -0 |  |
| `w3=w1+1` | 40.8 | 40.8 | 1.00 | -0.0 | -0 | +0 |  |
| `w3=w1*2` | 76.1 | 75.6 | 0.99 | -0.4 | +0 | -1 |  |
| `w3=w1*10` | 80.0 | 80.1 | 1.00 | +0.1 | -0 | +0 |  |
| `w3=w1/2` | 183.2 | 182.0 | 0.99 | -1.2 | +1 | -2 |  |
| `w3=w1/10` | 181.5 | 181.2 | 1.00 | -0.2 | -1 | +1 |  |
| `w3=w1 MOD 10` | 237.2 | 277.2 | 1.17 | +40.0 | -0 | +40 | FLOORMOD |
| `w3=w1+w2+w1` | 70.2 | 70.0 | 1.00 | -0.2 | +0 | -0 |  |
| `w3=w1*w2+w1` | 109.0 | 109.0 | 1.00 | -0.0 | -0 | +0 |  |
| `w3=w1^w2` | 9828.2 | 9882.0 | 1.01 | +53.8 | +26 | +28 | lib (mathtranslib) |
| `w3=w1 LSL 3` | 51.6 | 51.0 | 0.99 | -0.6 | -0 | -1 |  |
| `w3=w1 LSR 3` | 51.2 | 45.0 | 0.88 | -6.2 | -6 | -0 | NARROW |
| `w3=w1 ASR 3` | 51.5 | 51.4 | 1.00 | -0.1 | -0 | +0 |  |
| `w3=w1 LSL sh` | 55.5 | 55.3 | 1.00 | -0.2 | +0 | -0 |  |
| `w3=w1 LSR sh` | 55.5 | 49.0 | 0.88 | -6.5 | -6 | +0 | NARROW |
| `w3=w1 ASR sh` | 55.7 | 55.3 | 0.99 | -0.4 | -0 | +0 |  |
| `w3=w1 AND w2` | 41.0 | 40.6 | 0.99 | -0.4 | -0 | -0 |  |
| `w3=w1 OR w2` | 40.8 | 40.8 | 1.00 | -0.1 | +0 | -0 |  |
| `w3=w1 EOR w2` | 40.8 | 40.8 | 1.00 | -0.0 | -0 | +0 |  |
| `w3=w1&w2` | 41.0 | 40.6 | 0.99 | -0.4 | -0 | -0 |  |
| `w3=w1\|w2` | 41.0 | 40.5 | 0.99 | -0.5 | -0 | -0 |  |
| `w3=NOT w1` | 29.6 | 29.5 | 0.99 | -0.2 | +0 | -0 |  |
| `w3=w1 AND 15` | 36.8 | 36.8 | 1.00 | +0.0 | -0 | +0 |  |
| `If w1<w2 Then c=1` | 51.7 | 51.2 | 0.99 | -0.5 | -0 | -0 |  |
| `If w1>w2 Then c=1` | 83.9 | 84.1 | 1.00 | +0.2 | +0 | -0 |  |
| `If w1=w2 Then c=1` | 51.6 | 51.1 | 0.99 | -0.5 | -0 | -0 |  |
| `If w1<>w2 Then c=1` | 84.3 | 84.1 | 1.00 | -0.2 | -0 | -0 |  |
| `If w1<=w2 Then c=1` | 51.3 | 51.2 | 1.00 | -0.1 | -0 | -0 |  |
| `If w1>5 Then c=1` | 80.6 | 80.0 | 0.99 | -0.6 | -0 | -1 |  |
| `If w1=0 Then c=1` | 47.2 | 47.0 | 1.00 | -0.2 | -0 | -0 |  |
| `If w1 Then c=1` | 57.5 | 57.3 | 1.00 | -0.2 | -0 | -0 |  |
| `c=w1<w2` | 67.6 | 57.3 | 0.85 | -10.3 | -10 | -0 | NARROW |
| `If w1>w2 AND w2<w1 Then c=1` | 127.7 | 127.5 | 1.00 | -0.2 | +0 | -0 |  |


#### Long (`l1=123456`, `l2=789`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `l3=l1` | 32.6 | 32.5 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1+l2` | 57.5 | 57.4 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1-l2` | 57.5 | 57.3 | 1.00 | -0.2 | -0 | -0 |  |
| `l3=l1*l2` | 382.9 | 283.8 | 0.74 | -99.0 | -0 | -99 | LIBMUL |
| `l3=l1/l2` | 2659.2 | 532.3 | 0.20 | -2126.9 | +12 | -2139 | LIBDIV, DTEST (+14) |
| `l3=l1 MOD l2` | 3114.7 | 580.8 | 0.19 | -2533.9 | +21 | -2555 | LIBDIV, DTEST (+14) |
| `l3=-l1` | 38.6 | 38.5 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1+1` | 53.7 | 53.6 | 1.00 | -0.1 | -0 | +0 |  |
| `l3=l1*2` | 361.6 | 262.6 | 0.73 | -99.1 | +0 | -99 | LIBMUL |
| `l3=l1*10` | 366.2 | 267.5 | 0.73 | -98.7 | -0 | -98 | LIBMUL |
| `l3=l1/2` | 2898.7 | 510.3 | 0.18 | -2388.4 | +2 | -2390 | LIBDIV |
| `l3=l1/10` | 2846.9 | 511.8 | 0.18 | -2335.1 | +0 | -2335 | LIBDIV |
| `l3=l1 MOD 10` | 3287.7 | 560.5 | 0.17 | -2727.1 | +0 | -2727 | LIBDIV |
| `l3=l1+l2+l1` | 82.5 | 82.0 | 0.99 | -0.5 | -0 | -0 |  |
| `l3=l1*l2+l1` | 406.8 | 308.3 | 0.76 | -98.5 | +0 | -99 | LIBMUL |
| `l3=l1^l2` | 10093.1 | 10139.0 | 1.00 | +45.9 | +32 | +14 | lib (mathtranslib) |
| `l3=l1 LSL 3` | 59.7 | 59.5 | 1.00 | -0.2 | +0 | -0 |  |
| `l3=l1 LSR 3` | 59.7 | 59.5 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1 ASR 3` | 60.1 | 59.5 | 0.99 | -0.5 | -0 | -0 |  |
| `l3=l1 LSL sh` | 63.5 | 63.8 | 1.01 | +0.3 | +0 | +0 |  |
| `l3=l1 LSR sh` | 63.6 | 63.4 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1 ASR sh` | 63.9 | 63.4 | 0.99 | -0.5 | -0 | -0 |  |
| `l3=l1 AND l2` | 57.2 | 57.4 | 1.00 | +0.2 | +0 | -0 |  |
| `l3=l1 OR l2` | 57.5 | 57.4 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1 EOR l2` | 57.5 | 57.4 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1&l2` | 57.5 | 57.4 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=l1\|l2` | 57.5 | 57.4 | 1.00 | -0.1 | +0 | -0 |  |
| `l3=NOT l1` | 39.0 | 38.5 | 0.99 | -0.5 | -0 | -0 |  |
| `l3=l1 AND 15` | 53.3 | 53.5 | 1.00 | +0.2 | +0 | -0 |  |
| `If l1<l2 Then c=1` | 61.7 | 61.5 | 1.00 | -0.1 | +0 | -0 |  |
| `If l1>l2 Then c=1` | 95.2 | 95.1 | 1.00 | -0.2 | -0 | -0 |  |
| `If l1=l2 Then c=1` | 61.6 | 61.5 | 1.00 | -0.1 | +0 | -0 |  |
| `If l1<>l2 Then c=1` | 95.2 | 95.1 | 1.00 | -0.2 | -0 | +0 |  |
| `If l1<=l2 Then c=1` | 61.6 | 61.5 | 1.00 | -0.1 | +0 | -0 |  |
| `If l1>5 Then c=1` | 90.7 | 90.5 | 1.00 | -0.2 | -0 | -0 |  |
| `If l1=0 Then c=1` | 57.6 | 57.5 | 1.00 | -0.1 | +0 | -0 |  |
| `If l1 Then c=1` | 61.6 | 61.5 | 1.00 | -0.1 | -0 | -0 |  |
| `c=l1<l2` | 67.9 | 67.8 | 1.00 | -0.1 | +0 | -0 |  |
| `If l1>l2 AND l2<l1 Then c=1` | 148.3 | 148.2 | 1.00 | -0.1 | +0 | -0 |  |


#### Quick (`q1=12.5`, `q2=3.25`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `q3=q1` | 32.6 | 32.5 | 1.00 | -0.1 | -0 | -0 |  |
| `q3=q1+q2` | 57.5 | 67.8 | 1.18 | +10.3 | +10 | -0 | SAT1 |
| `q3=q1-q2` | 57.5 | 67.5 | 1.17 | +9.9 | +10 | -0 | SAT1 |
| `q3=q1*q2` | 434.6 | 652.1 | 1.50 | +217.5 | +217 | +0 | QMUL |
| `q3=q1/q2` | 3819.9 | 1915.3 | 0.50 | -1904.6 | -1904 | -0 | Q48DIV (inline whole-divisor test, q48div), SAT |
| `q3=q1 MOD q2` | 278.4 | 668.1 | 2.40 | +389.7 | +390 | -0 | QMOD, VALUE |
| `q3=-q1` | 38.9 | 103.3 | 2.65 | +64.3 | +64 | -0 | QNEG |
| `q3=q1+1` | 53.3 | 63.8 | 1.20 | +10.5 | +11 | -0 | SAT1 |
| `q3=q1*2` | 422.6 | 268.6 | 0.64 | -154.0 | -154 | -0 | WMUL |
| `q3=q1*10` | 426.6 | 274.6 | 0.64 | -152.0 | -152 | -0 | WMUL |
| `q3=q1/2` | 3701.6 | 376.3 | 0.10 | -3325.3 | -3325 | -0 | NDIV |
| `q3=q1/10` | 3635.1 | 380.1 | 0.10 | -3255.1 | -3255 | -0 | NDIV |
| `q3=q1 MOD 10` | 274.6 | 238.6 | 0.87 | -36.1 | -36 | -0 | QMODC (inline, one DIVU) |
| `q3=q1+q2+q1` | 82.9 | 202.3 | 2.44 | +119.4 | +120 | -0 | Q48CHAIN |
| `q3=q1*q2+q1` | 458.6 | 707.6 | 1.54 | +249.0 | +249 | +0 | QMUL, Q48CHAIN |
| `q3=q1^q2` | 19342.1 | 17732.1 | 0.92 | -1610.1 | -1616 | +6 | F2Q (the result's conversion) |
| `q3=q1 LSL 3` | 67.9 | 67.9 | 1.00 | -0.1 | +0 | -0 |  |
| `q3=q1 LSR 3` | 67.5 | 67.8 | 1.00 | +0.3 | +0 | -0 |  |
| `q3=q1 ASR 3` | 67.9 | 67.5 | 0.99 | -0.4 | -0 | -0 |  |
| `q3=q1 LSL sh` | 75.8 | 75.7 | 1.00 | -0.2 | +0 | -1 |  |
| `q3=q1 LSR sh` | 75.7 | 76.1 | 1.01 | +0.4 | +0 | +0 |  |
| `q3=q1 ASR sh` | 75.8 | 75.8 | 1.00 | -0.1 | -0 | -0 |  |
| `q3=q1 AND q2` | 57.4 | 61.5 | 1.07 | +4.0 | +4 | -0 | QBIT |
| `q3=q1 OR q2` | 57.4 | 61.5 | 1.07 | +4.0 | +4 | -0 | QBIT |
| `q3=q1 EOR q2` | 57.4 | 61.5 | 1.07 | +4.0 | +5 | -0 | QBIT |
| `q3=q1&q2` | 57.4 | 61.9 | 1.08 | +4.4 | +4 | +0 | QBIT |
| `q3=q1\|q2` | 57.4 | 61.6 | 1.07 | +4.1 | +4 | -0 | QBIT |
| `q3=NOT q1` | 39.0 | 43.1 | 1.11 | +4.1 | +4 | -0 | QBIT |
| `q3=q1 AND 15` | 53.3 | 57.4 | 1.08 | +4.1 | +4 | -0 | QBIT |
| `If q1<q2 Then c=1` | 62.6 | 60.6 | 0.97 | -2.1 | -2 | -0 |  |
| `If q1>q2 Then c=1` | 95.1 | 95.1 | 1.00 | -0.1 | +2 | -2 |  |
| `If q1=q2 Then c=1` | 62.9 | 62.6 | 1.00 | -0.3 | -2 | +2 |  |
| `If q1<>q2 Then c=1` | 95.1 | 95.1 | 1.00 | -0.1 | +0 | -0 |  |
| `If q1<=q2 Then c=1` | 61.1 | 62.8 | 1.03 | +1.7 | +2 | +0 |  |
| `If q1>5 Then c=1` | 91.1 | 95.1 | 1.04 | +3.9 | +5 | -1 | KCMP |
| `If q1=0 Then c=1` | 58.6 | 62.6 | 1.07 | +3.9 | +4 | -0 | KCMP |
| `If q1 Then c=1` | 62.6 | 60.6 | 0.97 | -2.1 | -1 | -1 |  |
| `c=q1<q2` | 92.6 | 68.6 | 0.74 | -24.1 | -24 | -0 | VALUE (the original compares the whole parts only) |
| `If q1>q2 AND q2<q1 Then c=1` | 149.1 | 148.8 | 1.00 | -0.3 | +0 | -0 |  |


#### Float (`f1=12.5`, `f2=3.25`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `f3=f1` | 32.7 | 32.7 | 1.00 | -0.0 | -0 | +0 |  |
| `f3=f1+f2` | 307.2 | 307.2 | 1.00 | -0.0 | -0 | +0 |  |
| `f3=f1-f2` | 331.8 | 331.7 | 1.00 | -0.1 | +0 | -0 |  |
| `f3=f1*f2` | 546.0 | 546.2 | 1.00 | +0.2 | -0 | +0 |  |
| `f3=f1/f2` | 723.7 | 723.7 | 1.00 | -0.0 | -0 | +0 |  |
| `f3=f1 MOD f2` | 3766.2 | 562.7 | 0.15 | -3203.5 | -3204 | +0 | FMOD |
| `f3=-f1` | 117.3 | 117.3 | 1.00 | -0.0 | -0 | +0 |  |
| `f3=f1+1` | 304.1 | 304.2 | 1.00 | +0.1 | -0 | +0 |  |
| `f3=f1*2` | 576.0 | 576.2 | 1.00 | +0.2 | +0 | +0 |  |
| `f3=f1*10` | 578.2 | 578.2 | 1.00 | -0.0 | -0 | +0 |  |
| `f3=f1/2` | 779.2 | 779.2 | 1.00 | -0.0 | -0 | +0 |  |
| `f3=f1/10` | 781.5 | 781.7 | 1.00 | +0.2 | -2 | +2 |  |
| `f3=f1 MOD 10` | 4026.2 | 580.7 | 0.14 | -3445.5 | -3445 | -0 | FMOD |
| `f3=f1+f2+f1` | 594.7 | 594.7 | 1.00 | -0.0 | +1 | -1 |  |
| `f3=f1*f2+f1` | 806.2 | 805.9 | 1.00 | -0.3 | -0 | -0 |  |
| `f3=f1^f2` | 14018.2 | 14042.2 | 1.00 | +24.0 | -8 | +32 | lib (mathtranslib) |
| `If f1<f2 Then c=1` | 329.9 | 328.2 | 0.99 | -1.8 | +0 | -2 |  |
| `If f1>f2 Then c=1` | 360.4 | 362.4 | 1.01 | +2.0 | +2 | +0 |  |
| `If f1=f2 Then c=1` | 329.9 | 328.4 | 1.00 | -1.5 | -2 | +0 |  |
| `If f1<>f2 Then c=1` | 362.2 | 362.4 | 1.00 | +0.2 | +0 | +0 |  |
| `If f1<=f2 Then c=1` | 328.2 | 329.9 | 1.01 | +1.7 | -0 | +2 |  |
| `If f1>5 Then c=1` | 358.4 | 776.4 | 2.17 | +418.0 | +420 | -2 | KCMP (SPFlt at run time) |
| `If f1=0 Then c=1` | 324.4 | 440.9 | 1.36 | +116.5 | +116 | +0 | KCMP (SPFlt at run time) |
| `If f1 Then c=1` | 298.4 | 300.7 | 1.01 | +2.2 | +2 | +0 |  |
| `c=f1<f2` | 337.2 | 337.4 | 1.00 | +0.2 | +0 | +0 |  |
| `If f1>f2 AND f2<f1 Then c=1` | 697.0 | 698.7 | 1.00 | +1.7 | -0 | +2 |  |


The operator `^` is computed in Float for every type (the operands and
the result converted); its 10,000 to 19,000 cycles are mathtranslib's
`SPPow`.

### 3.2 Conversions

#### Conversions (an assignment; `c=1` for scale)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `w3=b1` | 29.6 | 29.6 | 1.00 | +0.0 | -0 | +0 |  |
| `l3=b1` | 36.8 | 36.7 | 1.00 | -0.0 | -0 | +0 |  |
| `q3=b1` | 40.9 | 41.0 | 1.00 | +0.1 | +0 | +0 |  |
| `f3=b1` | 406.1 | 405.9 | 1.00 | -0.2 | -0 | +0 |  |
| `b3=w1` | 24.2 | 24.3 | 1.01 | +0.1 | +0 | +0 |  |
| `l3=w1` | 32.6 | 32.6 | 1.00 | +0.0 | -0 | +0 |  |
| `q3=w1` | 37.2 | 37.1 | 1.00 | -0.1 | -0 | +0 |  |
| `f3=w1` | 270.4 | 270.4 | 1.00 | +0.0 | +0 | -0 |  |
| `b3=l1` | 29.6 | 29.6 | 1.00 | +0.1 | -0 | +0 |  |
| `w3=l1` | 29.6 | 29.6 | 1.00 | +0.1 | -0 | +0 |  |
| `q3=l1` | 41.0 | 41.0 | 1.00 | +0.0 | -0 | +0 |  |
| `f3=l1` | 445.6 | 445.9 | 1.00 | +0.3 | +0 | +0 |  |
| `b3=q1` | 37.1 | 36.7 | 0.99 | -0.3 | -0 | -0 |  |
| `w3=q1` | 36.8 | 37.1 | 1.01 | +0.4 | -0 | +0 |  |
| `l3=q1` | 45.2 | 45.2 | 1.00 | +0.0 | -0 | +0 |  |
| `f3=q1` | 1907.7 | 1897.9 | 0.99 | -9.7 | +0 | -10 | - |
| `b3=f1` | 220.4 | 190.9 | 0.87 | -29.5 | -32 | +2 | F2L |
| `w3=f1` | 218.7 | 188.9 | 0.86 | -29.7 | -28 | -2 | F2L |
| `l3=f1` | 224.2 | 194.9 | 0.87 | -29.2 | -31 | +2 | F2L |
| `q3=f1` | 1764.2 | 178.4 | 0.10 | -1585.7 | -1586 | +0 | F2Q |
| `c=1` | 29.6 | 29.6 | 1.00 | -0.0 | -0 | +0 |  |


### 3.3 Mixed types, comparisons, no destination

#### Mixed types under a Long, Word or Byte (`l4=100`, `l5=20`, `w5=20`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `l3=w1+w2` | 56.6 | 58.2 | 1.03 | +1.5 | +1 | +1 |  |
| `l3=w1-w2` | 58.4 | 56.7 | 0.97 | -1.7 | -1 | -1 |  |
| `l3=w1*w2` | 378.6 | 190.7 | 0.50 | -188.0 | -0 | -188 | WHOLE (one MULS; the original calls the Long multiply) |
| `l3=w1/w2` | 2752.1 | 536.6 | 0.19 | -2215.5 | +15 | -2230 | WHOLE (DIVS; the original calls the Long division) |
| `l3=w1 MOD w2` | 3201.9 | 585.1 | 0.18 | -2616.7 | +15 | -2632 | LIBDIV |
| `l3=b1+b2` | 65.9 | 66.7 | 1.01 | +0.8 | +1 | +0 |  |
| `l3=b1*b2` | 382.9 | 194.4 | 0.51 | -188.5 | -0 | -188 | WHOLE |
| `l3=l1+w1` | 58.6 | 58.7 | 1.00 | +0.0 | -2 | +2 |  |
| `l3=l1*w2` | 378.4 | 279.9 | 0.74 | -98.5 | +1 | -99 | LIBMUL |
| `l3=l1/w2` | 2795.4 | 531.1 | 0.19 | -2264.2 | +14 | -2278 | LIBDIV, DTEST |
| `l3=l1+q1` | 70.9 | 70.9 | 1.00 | +0.0 | -0 | +0 |  |
| `l3=l1*q2` | 382.9 | 473.1 | 1.24 | +90.3 | +90 | +0 | MIXMUL, VALUE (the original cuts the Quick to its whole part first) |
| `l3=l4/q2` | 2858.1 | 1883.2 | 0.66 | -975.0 | -975 | +0 | VALUE (the original: Long division of the whole parts), lqdiv |
| `l3=q1+q2` | 82.9 | 78.7 | 0.95 | -4.2 | -4 | +0 | VALUE (the original adds the whole parts) |
| `l3=q1*q2` | 394.6 | 504.1 | 1.28 | +109.5 | +110 | -0 | MIXMUL (qqmult), VALUE |
| `l3=q1/q2` | 2855.1 | 1893.7 | 0.66 | -961.5 | -960 | -1 | VALUE, q48div |
| `l3=w1*q2` | 384.6 | 322.1 | 0.84 | -62.5 | -63 | +1 | MIXMUL, VALUE |
| `l3=w1+q2` | 68.9 | 69.9 | 1.01 | +1.0 | +2 | -1 |  |
| `l3=l4*f2` | 1045.1 | 1029.7 | 0.99 | -15.5 | -16 | +0 | F2L |
| `l3=f1+q1` | 2417.1 | 2393.7 | 0.99 | -23.5 | -15 | -9 | F2L |
| `l3=w1*0.5` | 995.6 | 324.6 | 0.33 | -671.0 | -672 | +1 | CONSTQ (0.5 a Quick: mixmult instead of SPFlt, SPMul, SPFix) |
| `l3=l1*0.5` | 1159.1 | 461.1 | 0.40 | -698.0 | -698 | +0 | CONSTQ |
| `l3=l1/2` | 2899.6 | 510.4 | 0.18 | -2389.2 | +1 | -2390 | LIBDIV |
| `l3=-w1` | 38.6 | 38.7 | 1.00 | +0.0 | -0 | +0 |  |
| `l3=w1 LSL 3` | 60.9 | 60.7 | 1.00 | -0.2 | -0 | -0 |  |
| `l3=w1 LSR 3` | 60.9 | 53.2 | 0.87 | -7.7 | -8 | +0 | NARROW |
| `l3=NOT w1` | 38.4 | 40.4 | 1.05 | +2.0 | +1 | +1 |  |
| `l3=w1 AND w2` | 58.6 | 56.7 | 0.97 | -2.0 | -1 | -1 |  |
| `l3=q1 LSL 2` | 68.9 | 177.7 | 2.58 | +108.8 | +108 | +1 | QSH, VALUE (the original shifts the whole part) |
| `l3=q1 AND 7` | 66.6 | 65.9 | 0.99 | -0.7 | -0 | -1 |  |
| `w3=b1+b2` | 54.6 | 54.9 | 1.01 | +0.3 | -1 | +1 |  |
| `w3=b1*b2` | 88.6 | 88.9 | 1.00 | +0.3 | +1 | -1 |  |
| `w3=w1+q1` | 64.9 | 65.7 | 1.01 | +0.8 | -0 | +1 |  |
| `w3=w1*q2` | 442.9 | 317.6 | 0.72 | -125.2 | -126 | +0 | MIXMUL (replaces quickmult) |
| `w3=q1*q2` | 439.1 | 500.4 | 1.14 | +61.3 | +60 | +1 | MIXMUL (qqmult) instead of quickmult |
| `w3=q1+q2` | 62.6 | 72.7 | 1.16 | +10.0 | +12 | -2 | Q48 floor of the sum (add.w, addx.l) |
| `w3=w1*0.5` | 993.6 | 320.9 | 0.32 | -672.7 | -674 | +1 | CONSTQ |
| `w3=l1/l2` | 2655.6 | 528.4 | 0.20 | -2127.2 | +16 | -2143 | LIBDIV, DTEST |
| `w3=l1+l2` | 52.6 | 53.2 | 1.01 | +0.5 | +0 | +0 |  |
| `w3=f1*f2` | 714.1 | 699.9 | 0.98 | -14.2 | -15 | +0 | F2L |
| `w3=w1/2+w2` | 204.4 | 204.2 | 1.00 | -0.2 | -0 | +0 |  |
| `w3=w1+l2` | 52.9 | 52.9 | 1.00 | +0.0 | -0 | +0 |  |
| `w3=w1/w2*w2` | 252.4 | 251.7 | 1.00 | -0.7 | -1 | +0 |  |
| `b3=w1+w2` | 44.9 | 45.7 | 1.02 | +0.8 | +1 | -0 |  |
| `b3=b1+q2` | 70.9 | 127.9 | 1.80 | +57.0 | +57 | +0 | Q48CHAIN (widened sum, floor) |
| `b3=b1/b2` | 212.4 | 211.2 | 0.99 | -1.2 | -1 | -0 |  |


#### Mixed types under a Quick (`q4=1.25`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `q3=w1+w2` | 66.6 | 66.6 | 1.00 | +0.0 | +0 | -0 |  |
| `q3=w5*w2` | 446.8 | 96.8 | 0.22 | -350.0 | -350 | -0 | WHOLE (one MULS instead of quickmult) |
| `q3=w1/w2` | 3708.6 | 1200.1 | 0.32 | -2508.5 | -2508 | -0 | Q48DIV (q48divw instead of quickdiv), SAT |
| `q3=l4/l5` | 3627.8 | 1216.1 | 0.34 | -2411.8 | -2412 | -0 | Q48DIV, SAT |
| `q3=l4+l5` | 73.8 | 66.8 | 0.91 | -7.0 | -7 | +0 | WHOLE (Long add, then one conversion) |
| `q3=l4*l5` | 447.3 | 194.6 | 0.43 | -252.8 | -69 | -184 | WHOLE, LIBMUL |
| `q3=b1+b2` | 73.8 | 60.6 | 0.82 | -13.2 | -11 | -2 | WHOLE |
| `q3=b1/b2` | 3755.3 | 1216.8 | 0.32 | -2538.5 | -2538 | -0 | Q48DIV, SAT |
| `q3=l4*q2` | 442.6 | 395.3 | 0.89 | -47.3 | -48 | +1 | q48mull (exact), SAT |
| `q3=l4+q2` | 66.6 | 148.1 | 2.22 | +81.5 | +83 | -1 | Q48CHAIN (a Long operand: no SAT1) |
| `q3=l4/q2` | 3840.8 | 1905.3 | 0.50 | -1935.5 | -1936 | +1 | Q48DIV, SAT |
| `q3=q1/l5` | 3620.1 | 1215.1 | 0.34 | -2405.0 | -2405 | +0 | Q48DIV, SAT |
| `q3=q1+w2` | 62.6 | 72.6 | 1.16 | +10.0 | +11 | -1 | SAT1 |
| `q3=q1*w2` | 442.6 | 281.1 | 0.64 | -161.5 | -160 | -2 | WMUL |
| `q3=q1/w2` | 3646.6 | 1208.6 | 0.33 | -2438.0 | -2438 | -0 | Q48DIV, SAT |
| `q3=w2/q2` | 3796.3 | 1923.3 | 0.51 | -1873.0 | -1873 | -0 | Q48DIV, SAT |
| `q3=w1*0.5` | 426.8 | 358.6 | 0.84 | -68.3 | -70 | +2 | NMULF, SAT |
| `q3=q1*0.5` | 422.8 | 212.6 | 0.50 | -210.3 | -210 | -0 | NMULF |
| `q3=q1+0.5` | 52.8 | 62.8 | 1.19 | +10.0 | +12 | -2 | SAT1 |
| `q3=q1*1.5` | 426.3 | 646.6 | 1.52 | +220.2 | +221 | -0 | QMUL (a constant of 1 or more with a fraction: no fast path) |
| `q3=q1/4` | 3676.1 | 378.3 | 0.10 | -3297.8 | -3298 | -0 | NDIV |
| `q3=q1/3` | 3773.6 | 366.6 | 0.10 | -3407.0 | -3407 | +0 | NDIV |
| `q3=q1/100` | 3539.6 | 380.3 | 0.11 | -3159.2 | -3159 | +0 | NDIV |
| `q3=(l4/l5)/w2` | 7255.8 | 2327.3 | 0.32 | -4928.5 | -4930 | +2 | Q48DIV twice, SAT |
| `q3=(w1/w2)/w5` | 7379.6 | 2312.3 | 0.31 | -5067.3 | -5065 | -2 | Q48DIV twice, SAT |
| `q3=q1+q2+q4` | 82.8 | 202.6 | 2.45 | +119.8 | +118 | +2 | Q48CHAIN |
| `q3=q1*q2+q4` | 459.6 | 706.6 | 1.54 | +247.0 | +248 | -1 | QMUL, Q48CHAIN |
| `q3=q1*q2*q4` | 830.6 | 1210.3 | 1.46 | +379.8 | +381 | -1 | QMUL twice (the second with a 48.16 operand) |
| `q3=q1*q2+q4*q2` | 910.1 | 1335.8 | 1.47 | +425.8 | +425 | +1 | QMUL twice, Q48CHAIN |
| `q3=-w1` | 42.8 | 46.8 | 1.09 | +4.0 | +5 | -1 | WIDE (ext.l before the negation) |
| `q3=w2 LSL 3` | 72.6 | 72.6 | 1.00 | +0.0 | +0 | -0 |  |
| `q3=q1 LSL 2+q2` | 90.8 | 251.6 | 2.77 | +160.8 | +160 | +1 | QSH, Q48CHAIN |
| `q3=q1 ASR 2+q2` | 90.8 | 181.6 | 2.00 | +90.8 | +90 | +1 | Q48CHAIN |
| `q3=f1*q2` | 3931.3 | 2356.1 | 0.60 | -1575.2 | -1568 | -8 | F2Q |
| `q3=f1*f2` | 2257.6 | 688.3 | 0.30 | -1569.2 | -1567 | -2 | F2Q |
| `q3=f1+f2` | 2020.1 | 453.1 | 0.22 | -1567.0 | -1567 | -0 | F2Q |
| `q3=q1*0.3` | 446.6 | 237.8 | 0.53 | -208.8 | -210 | +1 | NMULF (0.3 read as a Quick beside a Quick) |
| `q3=w1/w2+q1` | 3732.8 | 1253.8 | 0.34 | -2479.0 | -2478 | -1 | Q48DIV, Q48CHAIN |
| `q3=Int(q1)` | 192.3 | 63.6 | 0.33 | -128.8 | -130 | +1 | inline Int |
| `q3=Frac(q1)` | 3718.1 | 60.6 | 0.02 | -3657.5 | -959 | -2699 | Frac (compiler and library) |
| `q3=Abs(q1)` | 3834.1 | 2223.8 | 0.58 | -1610.2 | -1569 | -42 | F2Q (Abs is a Float function) |
| `q3=Sgn(q1)` | 193.1 | 184.6 | 0.96 | -8.5 | +1 | -9 | lib |


#### Mixed types under a Float (`f4=1.25`)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `f3=w1+w2` | 899.1 | 296.4 | 0.33 | -602.7 | -603 | +0 | WHOLE (Long add, one SPFlt; the original converts both to Float) |
| `f3=w5*w2` | 1245.8 | 326.7 | 0.26 | -919.2 | -919 | -0 | WHOLE (one MULS, one SPFlt) |
| `f3=w1/w2` | 1313.1 | 1314.2 | 1.00 | +1.1 | +2 | -1 |  |
| `f3=l4/l5` | 1462.3 | 1462.9 | 1.00 | +0.6 | -0 | +1 |  |
| `f3=l4+l5` | 985.1 | 370.2 | 0.38 | -614.9 | -615 | +0 | WHOLE |
| `f3=q1+q2` | 3838.1 | 3822.7 | 1.00 | -15.4 | -0 | -15 | - |
| `f3=q1*q2` | 4078.1 | 4067.7 | 1.00 | -10.4 | -0 | -10 | - |
| `f3=q1/q2` | 4256.1 | 4239.2 | 1.00 | -16.9 | -0 | -17 | - |
| `f3=q1/100` | 2640.6 | 2632.7 | 1.00 | -7.9 | -1 | -7 | - |
| `f3=f1*2` | 575.1 | 575.9 | 1.00 | +0.8 | -0 | +1 |  |
| `f3=f1*0.5` | 575.1 | 575.2 | 1.00 | +0.1 | +1 | -1 |  |
| `f3=f1+w1` | 591.1 | 591.4 | 1.00 | +0.3 | -1 | +1 |  |
| `f3=f1*w2` | 912.6 | 911.7 | 1.00 | -0.9 | +1 | -2 |  |
| `f3=f1*l5` | 963.6 | 965.2 | 1.00 | +1.6 | -0 | +2 |  |
| `f3=f1*q2` | 2222.1 | 2212.7 | 1.00 | -9.4 | -1 | -8 | - |
| `f3=f1+q2` | 1981.1 | 1972.9 | 1.00 | -8.2 | +1 | -9 | - |
| `f3=(l4/l5)/w2` | 2500.4 | 2500.4 | 1.00 | +0.1 | +0 | -0 |  |
| `f3=(w1/w2)/w5` | 2417.4 | 2417.2 | 1.00 | -0.2 | -0 | +0 |  |
| `f3=f1+f2+f4` | 600.3 | 600.2 | 1.00 | -0.2 | -0 | -0 |  |
| `f3=f1*f2+f4` | 809.8 | 809.7 | 1.00 | -0.2 | -0 | +0 |  |
| `f3=w1*0.5` | 798.1 | 798.2 | 1.00 | +0.1 | -0 | +0 |  |
| `f3=w1/w2+f1` | 1604.8 | 1604.2 | 1.00 | -0.7 | +0 | -1 |  |
| `f3=l4*q2` | 2516.6 | 2508.7 | 1.00 | -7.9 | -1 | -7 | - |
| `f3=q1*q2+q4` | 6033.1 | 3913.9 | 0.65 | -2119.2 | -2111 | -9 | Q48 product, then one conversion (the original converts three Quicks) |


Under a Float destination the port's code for an operation with a Quick is
the original's: every Quick operand is converted by `qutofl` (1900 cycles
each), then mathffp computes. Only whole operands (computed as whole
numbers, converted once) and a Quick product inside a sum (computed in
48.16, converted once) differ.

#### Comparisons of mixed types, default-typed variable `n` (a Quick), array index

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `If w1<l1 Then c=1` | 95.1 | 95.2 | 1.00 | +0.1 | +0 | +0 |  |
| `If l1<w1 Then c=1` | 62.6 | 62.7 | 1.00 | +0.1 | +0 | +0 |  |
| `If b1<w1 Then c=1` | 88.6 | 88.9 | 1.00 | +0.3 | +0 | +0 |  |
| `If q1<l4 Then c=1` | 103.1 | 103.2 | 1.00 | +0.1 | +0 | -0 |  |
| `If l4<q1 Then c=1` | 74.6 | 76.4 | 1.02 | +1.8 | +2 | -0 |  |
| `If q1<w2 Then c=1` | 99.1 | 99.2 | 1.00 | +0.1 | +0 | -0 |  |
| `If w2<q1 Then c=1` | 67.1 | 67.2 | 1.00 | +0.1 | -0 | +0 |  |
| `If f1<q2 Then c=1` | 2004.1 | 1996.4 | 1.00 | -7.7 | +0 | -8 | - |
| `If f1<w2 Then c=1` | 706.6 | 705.9 | 1.00 | -0.7 | +0 | -1 |  |
| `If f1<l4 Then c=1` | 690.1 | 690.9 | 1.00 | +0.8 | -0 | +1 |  |
| `If w1+w2>w5 Then c=1` | 110.8 | 119.2 | 1.08 | +8.3 | +9 | -1 | WIDE |
| `If l1+l2>l4 Then c=1` | 121.1 | 120.9 | 1.00 | -0.2 | -1 | +1 |  |
| `If q1+q2>q4 Then c=1` | 118.6 | 218.9 | 1.85 | +100.3 | +100 | +0 | QCMP48 |
| `If q1*q2>q4 Then c=1` | 496.6 | 722.1 | 1.45 | +225.6 | +227 | -1 | QMUL, QCMP48 |
| `If l4*q2>q1 Then c=1` | 456.8 | 465.9 | 1.02 | +9.1 | +8 | +1 | q48mull (exact), QCMP48; VALUE |
| `If w5*w2>w1 Then c=1` | 119.1 | 117.2 | 0.98 | -1.9 | -1 | -1 |  |
| `If w1/w2>w5 Then c=1` | 250.6 | 276.4 | 1.10 | +25.8 | +25 | +1 | WIDE (the Long quotient: bvc/neg/ext.l, cmp.l) |
| `If w1=1234 Then c=1` | 80.6 | 80.7 | 1.00 | +0.1 | +0 | -0 |  |
| `If q1=12.5 Then c=1` | 91.1 | 90.7 | 1.00 | -0.4 | -0 | -0 |  |
| `If q1>0 Then c=1` | 90.8 | 95.2 | 1.05 | +4.3 | +4 | +0 | KCMP |
| `If f1>0 Then c=1` | 358.3 | 474.1 | 1.32 | +115.8 | +117 | -1 | KCMP (SPFlt at run time) |
| `If q1<100 Then c=1` | 91.1 | 96.2 | 1.06 | +5.1 | +4 | +1 | KCMP |
| `If l1 AND 1 Then c=1` | 50.6 | 50.7 | 1.00 | +0.1 | +0 | -0 |  |
| `If w1 AND 1 Then c=1` | 40.3 | 39.7 | 0.98 | -0.7 | +0 | -1 |  |
| `If w1 MOD 2=0 Then c=1` | 294.6 | 319.6 | 1.09 | +25.1 | -1 | +26 | FLOORMOD |
| `If n/2=Int(n/2) Then c=1` | 7604.3 | 916.1 | 0.12 | -6688.2 | -6687 | -1 | NDIV, inline Int (#1177) |
| `If b1<b2 Then c=1` | 59.8 | 60.7 | 1.01 | +0.8 | +1 | -0 |  |
| `If b1=11 Then c=1` | 84.3 | 84.7 | 1.00 | +0.3 | +0 | +0 |  |
| `If q1>q2 AND q1<q4 Then c=1` | 115.1 | 114.9 | 1.00 | -0.2 | +0 | -0 |  |
| `If NOT w1 Then c=1` | 61.8 | 62.7 | 1.01 | +0.8 | +1 | -0 |  |
| `If w1=1 OR w2=57 Then c=1` | 117.8 | 118.2 | 1.00 | +0.3 | -1 | +1 |  |
| `n=n+1` | 53.8 | 63.7 | 1.18 | +9.8 | +11 | -1 | SAT1 |
| `n=n-1` | 54.8 | 64.7 | 1.18 | +9.8 | +10 | +0 | SAT1 |
| `n=w1` | 36.6 | 36.7 | 1.00 | +0.1 | +0 | -0 |  |
| `n=w1*3` | 430.6 | 88.9 | 0.21 | -341.7 | -342 | +0 | WHOLE (one MULS instead of quickmult) |
| `n=l4*2` | 429.8 | 188.4 | 0.44 | -241.4 | -59 | -182 | WHOLE, LIBMUL |
| `c=aw(w2)` | 80.8 | 79.9 | 0.99 | -0.9 | -0 | -1 |  |
| `c=aw(w2+1)` | 102.1 | 101.9 | 1.00 | -0.2 | -1 | +1 |  |
| `c=aw(q2)` | 92.6 | 93.2 | 1.01 | +0.6 | +0 | +1 |  |
| `c=aw(q2+1)` | 112.8 | 112.9 | 1.00 | +0.1 | +1 | -1 |  |
| `c=aw(w6*2+1)` | 430.6 | 247.2 | 0.57 | -183.4 | -1 | -182 | WHOLE (MULS instead of the Long multiply) |


#### No destination: `Print` on a bitmap (the print routine included)

| statement | orig | port | ratio | diff | compiler | libraries | cause |
|---|---:|---:|---:|---:|---:|---:|---|
| `Locate 0,0 : Print w1` | 11558.0 | 11190.1 | 0.97 | -367.9 | -2 | -366 | lib (printlib) |
| `Locate 0,0 : Print w1+w2` | 12280.0 | 11101.1 | 0.90 | -1178.9 | +8 | -1187 | lib (printlib); WIDE +8 |
| `Locate 0,0 : Print l1` | 17520.0 | 15371.1 | 0.88 | -2148.9 | +0 | -2149 | lib (printlib) |
| `Locate 0,0 : Print l1+l2` | 17339.0 | 15299.1 | 0.88 | -2039.9 | +0 | -2040 | lib (printlib) |
| `Locate 0,0 : Print q1` | 12661.0 | 12570.1 | 0.99 | -90.9 | +0 | -91 | lib (printlib) |
| `Locate 0,0 : Print q1+q2` | 14987.0 | 14661.1 | 0.98 | -325.9 | +91 | -417 | lib; Q48 + FIT +90 |
| `Locate 0,0 : Print q1*q2` | 17676.0 | 17154.1 | 0.97 | -521.9 | +208 | -730 | lib; QMUL + FIT +208 |
| `Locate 0,0 : Print w5*w2` | 11856.0 | 10944.1 | 0.92 | -911.9 | +1 | -913 | lib (printlib) |
| `Locate 0,0 : Print w1/w2` | 7059.0 | 6918.1 | 0.98 | -140.9 | -12 | -129 | lib (printlib) |
| `Locate 0,0 : Print b1` | 6536.0 | 6749.1 | 1.03 | +213.1 | -1 | +214 | lib (printlib) |
| `Locate 0,0 : Print b1+b2` | 6920.0 | 7250.1 | 1.05 | +330.1 | +1 | +329 | lib (printlib) |
| `Locate 0,0 : Print f1` | 13352.0 | 14253.1 | 1.07 | +901.1 | -1 | +902 | lib (printlib) |
| `Locate 0,0 : Print f1+f2` | 16110.0 | 17031.1 | 1.06 | +921.1 | -2 | +923 | lib (printlib) |
| `Locate 0,0 : Print l4*q2` | 9615.0 | 9535.1 | 0.99 | -79.9 | -54 | -26 | lib; VALUE |
| `Locate 0,0 : Print 1` | 4187.0 | 4748.1 | 1.13 | +561.1 | +3 | +558 | lib (printlib) |


The `Print` rows are dominated by the print routines, which differ between
the libraries (the port's are 90 to 2100 cycles faster for a Word, Long
and Quick and 200 to 900 slower for a Byte, a Float and the constant 1:
a finding for the libraries, not for the operators). The expression's own
cost is the column "compiler": `Print w1+w2` +8 against the original
(`ext.l` twice, `add.l`), `Print q1+q2` +90 (the 48.16 sum and the
run-time choice of the form), `Print q1*q2` +208.

### 3.4 The loops of task 5.1 and the budgets

The loops task 5.1 names, original against port:

| loop of task 5.1 | here | orig | port | design.md "Cost" expected |
|---|---|---:|---:|---|
| `q3=q1+q2` | `roq.add` | 57.5 | 67.8 | +6 (16.16 add and `BVS`) |
| `q3=q1*q2` under a Quick | `roq.mul` | 434.6 | 652.1 | 394 -> about 540 |
| `NPrint w+v` | `rprint.pr_ww_add` | 12280.0 | 11101.1 | +8 |
| `x.q=(a/b)/c` | `rmixq.q_nest_div` | 7255.8 | 2327.3 | - |
| `x.f=(a/b)/c` | `rmixf.f_nest_div` | 2500.4 | 2500.4 | - |
| `If q1+q2>q3` | `rmixc.if_qq_add` | 118.6 | 218.9 | about +100 |
| `q3=q1/q2` | `roq.div` | 3819.9 | 1915.3 | 1988 -> about 1830 |
| `c=f1` under a Long | `rconv.f2l` | 224.2 | 194.9 | 230 -> about 260 |
| `f3=q1/100` | `rmixf.f_qc_div100` | 2640.6 | 2632.7 | about 500 |
| `x=l+q+p` under a Quick | `bq48.xladdqp` | - | 202.6 | 96 -> about 125 |

(`rprint.pr_ww_add` includes the print routine; with the same libraries
the port's expression code costs 8 cycles more: 12288 against 12280.)
Against the design's expectations: `q3=q1*q2` is 110 cycles above the
expected 540, `x=l+q+p` 78 above the expected 125, `c=f1` is faster than
expected (compilerlib `f2l`), and `f3=q1/100` costs 2633, not 500: under a
Float destination the top operation runs in Float (D), so the Quick is
converted first (1900) and mathffp divides.

The port's values of the four compiler benchmarks against
`tests/perf/budgets.txt` (one run, `data/perf-port-vs-budgets.txt`): 28 of
126 loops are over their budget.

| loop | measured | budget | over | statement |
|---|---:|---:|---:|---|
| `bcompilerlib.q48mod` | 1488.7 | 1451 | +38 | `7.5 Mod 2.0: SysJsr $D60A` |
| `bmath.ldiv` | 532.6 | 528 | +5 | `c=a/b` |
| `bmath.lmod` | 580.6 | 532 | +49 | `c=a MOD b` |
| `bmath.qmul` | 652.1 | 394 | +258 | `q3=q1*q2` |
| `bmath.abs` | 752.1 | 747 | +5 | `c=Abs(a)` |
| `bmath.ldivw` | 1266.2 | 1254~4 | +12 | `c=a3/b3` |
| `bmath.wmod` | 288.6 | 253 | +36 | `w3=w1 MOD w2` |
| `bmath.qmod` | 668.6 | 648 | +21 | `q3=q1 MOD q2` |
| `bmath.lqdivw` | 490.1 | 329 | +161 | `c=a4/q7` |
| `bq48.xlmulq` | 394.6 | 220 | +175 | `x=l*q` |
| `bq48.xlxmulq` | 559.0 | 224 | +335 | `x=lx*q` |
| `bq48.xladdqp` | 202.6 | 96 | +107 | `x=l+q+p` |
| `bq48.xqmodc` | 594.5 | 572 | +22 | `x=q Mod 1.5` |
| `bq48.xlmodq` | 1551.5 | 1511 | +40 | `x=l Mod q` |
| `bq48.xldivq` | 1945.5 | 1916 | +30 | `x=l/q` |
| `bq48.xqmulhaddl` | 327.1 | 294 | +33 | `x=q*0.5+l` |
| `bq48.xldivqw` | 524.5 | 494 | +30 | `x=l/qw` |
| `bq48.xqmodqw` | 310.6 | 303 | +8 | `x=q Mod qw` |
| `bq48.xlmodqw` | 360.6 | 314 | +47 | `x=l Mod qw` |
| `bq48.lxdivqw` | 631.5 | 462 | +170 | `r=lx/qw` |
| `bq48.xlqdivqw` | 616.0 | 586 | +30 | `x=(l+q)/qw` |
| `bq48.xlxmodqw` | 488.1 | 446 | +42 | `x=lx Mod qw` |
| `bq48.xqmodh` | 626.0 | 604 | +22 | `x=q Mod h` |
| `bq48.xqmodch` | 592.5 | 569 | +24 | `x=q Mod 0.75` |
| `bq48.wndivq` | 1999.0 | 1158 | +841 | `rw=n/q` |
| `bq48.lndivq` | 2003.0 | 1214 | +789 | `r=n/q` |
| `bq48.bndivq` | 1999.0 | 1158 | +841 | `rb=n/q` |
| `bq48.wwdivq` | 1901.5 | 1150 | +752 | `rw=w/q` |

Grouped by cause:

* the 48.16 code and the saturation test under a Quick destination (the
  budgets were set when the low 32 bits were enough, `P5Y_LOW`):
  `bmath.qmul`, `bq48.xlmulq`, `xlxmulq`, `xladdqp`, `xqmulhaddl`,
  `xldivq`, `xldivqw`, `xlqdivqw`;
* a division at the top under a Byte, Word or Long by `q48div` and the
  floor instead of `longdiv` on the 16.16 bits (the value changed by rule:
  rounding down, Q1): `bq48.wndivq`, `lndivq`, `bndivq`, `wwdivq`,
  `lxdivqw`, `bmath.lqdivw` (+160 to +840);
* the floor Mod of task 4.7: `bmath.lmod`, `wmod`, `qmod`,
  `bcompilerlib.q48mod`, `bq48.xqmodc`, `xlmodq`, `xqmodqw`, `xlmodqw`,
  `xlxmodqw`, `xqmodh`, `xqmodch` (+8 to +49);
* the divisor test of task 4.7: `bmath.ldiv` (+5), `ldivw` (+12);
* `bmath.abs` +5 (a library call; within two runs' spread of the budget's
  margin).

`bcmp` is within its budgets.

### 3.5 Code size

The 48.16 code is inline, so the loop bodies grow (bytes of the loop
bodies alone, the same statements):

| program | original 2.10 | port |
|---|---:|---:|
| `roq` (Quick operators) | 870 | 1472 |
| `rmixq` (mixed under a Quick) | 1076 | 2256 |
| `rof` (Float; the inline Mod) | 720 | 1080 |
| `rmixl` (mixed under a Long) | 1056 | 1246 |
| `rob`, `row`, `rol`, `rconv`, `rmixf` | 924, 792, 814, 280, 1030 | 920, 784, 826, 270, 1020 |

The whole executable of `roq`: 20712 bytes with the original, 22988 with
the port's compiler and the CD's libraries, 26484 with the port's
libraries.

## 4. The causes, ranked by impact

"Impact" is the cost per operation times how often the operation stands in
a Blitz program (a judgement, not a count of the CD's sources): the default
type of a variable is a Quick, so every `n=n+1`, every product and every
sum of untyped variables is a Quick operation.

The legend of the cause column of the tables:

| code | what the port's code does | where | cost per operation (measured) |
|---|---|---|---:|
| QMUL | a product of two Quicks in 48.16: both operands widened to a pair (`move.l/add.l/subx.l` each), compilerlib `q48mulf` (the 64-bit product of four `MULU`, sign and wide-operand tests), then the saturation test `p5sat` | `eval.c:7614` `p5bin` (ETY_Q48), `eval.c:6525` `p5sat`, `libs/compilerlib/compilerlib.c:433` | +217 (434 -> 652); a negative product +310 (routine and call 406 -> 717: one more `MULU` for the cut down) |
| Q48CHAIN | an expression of Quick class with two or more operators: every operand widened (20 cycles each), `add.l/addx.l` (16), at the end `p5sat` (36 in range) or the floor (`swap/swap/move.w/move.l`) | `eval.c:7614`, `eval.c:6623` `p5widen`, `eval.c:6525` | +119 for `q+q+q` (83 -> 202), +82 for `l+q` under a Quick |
| SAT | the saturation test `p5sat` after a 48.16 operation under a Quick: `move.l/add.l/subx.l/cmp.l/beq.s` | `eval.c:6525` | +36 in range (inside the values of QMUL, Q48CHAIN, QNEG and of the faster Q48DIV rows) |
| SAT1 | one `+`/`-` of two 16.16 values under a Quick: the 16.16 operation and `bvc.s` around the saturation (`P5Y_SAT`) | `eval.c:7713`, `eval.c:8342` `p5satmark` | +10 (57.5 -> 67.7; `n=n+1` 55 -> 65) |
| QNEG | a minus sign of a Quick in 48.16 (`neg.l/negx.l` on the widened pair), then `p5sat` | `eval.c:7857` `p5neg` | +64 (39 -> 103) |
| QCMP48 | a comparison with a Quick-class operation as operand: both sides as 48.16 pairs, `sub.l/subx.l/tst.l` | `eval.c:7684` (ETY_EXACT) | +100 (`If q1+q2>q4` 118 -> 219) |
| KCMP | the whole constant of a comparison with a Quick or a Float is loaded as a Word and converted at run time: a Quick `move.w #k,d1 / swap d1 / clr.w d1`, a Float `move.w #k,d1 / ext.l d1 / jsr SPFlt(a6)` | `eval.c:8018` `p5binapply` (ETY_COMPARE takes the operand types as they are; guess: the constant is not applied in the compared type as `p5exactconst` does for ETY_EXACT) | Quick +4 to +6; Float +115 (`f=0`, `f>0`) to +418 (`f>5`: 359 -> 777) |
| QMOD | the exact Mod of two Quicks (inline: whole divisor at run time one `DIVU`, else compilerlib `q16mod`) | `eval.c:7406` `p5qmod`, `compilerlib.c:978` | +390 (278 -> 668); the original computes the Mod of the whole parts only (another value with a fraction; `q Mod 0.75` is a division by zero there) |
| FLOORMOD | modlib's Word/Byte Mod: the floor fix-up (`tst/beq/move.w/eor.w/bpl`) and `move.l d2,-(sp)` / `move.l (sp)+,d2` around it (GCC's code of `mod_w`, -Os) | `libs/acidlibs/modlib.c:62` | +40 (247 -> 288); 28 of it are the saved d2 and the test order |
| QSH | a shift of a Quick inside an expression in 48.16: a loop of `lsl.l #1,d0 / roxl.l #1,d1 / dbf` | `eval.c:7551` `p5shiftop` | +110 (`l=q LSL 2`), +159 (`q LSL 2+q2` with the chain) |
| MIXMUL | under a Long, Word or Byte a product with a Quick by compilerlib `mixmult` / `qqmult` (the exact floor of the product, #1178) | `eval.c:8220` `p5mixfloor` | `l*q` +90, `q*q` +110 under a Long; +61 under a Word; a Word or a whole Quick factor is faster than the original (-60 to -230) |
| QBIT | the result of a bit operator on a Quick is whole: `clr.w d0` | (rule "Bit operators take whole operands") | +4 |
| DTEST | `tst.l Dn / bne.s / divu.w Dn,Dn` before `longdiv`, `quickdiv`, `lqdiv`, Mod Long and Mod Float with a divisor that is not a constant (task 4.7, `b75b29694`; D1/D7). A constant divisor that is not 0 has no test since `5af706d85` (seen in the bodies of `l1/10`, `l1/2`, `l1 MOD 10`) | `eval.c:2906` `divtrap` | +14 (2.6 % of a Long division of 532; estimated from the instruction times: `tst.l` 4, `bne.s` taken 10) |
| WIDE | a whole operation one step wider than its operands where the value is used in full (a comparison, no destination): `ext.l` twice and `add.l` instead of `add.w` and one `ext.l` | `eval.c:7614` | +2 to +9 (`If w1+w2>w5` +8.7, `Print w+v` +8); a Word quotient compared +26 (`bvc/neg/ext.l`, `cmp.l`) |

Where the port is faster (no decision needed, listed for the whole picture):

| code | what | gain |
|---|---|---:|
| LIBMUL, LIBDIV | the port's `lmultlib` / `ldivlib` (libs-performance) | Long `*` 383 -> 284 (0.74), `/` 2659 -> 532 (0.20), `Mod` 3115 -> 581 (0.19) |
| Q48DIV | a Quick quotient by compilerlib `q48div`/`q48divw` or the inline whole-divisor `DIVU`s instead of `quickdiv`'s 48-step bit loop | `q/q` 3820 -> 1915 (0.50); `q=w/w` 3709 -> 1200 (0.32) |
| NDIV, WMUL, NMULF | a 16.16 value divided by a whole constant, times a Word or a whole constant, times a constant below 1: inline `DIVU`/`MULU` (`eval.c:7081` `p5fastmark`) | `q/2` 3702 -> 376 (0.10), `q*2` 423 -> 269 (0.64), `q*0.5` 423 -> 212 (0.50) |
| WHOLE | an operation of whole operands under a Quick or Float destination computed as a whole number and converted once (the original converts every operand first and calls `quickmult` or mathffp) | `q=w*w` 447 -> 97 (0.22), `n=w1*3` 430 -> 89 (0.21), `f=w+w` 898 -> 296 (0.33) |
| F2Q, F2L | compilerlib `f2q` / `f2l` instead of `fltoqu` (two `SPFix`, `SPFlt`, `SPSub`, `SPMul`) and `SPFix` | `q=f` 1764 -> 178 (0.10), `l=f` 224 -> 195 (0.87) |
| FMOD | the exact inline Float Mod (`eval.c:6813` `p5fmod`) | 3766 -> 563 (0.15) |
| NARROW | a comparison as a value, `LSR` of a Word or Byte in the own width | `c=w1<w2` 68 -> 57, `w LSR 3` 51 -> 45 |
| CONSTQ | a constant with a point that is exact in 16.16 read as a Quick, not a Float | `l=w*0.5` 996 -> 325 (0.33) |
| inline Int, lib Frac | `Int` of a Quick inline, the port's `Frac` | `Int` 192 -> 63, `Frac` 3718 -> 62 |

Not a cause:

* **The typing pass against the operate path.** The same-type whole
  operations (Byte, Word, Long `+ - *`, the Byte and Word `/`, `LSL`,
  `ASR`, the bit operators, the comparisons of `If`) are the original's
  instruction sequences and cost the same within 2 cycles (the tables of
  section 3.1; the exceptions are named there: NARROW, FLOORMOD, DTEST and
  the libraries); the pass adds no code of its own. All differences come from the rules (48.16, the
  saturation, the wider whole step, the divisor test) or from the
  libraries.
* **-Os against the speed profile.** The routines the Quick operations
  call (`q48mul`, `q48div`, `q16mod`, `mixmult`, `qqmult`, `f2q`, `f2l`)
  are assembler blocks of compilerlib, embedded in blitz2 (the column
  "compiler" of the tables: the port's compiler with the CD's libraries
  gives the same values). Of the C libraries an operator calls, `lmultlib`
  and `ldivlib` are 1.3 to 5 times faster than the original's, `^`
  (mathtranslib) is equal within 0.6 %, and only modlib's Word Mod is
  slower (FLOORMOD: 28 of its 40 cycles are GCC's register save and test
  order, which an assembler routine removes; whether the speed profile
  alone would remove them was not tried).
* **1.95 against 2.10.** Both originals write the same instructions for
  every loop of the benchmark (the loop bodies of the eleven programs and
  of bmath compared: no difference) and run with the same libraries of the CD, so
  their cycles are the same (the largest difference of the two columns in
  `data/cycles.tsv` is within the run-to-run spread). The tables show 2.10.

### The hottest differences side by side

`q3=q1*q2` (QMUL), the original's 4 instructions against the port's 21:

```
original (434 cycles)              port (652 cycles)
move.l  q1,d0                      move.l  q1,d0
move.l  q2,d1                      move.l  q2,d1
jsr     quickmult                  move.l  d1,d2
move.l  d0,q3                      move.l  d0,d1
                                   add.l   d1,d1          ; widen q1 to d1:d0
                                   subx.l  d1,d1
                                   move.l  d2,d3
                                   add.l   d3,d3          ; widen q2 to d3:d2
                                   subx.l  d3,d3
                                   jsr     q48mulf        ; compilerlib
                                   move.l  d0,d2          ; p5sat
                                   add.l   d2,d2
                                   subx.l  d2,d2
                                   cmp.l   d1,d2
                                   beq.s   done
                                   move.l  d1,d0
                                   add.l   d0,d0
                                   subx.l  d0,d0
                                   not.l   d0
                                   bchg    #31,d0
                             done: move.l  d0,q3
```

The parts (measured with inline assembler, `data/rcand.out`; the same
operands as immediates): the original's `quickmult` with its `jsr` 386
cycles; the port's widening, `q48mulf` and saturation test 603. Of the
difference of 217 the widening is 44 and the saturation test 36 (from the
instruction times), and
`q48mulf`/`q48mul` cost about 137 more than `quickmult` (sign tests of
both pairs, the wide-operand test, the 64-bit sum of the four products,
`movem` of three registers). With a negative factor the original's
routine takes 406, the port's sequence 717.

`q3=q1+q2+q1` (Q48CHAIN), 83 against 202 cycles:

```
original                           port
move.l  q1,d0                      move.l  q1,d0
move.l  q2,d1                      move.l  q2,d1
add.l   d1,d0                      move.l  d1,d2
move.l  q1,d1                      move.l  d0,d1
add.l   d1,d0                      add.l   d1,d1
move.l  d0,q3                      subx.l  d1,d1
                                   move.l  d2,d3
                                   add.l   d3,d3
                                   subx.l  d3,d3
                                   add.l   d2,d0
                                   addx.l  d3,d1
                                   move.l  q1,d2
                                   move.l  d2,d3
                                   add.l   d3,d3
                                   subx.l  d3,d3
                                   add.l   d2,d0
                                   addx.l  d3,d1
                                   (p5sat: 5 instructions in range)
                                   move.l  d0,q3
```

`q3=-q1` (QNEG), 39 against 103 cycles:

```
original                           port
move.l  q1,d0                      move.l  q1,d0
neg.l   d0                         move.l  d0,d1
move.l  d0,q3                      add.l   d1,d1
                                   subx.l  d1,d1
                                   neg.l   d0
                                   negx.l  d1
                                   (p5sat)
                                   move.l  d0,q3
```

`If f1>5 Then c=1` (KCMP), 359 against 777 cycles:

```
original                           port
move.l  f1,d0                      move.l  f1,d0
move.l  #$A0000043,d1              move.w  #5,d1
movea.l ffpbase,a6                 ext.l   d1
jsr     SPCmp(a6)                  movem.l d0,-(sp)
sgt     d0                         movea.l ffpbase,a6
...                                move.l  d1,d0
                                   move.l  d2,d1
                                   jsr     SPFlt(a6)      ; 5 as a Float, every pass
                                   move.l  d0,d1
                                   movem.l (sp)+,d0
                                   jsr     SPCmp(a6)
                                   sgt     d0
                                   ...
```

`n=n+1` (SAT1; `n` default-typed, a Quick), 55 against 65 cycles:

```
original                           port
move.l  n,d0                       move.l  n,d0
move.l  #$10000,d1                 move.l  #$10000,d1
add.l   d1,d0                      add.l   d1,d0
move.l  d0,n                       bvc.s   done           ; 10 cycles taken
                                   add.l   d0,d0
                                   subx.l  d0,d0
                                   bchg    #31,d0
                             done: move.l  d0,n
```

## 5. Improvement options

Each option with its expected gain (measured where a candidate sequence
was run as inline assembler in the same harness, `bench/rcand.bas`,
`data/rcand.out`; estimated from the 68000 cycle tables otherwise), its
risk and its effort. No option changes a value of the rules unless it says
so. Every option changes compiled executables (PREV_INTENDED lists, rule 3
of CLAUDE.md) and, where named, library files.

| # | option | removes | gain | kind |
|---|---|---|---|---|
| A | fold the constant of a comparison into the compared type | KCMP | Float: -115 to -418 per comparison (777 -> 359: the original's code); Quick: -4 to -6 | estimated (the target is the original's measured code) |
| B | a 16.16 product routine with the saturation inside (`d0*d1` -> saturated Quick, cut down; no widening, no pair) | most of QMUL | -140 (652 -> about 512; 1.18 of the original); negative product -208 | measured candidate (`mul_cand` 462 against `mul_now` 603; negative 509 against 717) |
| C | a minus sign of a 16.16 value under a Quick as `neg.l / bvc.s / subq.l #1` | QNEG | -53 (103 -> about 50) | measured candidate (`neg_bvc` 17 against `neg_now` 70) |
| D | a 16.16 fast path with an overflow test and the 48.16 code as its fallback, for `+ -` chains (then also unary minus, `ASL`, and products through B's overflow flag) | most of Q48CHAIN, QCMP48, QSH | `q+q+q` -94 (202 -> about 108); `If q1+q2>q4` about -90; `q*q+q` about -150 (with B) | measured candidate for the sum (`add3_bvs` 42 against `add3_now` 136); the rest estimated |
| E | modlib's Word/Byte Mod as an assembler routine without the saved d2 (`eor.w d0,d1 / bpl` and back) | 28 of the 40 of FLOORMOD | -28 (288 -> about 260) | measured candidate (`wmod_cand` 214 against `wmod_now` 242, the original 202) |
| F | a direct Quick -> Float conversion (normalise and round the 32 bits; no mathffp call) in place of `qutofl`'s `SPFlt`, `SPDiv`, `SPFlt`, `SPAdd`; the same for the 48.16 -> Float conversion (`p5q48tof`) | nothing the change added (the original costs the same 1908) | -1600 per conversion (1866 -> 190 to 270 for the routine): `f=q` 1898 -> about 300, `f=q1+q2` 3822 -> about 620, `If f<q` 1997 -> about 400 | measured candidate (`q2f_cand`), the same bits as `qutofl` for 12 sample values, not proven for all |
| G | a constant factor of 1 or more with a fraction (`q*1.5`) inline: the WMUL and NMULF parts added (four `MULU` with immediates, no sign test of the constant) | QMUL for a constant factor | about -250 (647 -> about 400) | estimated |
| H | the rule: `+` and `-` of Quicks wrap as in the original instead of saturating | SAT1 | -10 per Quick `+`/`-` (the original's cost) | measured (it is the original's code) |
| I | the divisor test inside `ldivlib`/`quickdiv` instead of before the call | DTEST | -14 per division by a variable (2.6 %) | estimated |

Notes per option:

**A. Constants of comparisons.** Risk: none for the value (the conversion
of a whole constant is exact; the fold is `SPFlt`'s result). Effort:
small, one place in the typing pass's code generation (`p5binapply`, the
ETY_COMPARE operands; arithmetic already folds: `f1*2` costs the same as
the original). This is the only difference of the Float column and looks
like an oversight, not a consequence of a rule.

**B. Product routine.** A new compilerlib routine (the 4 `MULU` of
`quickmult`, the low word of `x0*y0` kept for the cut down of a negative
product, carry tests instead of a 64-bit sum, the saturation at its end);
used where both factors are 16.16 values and the product is converted to a
Quick (`p5satmark`'s condition, for `*`). The candidate's values were
checked for twelve operand pairs (products in range, saturated both ways,
negative with and without cut bits; `data/rcand.out`). Risk: the value
must equal `q48mulf` + `p5sat` for every pair: a host test against
`exprarith_q48` settles it (the routine's inputs are 2 x 32 bits; random
and edge cases, as compilerlib's existing tests). Effort: medium (routine,
libtest, the pass's path, budgets). What stays: +78 against the original
(1.18), the price of the overflow detection and the cut down.

**C. Negation.** `-q` overflows only for -32768.0; `neg.l` sets V exactly
then. Risk: none. Effort: small (`p5neg`, a `P5Y_SAT`-like path for a
unary minus at the top; inside a chain it is part of D).

**D. Fast path with fallback.** The design's "Optimizations" already names
it ("16.16 with an overflow test"; "the user's 64-bit pair with the fast
path upper part = sign extension") but only the single `+`/`-` at the top
has it (`P5Y_SAT`). For a chain the 16.16 code runs with a `bvs` after
each `+`/`-` to one fallback label, where today's 48.16 code computes the
whole expression again from its operands (the exact intermediates the
design asks for: `q*q-q*q` may come back into range, so the fallback must
restart, not continue). Cost in range: about 21 cycles per `+`/`-`
(the operation and a `bvs.w` not taken) instead of about 68 (measured:
two operators 42 against 136). Risk: the code of a Quick expression is
there twice (measured today: the loop bodies of the Quick program grew
from 870 to 1472 bytes, +69 %, with the 48.16 code alone; a fallback
adds about the original's 16.16 size to it); the operands must be
readable twice (a function call or an array element with a side effect as
operand needs its value kept, or the expression stays on today's path).
Effort: large (a second code path per expression in the pass, its
tests); the gain is the largest of all options for programs that compute
in Quicks.

**E. Word Mod.** Risk: none for the value (the same floor rule); modlib.obj
and the variants change. Effort: small. The remaining +12 are the floor
rule itself (Q2).

**F. Quick -> Float.** The largest single cost of the whole table and not
a regression: the original pays the same. Every Float operation with a
Quick operand pays it once per Quick operand (`f3=q1+q2` 3822 cycles, of
which the addition is 300). Precedent: `f2q` (compilerlib) replaced
`fltoqu` at 1764 -> 178 in task 4.2. Risk: **the value**. `qutofl` adds
`float(whole part)` and `float(fraction)/65536` with mathffp; whether a
direct rounding gives the same 24-bit mantissa for all 2^32 inputs
depends on `SPAdd`'s rounding. The candidate rounds to nearest (half up)
and gave the same bits for the twelve values tried, among them
`$01FFFFFF` (rounded up into the next exponent), `$01FFFFFE`, `$12345678`
and `$7FFFFFFF`; an exhaustive or stratified comparison in the emulator
(or against the FFP model of the fold) is needed before it can be called
value-identical. If it is not identical for some inputs, it is a
deliberate value change of the last mantissa bit (a decision). The token
`$D300` and its register contract (d1 free; a0/a1 kept, RIMiscLib calls
it) can stay; floatquicklib's form is the user's decision of 2026-11-15
("in the original's form"), which this option would replace: named here
as a conflict to decide, not resolved. Effort: medium.

**G. Constant factor.** Risk: none for the value if the inline code is the
exact 48.16 product (it is `x*c` with `c` a 32-bit constant: `x*hi(c)`
shifted plus `x*lo(c) >> 16`, the cut down from the low words). Effort:
medium (`p5fastmark`, `p5fast`). With B in place B's routine already
brings this case to about 512; G is then worth about 110 more.

**H. Wrap instead of saturation for `+ -`.** The only way to the
original's 57 cycles: measured, `bvs` to an out-of-line fix-up is not
cheaper than the `bvc.s` in place (20.2 against 20.0 cycles for add and
branch: the `bvs` to a far label is a word branch, 12 cycles when not
taken; a short one would save 2).
It contradicts the conversion rule "a 48.16 or Float value saturates"
(Q4 "±unendlich, gesättigt (Recommended)", design.md rule table) and the
symmetry with `*` and `/`; it would be a new decision. Not recommended by
this analysis: 10 cycles are 18 % of the smallest statement but 3 to 5 %
of a loop iteration that also branches (`For`/`Next` alone: 126).
(`TRAPV`, 4 cycles when not taken, would need a trap handler that finds
the register of the preceding instruction: not compatible with the
runtime error traps, not proposed.)

**I. Divisor test in the library.** The port's `ldivlib` could trap on a
divisor 0 itself (it tests it anyway), but the port's libraries also run
under the original compiler (the corpus configuration `orig-clib`), where
a division by 0 must keep the original's value: the test would need an
entry of its own. Gain 2.6 % of a division. Not recommended.

Not improvable without a rule change (the cost is the rule): QMOD (the
exact Mod; the whole-divisor path costs 311 against the original's 278,
the fraction path 668), MIXMUL under a Long (the exact product where the
original multiplies the whole parts), QBIT (+4), WIDE (+2 to +9; a range
analysis could prove some sums narrow, effort out of proportion).

## 6. What the coordinator and the user must decide

1. **Which options to implement** (the report's order of gain per effort:
   A, C, E small and safe; B medium; D large; F medium with a value
   question; G only without B or after it).
2. **F: is a direct Quick -> Float conversion wanted**, and if its last
   mantissa bit differs from `qutofl` for some inputs, is that accepted
   (D-003 "functional compatibility") or must it be bit-identical? It
   replaces the form of floatquicklib decided on 2026-11-15.
3. **H: saturation of `+ -`** stays (this report's assumption; Q4), or is
   the wrap of the original wanted for speed? Without H every Quick `+`/`-`
   keeps +10 cycles.
4. **Task 5.1's budgets.** With the port as it is, 28 loops of the four
   compiler benchmarks are over their budget (`data/perf-port-vs-budgets.txt`;
   list in section 3.4). Either raise them now to the measured values
   (Q16 "Annehmen, optimieren") and tighten them with each option, or
   implement A to C (and B) first and set the budgets once. The loops task
   5.1 asks to add are in `bench/` here in generated form (`roq.add`,
   `roq.mul`, `rprint.pr_ww_add`, `rmixq.q_nest_div`, `rmixf.f_nest_div`);
   their values are in section 3.4.
5. **D's code size**: a second code path per Quick expression; acceptable
   or only for expressions of a bounded size?

## 7. Limits of this measurement

* One operand set per loop (in range, positive unless named): `MULU` and
  `DIVU` times depend on the operand bits (38 + 2 per set bit for `MULU`),
  the division loops of the libraries on the magnitudes. Other values move
  the absolute numbers, not the ranking; a negative Quick product is the
  one case measured separately (the port pays one more `MULU` there).
* The value of a loop includes the loads of its operands and the store of
  its result (a same-type assignment costs 24 to 33 cycles), so the ratio
  of a cheap operation understates the difference of the operation itself.
* The `Print` rows include the print routine (4,000 to 17,000 cycles) and
  compare different libraries; the expression's own cost there is the
  column "compiler".
* The candidates of section 5 were run as inline assembler with
  immediate operands (two runs, `data/rcand.tsv`); they show the cost of the sequence, not of a
  finished implementation (register allocation of the pass, the routine's
  final form).
* The original's `bq48` cannot be measured: its `x=q Mod h` with h=0.75
  divides by zero in the original (the Mod of the whole parts) and the
  program stops with a software error; the port's values of `bq48` and
  `bcompilerlib` are in `data/perf-port-vs-budgets.txt`.

## 8. Files

In this directory (`reports/review2/`); the scripts and the runs stayed local
(`~/.local/share/bb2-c-work/review2/`, disposable):

* `review2-operator-speed.md`: this report.
* `data/cycles.tsv`: every loop, its statement, the mean cycles of the four
  configurations (`ref195`, `cd210`, `port`, `portcdlibs`) and the largest
  spread between the two runs.
* `data/rcand.tsv`, `data/rcand.out`: the candidate sequences (two runs;
  `minus_loads`: the sequence without the loads of its immediates) and the
  values the candidate routines returned.
* `data/perf-port-vs-budgets.txt`: `results perf --budgets` of the port's
  bmath, bq48, bcmp and bcompilerlib.
* `bench/*.bas`, `bench/index.tsv`: the benchmark programs and their loops.
* `data/causes.tsv`: the cause attribution per loop. Local only: `gen/`, the
  throw-away scripts (generator, pass files, table and loop-body extraction).
* Local only: `exe/r1`, `exe/r2`, the kept runs with the executables of every
  configuration (the directories `vol/out` of each run; disposable after the review).
