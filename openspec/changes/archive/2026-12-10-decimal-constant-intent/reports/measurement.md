# Measurement for #1321 and #1325

Base: main = da9a12c81. Compilers: the port (cell `port,clib`), blitz2 1.95
(built from `blitz2.s`, cell `orig195,cd`), the CD's blitz2 2.10
(`orig210,cd`). Emulator: A1200. Date: 2026-12-09.

## Summary

* **#1321.** Port, 1.95 and 2.10 accept every form and give the low 32 bits
  wherever a whole value is wanted (Long, Word, Byte destination, `#c=`,
  `CNIF`, `Dc.l`, the `Dcb` count, an inline-assembler operand, `~E~`,
  `NPrint`, an array index). Decimal, `$`, `%` and `#` constants behave the
  same today. 1.95 and 2.10 agree in all 322 value probes and all compile
  results.
* The port differs from the originals in two places: under a Float
  destination and beside a Float the originals compute the calculation in
  Float (`f.f=2147483647+1` is +2147483648, `f.f=65536*65536` 4294967296,
  `f.f=100000*100000` 1E10; the port: -2147483648, 0, 1410065408), and
  beside a Quick the originals give 0 for `q*(E)` where the port multiplies
  the wrapped Long.
* **No CD source is affected by any option.** An instrumented compiler that
  refuses every `+ - *` calculation of whole constants beyond the Long
  range changed none of the 724 CD results, neither for decimal
  calculations nor for calculations with a `$` or `%` constant.
* In the project's own tests, option 1 changes 9 sources, option 2 19, the
  "Numeric Over Flow everywhere" choice 25; all are tests written to pin
  this behaviour (expression-matrix cells `100000 * 100000`, `const-eval`,
  `const-eval-overflow`, `compiler-quick-cmp-whole-const`).
* **#1325.** The originals refuse every probe (260 x "Numeric Over Flow"),
  so the behaviour exists only in the port. Measured: the Float decides the
  value of a lone literal in the constant evaluations (`#c=`, `Dcb.l`,
  `MOVE.l #`, `~E~`), in `Case`, and under a Long, Word or Byte destination
  (`l.l=16777217.0` is 16777218). The comparisons of #1298 beside a Long
  variable and everything beside a Quick already take the written value.
  The prototype changes one test source (`#c=2147483646.0`, now refused by a
  spec scenario) and no CD result.
* The decisions a fix needs are listed at the end with the spec conflicts.
  The main ones: the scope option, what a whole destination gets, how a
  mixed `$`/decimal calculation counts, whether a `#` constant can carry
  such a value, and for #1325 whether destinations are in scope.

## Method

Draft tests of the BASIC test model in a throwaway worktree
(`.claude/worktrees/m1321`, removed). Each probe is one expression in one
consumer:

* Compile results: every probe as a data source of its own
  (`basic-compile`), 650 probes, compiled by port, 1.95 and 2.10
  (`drafts/e3/`).
* Values: the probes that compile, as checks against a sentinel, the actual
  value read from the report; `NPrint` from the program's output
  (`drafts/v3/`).
* Run-time error checking and overflow checking on: one case per probe for
  the destinations and the array index, port and 1.95 (`drafts/v6/`).
