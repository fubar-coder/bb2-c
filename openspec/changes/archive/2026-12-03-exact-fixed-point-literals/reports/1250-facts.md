# Facts for #1250: Quick (16.16) and 48.16 constants read from their decimal text

Date: 2026-12-03. Analysis only; nothing built, no emulator run, no repository
file changed. Paths relative to the bb2-c checkout (HEAD db24be84d) unless
absolute. "Simulated" = throw-away Python port of the FFP emulation of
`tools/lib/exprmatrix/model.c:213-375` plus the port's reading
(`libcall.c` fetchnum/fetchpoint2/quickconst); it reproduces the pinned values
(30000.3 `$75304D00`, 0.1 `$1999`, 1.3 FFP `$A6666741`, 32767.9999 FFP
`$80000050`) but was not measured on the emulator.

## Result in short

* A decimal literal becomes a Quick in exactly two places, both from the
  FFP value: `quickconst` (libcall.c:619, the lone literal under a Quick type
  so far, also `Data.q`) and the typing pass (`p5ffpq` eval.c:5786 ->
  `num/den` -> `cls_val` exprtyping.c:396-398 / `p5encode` eval.c:6600-6613).
  Everything else (fold, 48.16 operands, Case immediates) takes the values
  these two produce.
* The code that emits a 48.16 constant already exists (register pair,
  `p5constapply` eval.c:8383-8396, `p5constact` eval.c:8236-8242, #1220,
  test `tests/blitz2/expr-q48-bigconst.test.bas`). What is missing is the
  value: the pass knows a literal only as its FFP value (24 bits) or as a
  32-bit whole number (`p5cwhole`).
* The digit string of #1239 (`decsig`, up to 19 digits, `decdropped`,
  `decrest`, `litexp`; libcall.c:89-91, 444-453) is filled for every decimal
  literal, whole or with a point, so the exact value is already at hand in
  the reader; it only is not handed on.
* Impact with "cut down" as rounding: of the CD's 724 and Aminet's 261
  sources no literal with a point changes its 16.16 value (upper bound,
  context ignored). With "nearest" 204 (CD) and 17 (Aminet) literals would
  change. In `tests/` 16 literals in 7 files differ; 4 test files pin the
  values.
* AmiBlitz3 v3.14.0 reads a Quick literal exactly as the original (same
  `.quick2` code).

## 1. Where a decimal constant becomes a Quick value or a 16.16/48.16 operand