* Extra cases: `drafts/s/` (beside a Float, conditions, quotients, the Long
  limits of #1325).

Not measured: 2.10 with run-time error checking (1.95 only); an array or
field size; a calculation beyond 2^47.

Probe artefacts, not findings: `Dc.l (65536*65536)/2` and `MOVE.l
#-(16777217.0),d0` are refused as addressing modes (the bracket), so the
quotient is written `65536*65536/2`.

## A. #1321: a whole constant calculation beyond the Long range

One value: all three compilers agree. Two values: `1.95 and 2.10 / port`.
Quick and Float results are shown as their values. `Garbage` is "Garbage at
End of Line".

| E | q<E (q=1) | q=E (q=0) | l<E (l=1) | r.l=q*(E) (q=0.25) | l.l=E | w.w=E | b.b=E | q.q=E | f.f=E | NPrint E | #c=E | CNIF E>0 / E<0 | Dc.l E | Dcb.b (E)/2^28+16,1 (count) | MOVE.l #E,d0 | r.l=~E~ | Data.l E |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `2147483648` | 0 / 1 | 0 | 0 | 0 / 536870912 | -2147483648 | 0 | 0 | 0 | -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | -2147483648 |
| `2147483648+0` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `2147483647+1` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | 2147483648 / -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `65536*65536` | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 4294967296 / 0 | 0 | 0 | 0 | 0 | 16 | 0 | 0 | Garbage |
| `-2147483648-1` | 1 | 0 | 1 | 0 / 536870911 | 2147483647 | -1 | -1 | -1 | 2147483648 | 2147483647 | 2147483647 | 1 | 2147483647 | 24 | 2147483647 | 2147483647 | Garbage |
| `4294967295+1` | 0 | 0 / 1 | 0 | 0 | 0 | 0 | 0 | 0.99998 / 0 | 0 | 0 | 0 | 0 | 0 | 16 | 0 | 0 | Garbage |
| `100000*100000` | 1 | 0 | 1 | 0 / 352516352 | 1410065408 | -7168 | 0 | -7168 | 10000000000 / 1410065408 | 1410065408 | 1410065408 | 1 | 1410065408 | 22 | 1410065408 | 1410065408 | Garbage |
| `3000000000+0` | 0 | 0 | 0 | 0 / -323741824 | -1294967296 | 24064 | 0 | 24064 | -1294967296 | -1294967296 | -1294967296 | -1 | -1294967296 | 12 | -1294967296 | -1294967296 | Garbage |
| `65536*65536/2` | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2147483648 / 0 | 0 | 0 | 0 | 0 | 16 | 0 | 0 | Garbage |
| `#k1+1 (#k1=2147483647)` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | 2147483648 / -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `#k2+#one1 (2147483647, 1)` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | 2147483648 / -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `#kd (#kd=2147483647+1)` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `#kl (#kl=2147483648)` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `$80000000` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | -2147483648 |
| `$7FFFFFFF+1` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | 2147483648 / -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `$80000000+0` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `%1…1 (31 ones)+1` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | 2147483648 / -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `#kh (#kh=$7FFFFFFF+1)` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `#kx+1 (#kx=$7FFFFFFF)` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | 2147483648 / -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |
| `$7FFFFFFF+#one` | 0 | 0 | 0 | 0 / -536870912 | -2147483648 | 0 | 0 | 0 | 2147483648 / -2147483648 | -2147483648 | -2147483648 | -1 | -2147483648 | 8 | -2147483648 | -2147483648 | Garbage |

Notes on the columns:

* `Dcb` count: the distance of the labels around `Dcb.b (E)/268435456+16,1`,
  rounded up to an even number by the probe. 8 is the wrapped value
  (-2147483648), an exact 2147483648 would give 24.
* `Data.l` takes a literal only: a calculation and a `#` constant are
  "Garbage at End of Line" in all three compilers, so `Data` is not a
  consumer of a constant calculation.
* `q<2147483648` (the lone literal, first row) is the fix of #1318.

More consumers (`drafts/s/m1321-float-sib*.test.bas`):

| Expression | 1.95 | port |
|---|---|---|
| `If f<2147483647+1` (f=1) | true | false |
| `If f<65536*65536` (f=1) | true | false |
| `If f<2147483648` (f=1) | false | false |
| `g.f=f*(65536*65536)` (f=0.5) | 2147483648 | 0 |
| `If 65536*65536 Then` | false | false |
| `If 2147483647+1 Then` | true | true |
| `r.l=65536*65536/2` | 0 | 0 |
| `r.l=(2147483647+1)/2` | -1073741824 | -1073741824 |
| `r.l=(2147483647+1) LSR 1` | 1073741824 | 1073741824 |
| `r.l=l+(2147483647+1)` (l=1) | -2147483647 | -2147483647 |
| `If l<2147483647+1` (l=1) | false | false |
| `Str$(2147483647+1)` | "-2147483648" | "-2147483648" |

With run-time error checking and overflow checking on (port and 1.95 agree
in every probe run: `2147483648`, `2147483648+0`, `2147483647+1`,
`65536*65536`, `-2147483648-1`, `$7FFFFFFF+1`, `100000*100000`):

| Consumer | Result |
|---|---|
| `w.w=E`, `b.b=E`, `q.q=E` | run-time "OverFlow Error" where the wrapped Long does not fit (not for `65536*65536`, which is 0) |
| `l.l=E`, `f.f=E`, `q<E`, `r.l=q*(E)` | as without checking |
| `ar(E+8)` | "Array Subscript out of Range": the index is the wrapped Long (`65536*65536`: element 8). Without checking the store goes outside the array (the first run halted the CPU there) |

Findings:

1. Nothing is refused. Every decimal, `$`, `%` and `#` form compiles in all
   three compilers.
2. For a whole consumer the port gives exactly the originals' value, the
   low 32 bits.
3. Under a Float destination and beside a Float the originals compute in
   Float (their type so far), so a sum or product of literals inside the
   Long range is exact there. A literal from 2^31 on wraps when the
   originals read it (`2147483648+0`, `4294967295+1`, `3000000000+0`). The
   port's values are the operand-only typing of #1235; the tests
   `compiler-expr-1235-df-*`, `-pf-*` declare the originals' 1E10 for
   `100000 * 100000` as a deviation.
4. Beside a Quick the port and the originals differ already
   (`r.l=q*(E)`: the originals 0).
5. A `#` constant is a 32-bit value (`fetchconst`, eval.c:3361;
   `l->pc = evalconst2`, compile.c:1427). `#kd=2147483647+1` is
   -2147483648 when it is defined and nothing later can know the sum.

### Where the wrap comes from (file:line on main)

| Place | What it does |
|---|---|
| exprtyping.c:380 (`cv_node`, `ETN_CONST`) | a whole literal's value is cut to 32 bits; its written value stays in `q` (`qset`) |
| exprtyping.c:484 (`cv_node`) | a whole `+ - * / Mod` is wrapped to its class (`cv_wrap`); :397 the unary minus |
| exprtyping.c:2366 (`cls_node`) | a whole operation of two Longs is a Long |
| exprtyping.c:2150 (`cls_big`), :2217 | only a literal (also under minus signs) beyond the Long range is a 48.16 constant beside a Quick; a sum is a `BIN` node and stays a Long. This is why `q<2147483648` is true and `q<2147483648+0` is not |
| eval.c:5671 (`p5exactconst`) | the 48.16 comparison is chosen from the constant's value, which is already wrapped for a calculation |
| eval.c:8250 (`p5constresult`) | a constant evaluation takes the Long as it is |
| eval.c:3261, :3281 (`litpattern`), :3362 (`fetchconst`), :5393, :8881 (`p5pattern`); libcall.c:581, :1647 (`evalconstpat`); compile.c:1428; parse.c:1188 | the existing `$`/`%` tracking of the warning `quickwrap`. `p5pattern` and `evalconstpat` call a calculation a pattern only when **all** its constants are `$`, `%` or pattern `#` constants; a mixed one counts as decimal |

## B. #1325: a whole value with a point that the 24-bit Float cannot hold

1.95 and 2.10 refuse every probe of the table: 260 with "Numeric Over Flow"
(their reader refuses a whole part from 8388608 on), also
`#p1=16777217.0`, and the 9 `Dc.l` probes with "Syntax Error". So the
table is the port alone. W is the written value, F the Float's value
(16777217.0 reads as 16777218, the issue text says 16777216; 100000001.0 as
100000000; 33554435.0 as 33554436; 2147483647.0 as 2147483648). `ICE` is
"Illegal Constant Expression", `NOF` "Numeric Over Flow", `Syntax` "Syntax
Error".

| E | #c=E | Dcb.l 1,E | MOVE.l #E,d0 | ~E~ | CNIF E=W | Dc.l E | Data.l E | l=E (l=W) | l=E (l=F) | l<>E (l=W) | l<E (l=min(W,F)) | l>E (l=max(W,F)) | Case E (l=W) | Case E (l=F) | l*q=E (l=W,q=1) | r.l=q+E (q=.5) | r.l=l+E (l=1) | l.l=E | w.w=E | b.b=E | q.q=E | f.f=E | NPrint E |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `16777217.0` | 16777218 | 16777218 | 16777218 | 16777218 | ICE | Syntax | Bad Data | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 1 | 16777217 | 16777218 | 16777218 | 2 | 2 | 32767.99998 | 16777218 | 1.677721E+7 |
| `-16777217.0` | -16777218 | -16777218 | -16777218 | -16777218 | ICE | Syntax | Bad Data | 1 | 0 | 0 | 1 | 0 | 0 | 1 | 1 | -16777217 | -16777218 | -16777218 | -2 | -2 | -32768 | -16777218 | -1.677721E+7 |
| `-(16777217.0)` | -16777218 | -16777218 | (n/a) | -16777218 | ICE | Syntax | Bad Data | 1 | 0 | 0 | 1 | 0 | 0 | 1 | 1 | -16777217 | -16777218 | -16777218 | -2 | -2 | -32768 | -16777218 | -1.677721E+7 |
| `100000001.0` | 100000000 | 100000000 | 100000000 | 100000000 | ICE | Syntax | Bad Data | 1 | 0 | 0 | 1 | 0 | 0 | 1 | 1 | 100000001 | 100000000 | 100000000 | -7936 | 0 | 32767.99998 | 100000000 | 1E+8 |
| `33554435.0` | 33554436 | 33554436 | 33554436 | 33554436 | ICE | Syntax | Bad Data | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 1 | 33554435 | 33554436 | 33554436 | 4 | 4 | 32767.99998 | 33554436 | 3.355443E+7 |
| `2147483647.0` | NOF | NOF | NOF | NOF | ICE | Syntax | Bad Data | 1 | 0 | 0 | 0 | 0 | 1 | 0 | 1 | 2147483647 | -2147483648 | -2147483648 | 0 | 0 | 32767.99998 | 2147483648 | 2.147483E+9 |
| `#p1 (#p1=16777217.0)` | 16777218 | 16777218 | 16777218 | 16777218 | 2 | Syntax | Garbage | 0 | 1 | 1 | 1 | 0 | 0 | 1 | 0 | 16777218 | 16777219 | 16777218 | 2 | 2 | 2 | 16777218 | 16777218 |
| `16777217.0+0` | ICE | ICE | ICE | ICE | ICE | Syntax | Bad Data | 1 | 1 | 0 | 0 | 0 | 1 | 1 | 1 | 16777217 | 16777218 | 16777217 | 2 | 2 | 32767.99998 | 16777218 | 1.677721E+7 |
| `16777216.0+1` | ICE | ICE | ICE | ICE | ICE | Syntax | Bad Data | 1 | 1 | 0 | 0 | 0 | 1 | 1 | 1 | 16777217 | 16777216 | 16777217 | 2 | 2 | 32767.99998 | 16777218 | 1.677721E+7 |
| `16777217.0*1` | ICE | ICE | ICE | ICE | ICE | Syntax | Bad Data | 1 | 1 | 0 | 0 | 0 | 1 | 1 | 1 | 16777218 | 16777218 | 16777217 | 2 | 2 | 32767.99998 | 16777218 | 1.677721E+7 |

With overflow checking on: `w.w=E`, `b.b=E`, `q.q=E` stop with "OverFlow
Error" at run time; so does `l.l=2147483647.0` (and `r.l=l+2147483647.0`),
which without checking is silently -2147483648. `ar(16777217.0-16777200)`
is element 17 (`#p1`: 18).

Readings:

* **Float decides (the bug of the issue):** `#c=E`, `Dcb.l 1,E`,
  `MOVE.l #E,d0`, `~E~`; `Case E` of a Long `Select` (matches l=F, not
  l=W); `l.l=E`, `w.w=E`, `b.b=E`. A `#` constant defined so carries the
  Float's value everywhere (`#p1` row).
* **Written value already:** `l=E`, `l<>E`, `l<E`, `l>E` beside a Long
  variable (#1298, `p5pointwhole`); everything beside a Quick (`q+E`,
  `l*q=E`: the 48.16 reading `q`).
* **A fold is not a lone literal:** `l.l=16777217.0+0` is 16777217 (the
  decimal fold), `l.l=16777217.0` 16777218. `w.w=16777217.0+0` is 2 (the
  Float's low bits, converted at run time because the value does not fit a
  Word). `l=16777217.0+0` is true for l=16777217 and for l=16777218 (a
  Float comparison), as is its `Case`.
* **By design today, listed for completeness:** `r.l=l+E` is a Float
  addition (16777218; 100000000 for `l+100000001.0`), `f.f=E`, `NPrint E`.
  In a constant evaluation a calculation or comparison with a point is
  refused (`#c=16777217.0+0`, `CNIF 16777217.0=16777217`: "Illegal Constant
  Expression"). `Dc.l 16777217.0` is "Syntax Error" in all three compilers,
  `Data.l 16777217.0` "Bad Data" in the port.

### Every path that takes the value by its Float (file:line on main)

| # | Path | Shown by |
|---|---|---|
| 1 | eval.c:5398 (`p5elemdone`): a literal with a point gets `num/den` from its FFP number (`p5ffpq`); the written value is kept apart in `dnum/dden` (`dset`) and `q` (`qset`). Every reader of `num/den` (`p5qval`, eval.c:5770) therefore sees the Float | the root of all rows below |
| 2 | eval.c:8234-8238, :8255-8267 (`p5constresult`): a lone constant is taken as its leaf's FFP number and converted with `exprarith_ffp_whole`; `p5constwhole` (:8213) already asks the written value whether it is whole | `#c=`, `Dcb.l`, `MOVE.l #`, `~E~`; `#c=2147483647.0` "Numeric Over Flow" |
| 3 | eval.c:9133-9141 (`kfold`) -> `p5litconv` eval.c:7976 -> `exprarith_lit_conv` exprarith.c:651, last branch (`exprarith_ffp_whole` of `k->ffp`): a Float-class literal under a whole wanted type | `l.l=`, `w.w=`, `b.b=`; `Case` of a Long `Select` by reading (the Case is evaluated again in the Select's type); P3's change at :7976 and :5949 corrects all four |
| 4 | the same call, `EXA_OVF`: the conversion is left to run time when the Float does not fit the wanted type | `l.l=2147483647.0` -2147483648 without overflow checking, "OverFlow Error" with it; `w.w=16777217.0` 2 |
| 5 | eval.c:5949 (`p5encode`): a lone literal is encoded from `p5qval`, a fold from `p5qdec` (the written values); :8006-8024 (`p5constconv`) converts a Float-class fold from its Float first and takes the exact value only when the Float fits | `w.w=16777217.0+0` 2 against `l.l=16777217.0+0` 16777217 |
| 6 | eval.c:9078 (`p5end`): `p5caseq = p5qval(...)` for a Case literal (`selcasefits`, :9572) | reading; decides only whether a Byte or Word Select takes the constant |
| 7 | eval.c:8940 (`p5pointwhole`): the written value is taken only beside a variable (`o->kind != ETN_VAR` returns) that is a Byte, Word or Long, and only when it fits a Long | measured for a variable; a compound whole operand (`l+0=16777217.0`) not measured: by the code it is a Float comparison (a guess) |
| 8 | eval.c:5652, :8294 (`p5exactconst`, `p5constapply`): the comparison type and the 48.16 form are chosen from `p5qval` | reading; the value itself comes from `p5encode` |
| 9 | exprtyping.c:389 (`cv_node`): outside the decimal fold a Float-class literal is `num/den` | `exprtyping_constvalue`, used by 6 and 8 |

## C. Impact

Prototypes: `proto-all-modes.diff` (196 lines added in eval.c,
exprtyping.c, exprtyping.h; one build per mode). Each was built with
`-DBLITZ2_PREV=da9a12c81` and run with `ctest --preset all -R
'prev|corpus'` (745 tests: `corpus_cd` and `corpus_cd_prev`, the corpus
passes, the expression-matrix cells, and the comparison of every test
source's executable with the prev build). The CD table has 724 sources:
496 compile, 219 stop at an error of their own (the lines behind it are
not compiled), 9 are skipped.

What the prototypes do:

* **P1 (option 1).** A `+ - *` calculation of whole decimal constants (no
  `$`, `%` or pattern `#` constant anywhere in it) of which the whole or a
  part is beyond the Long range is a Quick-class (48.16) constant where it
  stands beside a Quick-class operand of `+ - * / Mod` or a comparison, or
  at the top under a Quick or Float destination, also under a minus sign.
  This reuses the mechanism of #1250 (`cls_big`, `CS_Q48`).
* **P2 (option 2).** P1, and also at the top under every destination and
  under none, and where the calculation is compared with a whole constant
  (`CNIF 2147483647+1>0`). Beside a whole variable it stays a Long (the
  low 32 bits are the same there).
* **P3 (#1325).** A literal with a point whose written value is whole is
  taken by that value on paths 2, 3 and 4; beyond the Long range it is
  refused as now.
* **I1, I2 (instruments).** The compiler stops with "Numeric Over Flow" at
  every such calculation in any consumer: I1 for decimal calculations, I2
  for calculations with a `$` or `%` constant. I1 is also the "Numeric
  Over Flow" choice of option 2 and the upper bound of every option. Both
  were checked against the probes (18 of 18 consumers refused).

| Run | CD results changed (of 724) | Tests failed (of 745) | Test sources changed |
|---|---|---|---|
| P1, option 1 | 0 | 14 | 9, and 1 prototype artefact |
| P2, option 2 | 0 | 27 | 19, and 2 artefacts |
| P3, #1325 | 0 | 1 | 1 |
| I1, refuse decimal | 0 | 45 | 25, and 2 artefacts |
| I2, refuse with `$`/`%` | 0 | only `corpus_cd`, `corpus_cd_prev` run | - |

The artefacts are `expr-limits` and `expr-stack` ("Expression too
Complex" on chains of 1000 constants): the prototype walks a constant
calculation by recursion. A real implementation must walk the left
operands in a loop, as the file does everywhere else.

### What the prototypes give for the probes

Only the cells that change against main; `main -> prototype`.

| Consumer | P1 | P2 adds |
|---|---|---|
| `q<E` (q=1) | `2147483648+0`, `2147483647+1`, `65536*65536`, `4294967295+1`, `3000000000+0`, `#k1+1`: false -> true; `-2147483648-1`: true -> false | - |
| `q=E` (q=0) | `65536*65536`, `4294967295+1`: true -> false | - |
| `r.l=q*(E)` (q=0.25) | `2147483647+1`: -536870912 -> 536870912; `65536*65536`: 0 -> 1073741824; `100000*100000`: 352516352 -> -1794967296 (2500000000 does not fit the Long) | - |
| `f.f=E` | `2147483647+1`: -2147483648 -> 2147483648; `65536*65536`: 0 -> 4294967296; `100000*100000`: 1410065408 -> 1E10; `3000000000+0`: -1294967296 -> 3E9 | - |
| `q.q=E` | `65536*65536`, `100000*100000`: 0, -7168 -> 32767.99998 (a product saturates); `2147483647+1` stays 0 (a `+` chain of Quick class wraps) | - |
| `NPrint E`, `Str$` | - | -2147483648 -> 2.147483E+9 (a Float where no type is wanted); `100000*100000` -> 1E+10 |
| `CNIF E>0` | - | false -> true |
| `If E Then` | - | other code in the `if` cells (the 48.16 value is tested); `If 65536*65536`, false today, was not measured |
| `l.l=E`, `w.w=E`, `b.b=E`, `#c=E`, `Dc.l`, `Dcb` count, `MOVE.l #E`, `~E~` | - | the same values as now (the low 32 bits), with changed code for the Word and Byte forms |

Unchanged in both: every form with a `$` or `%` constant (also the mixed
`$7FFFFFFF+1`, `$7FFFFFFF+#one`, `#kx+1`), `#kd` (wrapped when defined),
the lone `2147483648` outside a Quick comparison, beside a Float, beside
a whole variable, and a quotient (`65536*65536/2` stays 0).

Under P1 the Float destination gives the originals' values again for a
sum or product of literals inside the Long range.

### Sample of changed sources

No CD program changes, so the sample is the project's tests.

| Source and line | main | P1 | P2 | Behaviour |
|---|---|---|---|---|
| `tests/bug-orig/exprmatrix/dq-a-base-01.test.bas:72` `rq=100000 * 100000` (also `dq-b`, `pq-a`, `pq-b`, the B sets with `-100000 * -100000`) | $E4000000 (-7168) | $7FFFFFFF | as P1 | changes; the cell's expectation and the matrix model (`EM_RULES_TSR`) change |
| `tests/bug-orig/compiler/compiler-expr-1235-df-a-01.test.bas:18` `rf=100000 * 100000` (also `df-b`, `pf-a`, `pf-b`) | $A817C85F (1410065408) | 1E10, the originals' value | as P1 | changes; the test's declared deviation of the originals for this cell goes away |
| `tests/bug-orig/compiler/compiler-quick-cmp-whole-const.test.bas:378`, `:380` `r=(q<2147483648+0)`, `r=(q>2147483648+0)` | 0, -1 | -1, 0 | as P1 | changes; the intended fix (the checks `sum_right`, `sum_right_greater`) |
| `tests/bug-orig/exprmatrix/print-a-base-01.test.bas:13` `NPrint ...,100000 * 100000` (and `print-b`) | 1410065408 | same | 1E+10 | changes |
| `.../if-a-base-01.test.bas:25` `If 100000 * 100000 Then` (and `if-b`) | true | same | true, other code | same result here |
| `.../dw-a-base-01.test.bas:101` `rw=100000 * 100000`, `db-a-base-01:165`, `pw-a-base-01:105` (and the B sets) | -7168, 0 | same | same values, other code | no change of behaviour |
| `tests/blitz2/const-eval-overflow.test/hash-round.bas:2` `#c=2147483646.0` (P3) | "Numeric Over Flow" | - | - | P3: compiles, 2147483646 |

Additionally refused under I1 only: `tests/blitz2/const-eval.test.bas:36`
`#w11=65536*65536` (its `#m1=196608*30000` at :54 follows),
`tests/blitz2/const-eval-overflow.test.bas:21` `#c3=2147483647+1`, and the
`dl` and `pl` cells `rl=100000 * 100000`.
`tests/bug-orig/libs/lmullib-cross-swap.test.bas:18`, `:36`, `:38` has the
same product but is not in the 745 tests.

P3 on the probes: `#c=`, `Dcb.l`, `MOVE.l #`, `~E~`, `l.l=`, `Case` give W
for all literal rows; `w.w=` and `b.b=` the low bits of W;
`#c=2147483647.0` 2147483647, `#c=2147483646.0` 2147483646,
`#c=-2147483648.0` as before; `#p1` then carries 16777217 everywhere.

## Decision points

1. **Scope of #1321.** Option 1 or option 2. No CD source is touched by
   either. Option 2's extra reach is small in the prototype: `NPrint`,
   `Str$` and other untyped consumers (a Float), conditions and constant
   comparisons (`CNIF E>0`). For a whole destination nothing changes unless
   point 2 says so.
2. **What a Long, Word or Byte destination and a constant evaluation get
   under option 2.** The prototype gives the low 32 bits silently, which is
   today's value. The choices:
   * the low 32 bits with a warning;
   * "Numeric Over Flow": 0 CD sources, 25 test sources. It contradicts
     the scenario "Whole arithmetic beyond the Long range" (`#c=2147483647+1`
     is -2147483648) and the requirement "A library-dependent constant
     takes the port's rule" (`196608*30000` as an assembler operand is
     1603272704, the user's decisions of 2026-12-07), with the tests
     `const-eval`, `const-eval-overflow`, `lmullib-cross-swap`;
   * as a lone literal is treated now: up to 4294967295 the Long of the
     bit pattern, beyond it "Numeric Over Flow" (`r.l=4294967295` is -1,
     `r.l=4294967296` refused);
   * as now, silently.
3. **A `#` constant.** It holds 32 bits. `#c=2147483647+1` cannot keep its
   value without a wider store: refuse it at the definition, keep it
   wrapped (then `q<#c` stays false, as the spec says for
   `#k=2147483648`), or widen the store.
4. **A mixed calculation** (`$7FFFFFFF+1`, `#kx+1`, `$7FFFFFFF+#one`). The
   prototypes wrap as soon as one `$` or `%` constant takes part. The
   existing warning `quickwrap` calls a calculation a pattern only when all
   its constants are patterns, so there a mixed one is decimal. One rule
   should hold for both.
5. **Under a Quick destination** `q.q=2147483647+1` is 0 in P1 (a sum of
   Quick class wraps) and `q.q=65536*65536` saturates. The sum is again a
   silent wrap of a decimal value; whether the warning `quickwrap` fires
   there was not measured.
6. **Beside a Float** (`f<2147483647+1`, `f*(65536*65536)`): option 1 as
   worded leaves it out. The port gives false and 0, the originals true and
   2147483648.
7. **Quotients, `Mod`, shifts and bit operators** over such a calculation
   (`65536*65536/2`, `(2147483647+1)/2`) stay wrapped in both prototypes.
   They cannot use 48.16 (`7/2` would be 3.5); an exact result needs a
   whole fold wider than 32 bits. In or out of scope?
8. **Conflict with "A constant expression is computed like its variable
   form"** (spec line 966; "a direction, not an absolute limit"):
   `rf=100000*100000` becomes 1E10 while `rf=l*cl` stays 1410065408. The
   matrix cells `mul-cl-cl` and the model `EM_RULES_TSR` change with it.
9. **Texts that change with the fix:** the scenario "A lone Quick compared
   with a whole constant beyond the Long range" (`q<2147483648+0` stays
   false), the deviation row of #1318 in `docs/blitz2/deviations.md:167`,
   the page anchor `quick-compare-beyond-long`.
10. **#1321 as a fix.** The originals wrap (measured, 1.95 and 2.10), so it
    is an original bug: kind F, `fixed-orig = 1321`. Proposed severity 5
    and topic "Compiler", as the row of #1318 (no CD source has such a
    calculation); 4 if "Numeric Over Flow" is chosen.
11. **#1325: a port bug or a deviation.** The originals refuse all these
    literals, and the kind-B row (`docs/blitz2/deviations.md:165`) already
    says a whole value reached through a point is taken. So the Float's
    value is a bug of the port alone: `fixed = 1325`, the row amended, no
    website row. The agent's proposal; the user decides.
12. **#1325 and the destinations.** The issue names the constant
    evaluations and the comparisons of #1298. Measured in addition:
    `Case` of a Long Select and `l.l=`, `w.w=`, `b.b=` take the Float. The
    requirement "A constant is converted to its consumer when the program
    is compiled" says so on purpose ("a constant read as a Float converted
    from its FFP value"). In scope or not? Today the lone literal and its
    fold disagree (`l.l=16777217.0` 16777218, `l.l=16777217.0+0` 16777217).
13. **#1325 against two scenarios.** "A Float value beyond the Long range"
    lists `#c=2147483646.0` (its Float is 2^31) as "Numeric Over Flow", and
    "A written fraction the Float loses" says the Long range is decided by
    the Float. By the written value 2147483646.0 and 2147483647.0 are
    inside the range; P3 accepts them. The test
    `const-eval-overflow.test/hash-round.bas` pins the refusal.
14. **Side findings, no issue yet:**
    * `l.l=2147483647.0` is silently -2147483648 without overflow
      checking (path 4); P3 makes it 2147483647.
    * `w.w=16777217.0+0` is 2 while `l.l=16777217.0+0` is 16777217
      (path 5).
    * `CNIF 16777217.0=16777217` is "Illegal Constant Expression"; under
      "a number with .0 is a whole number" it could be a whole comparison.
15. **Not covered:** a calculation beyond 2^47 (the decision says "Numeric
    Over Flow" there; the prototype does not define it), an array or field
    size, 2.10 with run-time error checking.

## Files

All under `/tmp/claude-1000/s/934252144573/scratchpad/m1321/`:

* `measurement.md`: this report.
* `drafts/e3/`: the 650 compile probes; `drafts/v3/`: the value tests;
  `drafts/v6/`: the tests with run-time error checking; `drafts/s/`: the
  extra cases; `drafts/gen/`: the generator and the parsers.
* `proto-all-modes.diff`: the prototypes (the mode is `M1321` in
  `exprtyping.h`: 1 and 2 the instruments, 11 option 1, 12 option 2, 13
  #1325, 0 off).
* `errs.json`, `vals-v.json`: compile results and values per compiler;
  `cmp-p11.txt`, `cmp-p12.txt`, `cmp-p13.txt`: the prototypes' values
  against main; `vlog6/`: the runs with run-time error checking.
* `ctest-p11.log`, `ctest-p12.log`, `ctest-p13.log`, `ctest-i1.log`,
  `cd-i1.log`, `cd-i2.log`: the test runs; `failsum-p11.txt`,
  `failsum-p12.txt`, `failsum-i1.txt`: their failures in short.