| Place | file:line | Value today | What would carry the exact value |
|---|---|---|---|
| Reader: digits | `fetchdec` libcall.c:416-457 | `numval` (32 bit, wraps) and since #1239 `decsig`/`decsigdigits`/`decdropped`/`decrest` (64 bit, 19 digits) | nothing new: `decsig * 10^(litexp - fracdigits + decdropped)` is the written value (as `decffp` libcall.c:176-184 uses it) |
| Reader: whole number | `fetchnum` libcall.c:262-268 -> `fetchnum2` :583 | Long in `numval`; shift overflow refused, carry wraps (#1248) | a 64-bit whole value beside `numval` for the pass |
| Reader: point/exponent | `fetchnum` :269-285, `fetchpoint2` :291-352, `dothee` :388-408 | FFP in `numval`: the original's path (SPFlt, SPDiv, SPAdd, SPMul; rounds twice) or, for whole part/fraction >= 8388608 or > 9 fraction digits, the nearest FFP (`decffp`) | unchanged for the Float reading |
| Lone literal under a Quick type so far (destination `q.q=0.1`, a `.q` parameter, an operand after a Quick on the left in the build's typing) | `consttype2` libcall.c:677-707 -> `quickconst` :619-665 | `floor(FFP * 65536)`: `makeint` (SPFix), fraction = FFP - whole, * 65536, SPFix. #13: floor and fraction 0 accepted; #1070: FFP 32768.0 -> `$7FFFFFFF` (negated: `$80000000`); beyond -32768..32767 a Float | `quickconst` computes from `decsig` instead of `numval` |
| `Data.q` | `dodata` tokens1.c:707-745 -> `fetchdata` libcall.c:204-225 -> `datado` -> `fetchnum(data=TRUE)` -> `consttype2`/`quickconst` | same as above; `-` read by fetchdata (`litneg`), result negated (`-val`, :222); a value that stays Float/Long is "bad data" except -32768 (#1074, tokens1.c:719-730) | same function; no other change |
| Typing pass leaf | `fetchnum3` libcall.c:553 -> `p5constleaf` eval.c:5771 -> `p5elemdone` :5826-5842 | `num/den` = exact rational of the FFP value (`p5ffpq` :5786) for a point literal, `(LONG)p5cwhole` / 1 for a whole one; `inexact` = `litinexact()` (libcall.c:124, judged on the written digits) | the leaf (`struct exprtyping_node` exprtyping.h:135-141: `point`, `inexact`, `num`, `den`) needs the written value: either `num/den` exact (den = 10^k; int64 limits, see 7.8) or a second field with the 48.16 value (int64, cut) beside the FFP rational, which the Float reading still needs |
| Class decision Quick/Float | `cls_pc`, `cls_pcfits`, `cls_pcexact` exprtyping.c:1689-1711; `cls_of` :1814-1818 | Quick if exact in 16.16 and < 32768, or beside a Quick-class operand and < 32768 (`cls_pcfits`); else Float. So a point literal >= 32768 beside a Quick is a Float today | decision whether such a literal becomes 48.16 (7.5) |
| Value of a Quick-class literal in the pass | `cls_val` exprtyping.c:396-398 ("the FFP value of the literal cut down", P1); `const_value` :559-568 | `floor(num/den * 65536)` of the FFP rational | reads the new field |
| Bits the pass writes | `p5encode` eval.c:6551; case T_QUICK :6600-6613 | `|num| * 65536 / den` cut, then negated (magnitude cut, as literal + minus sign) | follows from num/den |
| 48.16 constant operand | `p5constapply` eval.c:8371-8396 (`take == 0`) | whole and in Long range: Long; fits 32 bits as 16.16: Quick; else a pair `enc`/`enc2` = `v.n * 65536 / v.d` (C division; exact for the cases so far) | follows from num/den; a whole constant beyond Long needs num beyond 32 bits |
| Constant folding | `exprfold.c` (folds the registers of the build's code, i.e. `constemit`'s `move #`, libcall.c:468-513; no literal reading, grep `ffp|aux` empty); `exprarith.c` q48 functions :266-388 work on int64 16.16/48.16 values; `p5qval` eval.c:6476, `exprtyping_constvalue` | values of the leaves; `exprarith_q48` already takes any int64 48.16 | no change in the arithmetic; only the leaf values |
| Comparison (`If q=0.1`, `l+q-lx>=-99898.5`) | `p5binop`/apply eval.c:8528-8551: a constant operand of a wide comparison `take 0` -> `p5constapply` | as above | as above |
| Case of a 48.16 Select | `docase` tokens1.c:1347-1396 (Case evaluated untyped, `evalwide`), `selcasefits` eval.c:9391, `selq48case` :9354-9388, `p5caseconst` :9299-9322 | the immediates are decoded from the Case's emitted code (moveq / move.w # / move.l #): Byte/Word/Long * 65536 or a Quick's 32 bits; a pair constant is not recognised (falls to the run-time compare, type T_SELWIDE) | a constant Case with a 48.16 value: immediates from `p5caseq` (the exact value, eval.c:8952) instead of from the code |
| `#c=` constants | `compile.c:1422` `l->pc = evalconst2()`; `evalconst2` libcall.c:1544 evaluates with `arreval` (eval.c:967: wanted type Long) and runs the code; stored in `struct label.pc` (structs.h:56, one ULONG); read back as a whole number `fetchnum2(l->pc)` eval.c:5199 | always a Long: `#c=1.5` has no fraction, `#c=5368709117` wraps (#1248). No FFP/Quick storage | out of scope unless the change widens `struct label` (design question 7.6) |
| Other `evalconst` users (Dim sizes, CNIF, Dc, ...) | libcall.c:1536-1615 callers (tokens1.c:345, 541, 593; stmts.c:384-390; data.c:1826; parse.c:464; tokens2.c:869 uses `isfloat`) | Long (or FFP with `isfloat`); the pass is off in `constmode` (eval.c:5753 `p5mk.bad`) | no 48.16 context: a whole literal beyond Long stays an error there |
| Matrix model (test oracle) | `tools/lib/exprmatrix/model.c:3107-3116` | `rat_floor(ffp_rat(pc_float(text)) * 65536)` | must follow the new rule |

Finding (code reading, not measured): the two Quick readings disagree at the
top of the range. `q.q=32767.9999` is `$7FFFFFFF` (`quickconst` clamp), but
in `x.q=q+32767.9999` the literal's FFP value is 32768.0, `cls_pcfits` is
false and it is a Float operand. An exact reading removes this (the value is
below 32768).

## 2. How a 48.16 operation receives a constant today; where a big whole constant could enter

* Operand from a Long (variable or constant loaded as Long): `p5widen`
  eval.c:6787-6803: low = value << 16 (swap, clr.w), high = sign-extended
  upper word. From a Quick: high = sign of the 16.16 value (add/subx).
* Constant operand: `p5constapply` (above): Long, Quick, or the pair for a
  Quick-class value beyond 32 bits (two `move.l #`, `p5constact`).
* A whole literal reaches the pass as `(LONG)p5cwhole` (eval.c:5840), so at
  most 32 bits; `cls_width` exprtyping.c:1714-1719 knows 8/16/32.
* 48.16 contexts by the spec (`openspec/specs/compiler/expression-types/spec.md`):
  "An operation with a Quick is computed in 48.16" (:467: `+ - * /` with a
  Quick operand and a whole or Quick operand; wraps beyond 48 integer bits);
  "Comparisons compare the full value" (:749: `If`, `While`, `Until`,
  `Select`/`Case`, comparisons, in the wider of whole/48.16/Float);
  Mod with a Quick operand; the shift exception (Q13/N1, decisions
  rounds/tree 2170-2178, 2249); a Select value that is 48.16 (rounds/tree
  1066-1073: only a 48.16 Select is wide). So a whole constant beyond the
  Long range could be: the other operand of an arithmetic operator or Mod
  beside a Quick-class operand, an operand of a comparison whose other side
  is Quick class/48.16, a `Case` of a 48.16 Select.
* Not 48.16: a destination (`r.l=`, `q.q=`), a parameter, an index, bit
  operators and shift counts (whole operands), a whole-number operation
  (capped at Long, rounds/tree 1996), anything in `constmode`
  (`#c=`, `Data`, `Dim`, `CNIF`).
* The reader does not know the context when it reads the literal
  (`fetchnum` runs inside the element fetch; the class is decided when the
  pass ends), so "Numeric Over Flow" for a big whole literal outside a 48.16
  context cannot be raised in `fetchdec`: either the pass raises it when it
  types the node, or the reader raises it at once where the pass is off
  (`!p5active()`, `constmode`, `Data`).

## 3. The value difference

Current rule (code and spec :505 "the FFP value of its text cut down to
1/65536"): the literal is read positive; `quickconst` floors the positive FFP
value; a minus sign is an operator on the Quick (spec :239 "A minus sign
before a literal or constant is not affected", scenario :516 `q+(-0.1)` =
`$0002E667`; `Data.q -x` negates in fetchdata). So the magnitude is cut
down: a negative literal is cut towards zero (`-0.1` = `$FFFFE667`), not
towards -inf. Folded Quick-class subtrees round down (floor) (`p5encode`
:6578-6583); a Float converted to a Quick is cut towards zero (spec :624).

FFP has a 24-bit mantissa, rounded half up after each operation (the
original's path rounds up to three times: F/10^k, + whole, exponent).

* value >= 256 (9+ whole bits): fewer than 16 fraction bits survive; the low
  `wholebits - 8` bits of the Quick are 0 and the FFP rounding may go up.
  30000.3: `$75304D00` today, exact cut `$75304CCC` (nearest `$75304CCD`);
  13333.2: `$34153340` / `$34153333`; 12345.678: `$3039AD80` / `$3039AD91`;
  999.96: `$03E7F5C4` / `$03E7F5C2`; 16384.1: `$40001980` / `$40001999`.
  Not every such literal differs: 359.9 is `$0167E666` both ways.
* 128 <= value < 256: FFP has exactly 16 fraction bits, rounded to nearest:
  differs when FFP rounded up. 128.1: `$0080199A` / `$00801999`.
* value < 128: FFP is finer than 1/65536; a difference needs the FFP
  rounding to cross a multiple of 1/65536. 0.1 (`$1999`), 0.3 (`$4CCC`),
  1.3 (`$14CCC`), 0.001 (`$41`), 100.1, 127.9, 3.14159 are the same both
  ways. Different only for literals within about 2^-24 (relative) below a
  multiple of 1/65536, e.g. 0.99999999: FFP 1.0 -> `$00010000`, exact cut
  `$0000FFFF`.
* Top of the range: 32767.9999 `$7FFFFFFF` (FFP 32768.0, #1070 clamp) /
  exact `$7FFFFFF9`; 32767.99998 `$7FFFFFFF` / `$7FFFFFFE`; 32767.998
  `$7FFFFF80` / `$7FFFFF7C`.
* Literals exact in 16.16 never differ (all simulated ones equal).

With "nearest" instead of "cut down" most inexact literals change, also the
common small ones: 0.1 `$199A`, 0.3 `$4CCD`, 1.3 `$14CCD`, 0.001 `$42`.

## 4. Impact scan

Throw-away scan (scripts in the scratchpad, not kept): tokenised and ASCII
sources, comments and strings left out, `$` constants left out; every
literal with a point or an exponent; compared `floor(FFP*65536)` (simulated
port reading) with `floor(exact*65536)` for values below 32768. This is an
upper bound: the context (whether the literal is read as a Quick at all) is
not looked at.

| Sources | Files | Literals with point/exponent | exact in 16.16 | differ, cut down | differ, nearest | >= 32768 with a point |
|---|---|---|---|---|---|---|
| CD (`tests/data/blitz2-cd.tsv`, `archive/cd/ultimate-blitz-basic-2.1/`) | 724 | 853 | 439 | 0 | 204 | 0 |
| Aminet (`archive/aminet`, `*.bb`, `*.bb2`) | 261 | 49 | 20 | 0 | 17 | 0 |
| `archive/amiblitz3*`, `archive/sources` (`.ab3`, `.bb2`, `.bb`, `.asc`) | 40 | 9 | 6 | 0 | 1 | 0 |
| `tests/corpus` (`.bas`) | 153 | 152 | 95 | 2 | 19 | 16 |
| `tests/` without corpus (`.bas`, `.ab3`, `.bb`, `.bb2`, `.src`, `.inc`) | 1938 | 15014 | 14509 | 16 | 251 | 91 |

CD distribution: 565 below 1 (380 inexact), 262 from 1 to 127 (31 inexact),
26 from 128 up (3 inexact, all `359.9` in
`BUI7/MARBLES/SOURCE/CUBERENDER.BB2:71-73`, same value both ways). No CD or
Aminet source has a whole literal from 2^32 (1248-analysis.md section 4).

Literals that differ with "cut down":

* `tests/corpus/tests/t21_val.bas:39` `pf{-12345.678}`,
  `tests/corpus/tests/t40_print.bas:107` `f=999.96` (a Float destination by
  the name: probably not read as a Quick; not checked)
* `tests/blitz2/expr-modpow2.test.bas:113` `Data.q ... 16383.9,-16384.1`
  (Data.q: read as a Quick; whether an expected value depends on it: not checked)
* `tests/blitz2/expr-tsr-const-point.test.bas:30` `yq.q=q2+30000.3`, pinned
  `$75314D00` (:31)
* `tests/blitz2/expr-tsr-const-bitshift.test/and_point.bas:4` (refused, no value)
* `tests/bug-orig/compiler/compiler-quick-literal-wrap.test.bas:12,17,25,37,43,46,49`
  (#1070; pins `7FFFFFFF` for 32767.9999 and 32767.99998, `7FFFFF80` for
  32767.998, `80000000` for -32767.9999, `80000001`, `80010001`)
* `tests/bug-orig/compiler/compiler-quick-literal-data.test.bas:10` (Data.q, #1070)
* `tests/bug-orig/compiler/compiler-point-literal-overflow.test.bas:24`
  (`rf=32767.9999` as a Float `$80000050`: Float reading, stays)
* `tests/bug-orig/libs/printlib-format-carry-lost.test.bas:12,14` (`f.f=999.96`, Float)

Tests and other places that pin today's values:

* `tests/blitz2/expr-tsr-const-point.test.bas:28-31` (`$0002E667`, `$75314D00`)
* `tests/bug-orig/compiler/compiler-quick-literal-wrap.test.bas`,
  `compiler-quick-literal-data.test.bas` (#1070 values above)
* `tools/tests/test_exprmatrix_model.cpp:426,834` (`75314D00`), the model
  `tools/lib/exprmatrix/model.c:3112-3116`
* `programs/blitz2/tests/host/test_exprtyping.cpp:702,767,1104-1107,1408`
  (literals 30000.3, 13333.2 with their FFP rationals)
* spec `compiler/expression-types` :505, :516 (`$75314D00`), :523
  (`$00011999`, unchanged by cut down); `docs/blitz2/expression-types.md:189,203`;
  `docs/blitz2/deviations.md:118,147`; `site/data/fixoverview.yaml:8631`
* `tests/blitz2/expr-q48-paths.test.bas:314-315` with `sel_big` = 44 (:319)
* the generated matrix tests (`tests/blitz2`/`tests/ab3/model/exprmatrix`)
  as far as their literals are among the 16; the scan lists none beyond the
  files above.
* `tests/blitz2/expr-q48-bigconst.test.bas` (48.16 constants -99898.5,
  100103.5: exact in FFP, unchanged) and `expr-constmod-exact.test.bas:60-63`
  ("a constant beyond the Quick range is a Float, as the variable is":
  `100000.5 Mod 3`) pin today's class of a big point literal.

## 5. AB3 mode

`AmiBlitz/AmiBlitz3@58a11658` (v3.14.0),
`Sourcecodes/Amiblitz3/Compiler/AmiBlitz3.ab3`:

* `consttype2` 17641-17727, `'quick2` 17682-17703: the same code as the
  original (range check 32767/-32768, SPFlt, SPSub, SPMul by `$80000051`,
  SPFix, `BEQ 'knob`, `CMP.l #$10000 / BCC 'knob`): the FFP value cut, a
  fraction of 0 a Float (no #13, no #1070).
* `fetchpoint` 17297-17310: a point literal is forced to a Float unless the
  type so far is Quick (`CMP.b #4,d2 ... MOVE.b #5,d2`, "nprint 2/0.5
  bugfix"); with `optimize_fpu` the whole-part limit is `$7fffffff` instead
  of `$800000` and fp0 gets the value, but D3 (the FFP value `.quick2` reads)
  is still built with SPFlt/SPDiv/SPAdd (17313-17350).
* `.atoi` 17463 ff.: the same unchecked adds as `fetchdec` (#1248).
* No decimal reader to 16.16 or 48.16 anywhere.

The port's AB3 mode has no branch of its own in the reader (`libcall.c`: no
`ab3` in the number fetch); spec :832 "Both compiler modes follow the
rework's rules ... where AmiBlitz3 v3.14.0 differs, `docs/ab3/variant.md`
SHALL have a row". If AB3 mode gets the exact reading, it needs a variant
row and the oracle tests (`ctest --preset oracle`) must not contain a
literal whose value differs (the 16 above are the candidates in `tests/ab3`:
none of the 16 is in `tests/ab3`).

## 6. What the original has that the change must keep or decide

`archive/sources/blitz2-1.95/blitz2.s:10912-11013`:

* Type decision (10913-10935, 10954-10961): untyped with a point -> `.quick2`;
  under Word with a point -> `.quick2`; under Quick -> `.quick2`. The port's
  types are `exprtype_element`'s and the pass's; unchanged by #1250.
* Range (10961-10964): whole part beyond -32768..32767 -> `numdofloat`
  (a Float, converted at run time). Port: `quickconst` returns FALSE
  (libcall.c:650). With an exact reader this is the place a 48.16 value
  would start, or stay a Float.
* #13 (libcall.c:639-648): floor and fraction 0 is a Quick; the original
  took a fraction of 0 for "does not fit" (10975 `beq .knob`). Automatically
  kept by an exact reader (the literal is positive).
* #1070 (libcall.c:625-641): FFP 32768.0 from a literal just below 32768 ->
  `$7FFFFFFF` / negated `$80000000`. With an exact reader the cause is gone
  (32767.9999 is `$7FFFFFF9`), but the test also pins `q=32768.0` ->
  `$7FFFFFFF` (`c_32768_0`), `q=-32768.00001` -> `$80000000`, and
  `Data.q -32768.00001` being no bad data: a rule for a literal of 32768 and
  above under a Quick destination is still needed (saturate, as the spec's
  "The conversion to a Quick saturates"; today a Float converted by f2q).
* #1074 (`Data.q -32768`, tokens1.c:719-730) and #1208 (`.qint`, a whole
  number under a Quick: value << 16, libcall.c:719-731): whole numbers, not
  touched.
* #1188 (Byte sizing of a point literal, libcall.c:694-704: `makeint`,
  whole test by FFP) and `Data.b` cut towards zero: read from the FFP value
  too; not Quick readings, but the same "FFP detour" (2.0 vs 2.00000001).
* #10, #11 (`1.`, `1.0e5`), the exponent limit 18 (`getsign` libcall.c:378),
  #1239's limits: reader syntax, unchanged.
* The decision of 2026-12-02 (#1239, only where the old path fails): literals
  the old path reads keep their FFP value bit for bit. #1250 does not touch
  the Float reading, but it is the first change that gives up a value of the
  original for a literal the original reads without an error; the round's
  goal rule (rounds/tree 2122-2127: as close to the original as possible,
  measured on the example programs at hand) is met by the scan (0 changes
  on CD and Aminet with cut down).

## 7. Open design questions

1. **Rounding of the exact reading.** (a) cut down (magnitude, as today:
   0 changed literals on CD/Aminet, common literals 0.1, 0.3, 1.3 keep their
   bits; fits Q1 (always round down) for 48.16 products); (b) nearest (204 CD
   literals change, among them 0.1 -> `$199A`; every program with Quick
   literals gets other executables). The sign: keep "magnitude cut, minus is
   an operator" (spec :239, :516) or floor of the signed value (changes
   `-0.1`).
2. **Modes.** Same in BB2 and AB3 mode (as #1248's decision for
   both modes) with a `docs/ab3/variant.md` row, or AB3 mode keeps AmiBlitz3's
   FFP values. No oracle test is affected by cut down.
3. **Keeping the original's values.** None (the scan supports it), or an
   option/directive. D-003 (functional compatibility, bugs fixed) vs. the
   2026-12-02 rule for #1239 (old path bit for bit) — these two point in
   different directions for a literal like 30000.3; the user should say
   which holds here. `kind` of the change: `extension = 1250` (the issue's
   wording) or a fix of an original limitation.
4. **Exactness and class.** `inexact` (the written value) already decides
   Quick/Float; unchanged. But should the reading rule say "exact value cut
   down" only for the Quick reading, with the Float reading still the FFP
   path? Then `x.q=30000.3` (Quick literal, `$75304CCC`) and `f.f=30000.3 :
   x.q=f` (`$75304D00`) differ; today they are equal.
5. **Point literal of 32768 and above.** Today a Float (`cls_pcfits`;
   `expr-constmod-exact:60-63` pins "as the variable is"), although a folded
   Quick-class value beyond the range already is a 48.16 pair
   (`-99898.5` in `expr-q48-bigconst`, exact in FFP). Options: (a) beside a
   Quick-class operand a 48.16 constant read exactly (`q+100000.3`); (b)
   only when exact in 16.16; (c) stays a Float. And under a Quick
   destination (`q.q=40000.5`, `q=32768.0`): saturate `$7FFFFFFF` (keeps
   #1070's `c_32768_0`), or refuse.
6. **Whole constant beyond the Long range.** Where accepted: only as an
   operand beside a Quick-class operand, in a comparison with one and as a
   Case of a 48.16 Select (section 2); everywhere else "Numeric Over Flow"
   (#1248's decision). `r.l=5368709117`: Long wanted, lone constant -> error
   (proposed). `r.l=q*5368709117`: a 48.16 product floored and wrapped to a
   Long, as a variable product would (spec :594) — accept? Range: 48 signed
   integer bits (|v| < 2^47 = 140737488355328); beyond: "Numeric Over Flow"
   or wrap ("A 48.16 value SHALL wrap beyond 48 integer bits", :468).
   `2147483648..4294967295` stay bit patterns (#1248); in a 48.16 context
   are they then the negative Long (today: `p->t.num = (LONG)p5cwhole`) or
   the written positive value? This is a visible inconsistency either way.
   `#c=` (one ULONG in `struct label`), `Data`, `Dim`, `CNIF`: no 48.16
   (proposed), unless `struct label` is widened.
7. **#1248 interplay.** With 6 decided, #1248's rule becomes "a whole
   literal that does not fit a Long is refused unless a 48.16 operation
   takes it"; the error moves from the reader to the pass for expression
   literals. `expr-q48-paths:314-315`: the Select value is 5368709117.5 /
   5368709118.5, so the cases would still not match (44 stays) unless the
   test is changed to hit them (e.g. a Case with `.5`, which needs 5(a)).
   Where the pass is off or fails (`p5fail`, P5DEPTH, `constmode`) a big
   literal must be refused, not wrapped.
8. **Carrier in the pass.** `num/den` as int64: an exact decimal needs
   den = 10^k (k up to 18+) and the code multiplies by 65536 with overflow
   checks that return FALSE/`p5fail` (`p5encode` :6609, `cls_pcexact`,
   `p5ffpq` limits e > 36 / e < -60). Options: (a) a separate int64 field
   "48.16 value cut down" + the FFP rational (small change, the Quick
   reading is one integer); (b) exact num/den reduced (more code paths
   change, folds of literals become exact decimals: `0.1*3` would fold from
   the exact 0.3, not from the cut 16.16 — which contradicts "A constant
   expression gives the value of its variable form" unless the leaf value is
   the cut one). (a) fits that requirement directly.
9. **Byte sizing and `Data.b`** (#1188 path, FFP-based whole test): in scope
   ("without the FFP detour" for every non-Float reading) or left.
10. **More than 19 digits / `decrest`.** `decsig` keeps 19 digits; a cut-down
    reading with dropped non-zero digits is still correct for floor (the
    dropped digits only add), for nearest it needs the `decrest` tie rule as
    `exprarith_dec_ffp` has.
11. **Where the new reader lives.** A function beside `exprarith_dec_ffp`
    (exprarith.c:492; host-tested in `test_exprarith.cpp`), e.g. digit string
    -> int64 48.16 with flags (inexact, overflow), used by `quickconst` and
    the pass; the matrix model needs the same rule
    (`tools/lib/exprmatrix/model.c:3112`).

## What the coordinator/user must decide

Questions 1 (rounding and sign), 2 (AB3 mode), 3 (original's values; the
conflict named there), 5 (point literal >= 32768), 6 (whole constants beyond
Long: contexts, range, bit patterns, `#c=`), 9 (Byte sizing in scope or
not). 4, 7, 8, 10, 11 follow from those or are design choices for the change.

## Not checked

* No emulator measurement; all values simulated or read from tests.
* Whether the corpus/test literals that differ are actually read as Quick
  (context), beyond the notes above.
* `p5constapply`'s `m /= v.d` (eval.c:8388) for a negative non-exact pair
  value (C division truncates; "cut down" would be floor): guess that it
  cannot occur today (FFP values beyond the Quick range are multiples of
  1/65536), it can with exact 48.16 literals.
* AmiBlitz3's behaviour is code reading at `58a11658`, not run.
