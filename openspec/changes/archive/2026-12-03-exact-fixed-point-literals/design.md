# Design

## Context

Facts with file:line: decisions repository, `rounds/literals/1250-facts.md` (#1250) and `rounds/literals/1248-analysis.md` (#1248); the user's decisions: `rounds/literals/decisions.md`, entries of 2026-12-02 and 2026-12-03.

- A decimal literal is read by `fetchdec` (`programs/blitz2/src/libcall.c`); since #1239 (change `point-literal-overflow`, commit bc5c2b6c6) it records the digit string beside the Long (`decsig` with at most 19 significant digits, `decdropped`, `decrest`, the fraction digits) and the overflow flags `decshift`/`deccarry`; a whole number without a point still wraps on a carry (#1248).
- A Quick value of a literal comes from its FFP value cut down at two places: `quickconst` (called by `consttype2`: assignment, `.q` parameters, `Data.q`) and the typing pass (`p5ffpq`, `cls_val` in `exprtyping.c`, `p5encode` in `eval.c`). Folding, 48.16 operands and `Case` immediates take what these produce. The #1188 Byte sizing and `Data.b` also test the FFP value.
- The emitter for 48.16 constant pairs exists (`p5constapply`, `p5constact`, #1220, `tests/blitz2/expr-q48-bigconst.test.bas`); `p5caseconst` decodes a `Case` immediate from its emitted code and does not know a pair.
- A `#c=` constant is one ULONG (`struct label`), evaluated as a Long.
- AmiBlitz3 v3.14.0 reads a Quick literal as the original (its `'quick2`); the port's AB3 mode shares the reader.

## Goals / Non-Goals

**Goals:**
- Every reading of a decimal constant except the Float one from its digits: the Quick value, the 48.16 value, the "is it whole" test, `Data.q`, `Data.b` (decisions of 2026-12-03).
- 48.16 constants of a point literal of 32768 and more and of a whole literal beyond the Long range (up to 2^47-1) in a 48.16 context.
- #1248: no silent wrap of a whole literal; "Numeric Over Flow" where a Long is wanted.
- Two fix commits: #1250, then #1248.

**Non-Goals:**
- The Float reading (FFP, #1239).
- Rounding to nearest (decided: cut down).
- 48.16 values of `#c=`, `Data`, `Dim`, `CNIF`.

## Decisions

1. **The digits the reader needs.** The cut value `floor(|v|·65536)` is exact when the reader has the whole part (at most 2^47, 15 digits) and the first 16 fraction digits after the exponent is applied: a multiple of 1/65536 has at most 16 fraction digits, so no multiple lies between the value cut at the 16th fraction digit and the written value, and the digits beyond cannot change the result. `fetchdec` (together with the exponent of `dothee`) records the whole part as a `uint64_t` with an overflow flag (beyond 2^47) and the first 16 fraction digits as a `uint64_t` with their count; the 19-digit `decsig` of the Float reading stays as it is. A literal with an exponent shifts digits between the two parts.

2. **A host-tested function** `exprarith_dec_q48(whole, frac, fracdigits, &flags)` beside `exprarith_dec_ffp` (`exprarith.c`) returns the magnitude as an `int64_t` 48.16 value cut down, with `EXA_OVF` beyond 2^47 and a flag "not exact in 16.16" (the typing pass's exactness rule, `litinexact`, reads the same digits). No floating point. Cases in `programs/blitz2/tests/host/test_exprarith.cpp`.

3. **The Quick reading** (`quickconst`): the exact value replaces `SPFlt`/`SPSub`/`SPMul`/`SPFix` of the FFP value. #13 (the integer part rounded down for a negative value) follows from the magnitude rule with the minus as an operator; the #1070 clamp is replaced by the saturation of requirement "A constant with a point under a Quick destination saturates beyond the Quick range" (`$7FFFFFFF`, `$80000000` for a negated constant); `32767.9999` is now `$7FFFFFF9`.

4. **The typing pass gets a carrier** for the exact 48.16 value of a constant beside its FFP value (an `int64_t` field set by `p5constleaf`, facts §7 option (a)): `cls_val` and `p5encode` take the Quick or 48.16 value from it, the Float value stays the FFP rational. Folding then starts from the cut value, so requirement "A constant expression gives the value of its variable form" holds: `0.1*3` folds from `$1999`, as `q=0.1 : q*3`.

5. **48.16 constants.** The class rule (`cls_pcfits`, `exprtyping.c`) lets a point literal of 32768 and more beside a Quick-class operand, and a whole literal beyond the Long range in the contexts of the spec, be a 48.16 constant; `p5constapply` loads the pair; `p5caseconst` learns the pair so a `Case` of a 48.16 `Select` can be one. `2147483648..4294967295` in such a context are their written value (`p5cwhole` read unsigned there). `r.l=q*5368709117` is the 48.16 product converted as the variable form.

6. **Where a big whole literal is refused (#1248, its own commit).** The reader does not know the context; it keeps the exact whole part and marks a literal that does not fit a Long. The pass refuses such a leaf with "Numeric Over Flow" when it is not a 48.16 constant; where the pass is off or fails (`constmode`, `Data`, `#c=`, `Dim`, `CNIF`, `p5fail`) the reader refuses it at once. `2147483648..4294967295` stay the Long bit pattern there. Same message and line as the shift check.

7. **The matrix model** (`tools/lib/exprmatrix/model.c`, the literal reading near line 3112) follows the rule; `tools/tests/test_exprmatrix_model.cpp` gets the changed values.

8. **Order of the commits.** #1250 first: it makes `tests/blitz2/expr-q48-paths.test.bas:314-315` (`Case 5368709117`, `Case 5368709118`) 48.16 constants of their written values, so `sel_big` keeps compiling (44: the selector ends in .5); a new check `sel_big_hit` with `Case 5368709117.5` shows the hit. Then #1248, which refuses the remaining wraps where a Long is wanted. This is the user's order ("#1250 und #1248").

9. **Tests.** #1250: a bug-orig test of the Quick values (`fixed-orig = 1250`: `30000.3`, `13333.2`, `128.1`, `32767.9999`, `Data.q 30000.3`, `w.q=q+32767.9999`), with `[deviations."compiler=orig195"]` holding the original's values; extension tests (`extension = 1250`) of the 48.16 constants (spec scenarios); the pinned tests changed in the fix commit with their old values named: `tests/blitz2/expr-tsr-const-point.test.bas:28-31`, `tests/bug-orig/compiler/compiler-quick-literal-wrap.test.bas` and `compiler-quick-literal-data.test.bas` (#1070), `expr-constmod-exact.test.bas:60-63` (a big point literal is now 48.16 beside a Quick), `expr-q48-paths` (`sel_big`), `programs/blitz2/tests/host/test_exprtyping.cpp`, `tools/tests/test_exprmatrix_model.cpp`; whether `tests/blitz2/expr-modpow2.test.bas:113` (`Data.q 16383.9,-16384.1`) and the corpus literals (`t21_val.bas:39`, `t40_print.bas:107`) are read as a Quick is checked in task 1.1. #1248: its bug-orig tests (the analysis' list: `r.l=4294967296`, `b.b=4294967301`, `r.l=47244640255`, `Data.l 4294967297`, `#c=4294967297`; one literal per file, REPRODUCED before the fix), then `fixed-orig = 1248`, and a regression test of what keeps compiling (`2147483647`, `-2147483648`, `4294967295`, `$FFFFFFFF`).

10. **AB3 mode.** One reader in both modes; a row in `docs/ab3/variant.md` names the deviation from AmiBlitz3 (FFP value cut; wraps of #1248). The oracle preset runs on the `tests/ab3` tests the change touches.

## Risks / Trade-offs

- [Risk] A Quick literal and the same value through a Float differ (`x.q=30000.3` `$75304CCC`, `f.f=30000.3 : x.q=f` `$75304D00`) → inherent: the Float is inexact; named in the spec scenario "A Float keeps its FFP value" and the deviations entry.
- [Risk] The carrier changes folding paths → the host tests of folding and typing and the prev comparison of every test and corpus executable show each changed value; only the literals of task 1.1 may change.
- [Risk] `p5constapply`'s C division for a negative inexact pair (facts §"Not checked") → task 3.3 checks it with a negative 48.16 constant.
- [Trade-off] Values of the original given up for literals it reads without error (30000.3): decided (kind F, D-003); by the scan no CD or Aminet source changes.

## Open Questions

- The value of `Data.b` with a literal that is not whole (`Data.b 2.99999999`: FFP 3.0 today) under the exact reading: task 1.1 measures the original's rule for a non-whole `Data.b` value and the plan follows it with the exact digits. Answered: reports/literals.md (the original cuts the magnitude towards zero, the minus applied after: `Data.b 2.5` 2, `-2.5` -2, `2.999999` 2; the port now reads `Data.b 2.99999999` as 2).

## Findings of the implementation

- **The digits (task 2.1).** `fetchdec` keeps the significant digits of a literal in a buffer of 40 (`decbuf`, beside `decsig`), the digits beyond counted with a "not 0" bit; `decq48` takes the whole part (16 and more whole digits: beyond 2^47) and the first 16 fraction digits after the exponent from it and calls `exprarith_dec_q48`. This is decision 1 with the split made when the value is needed (the exponent is read after the digits). `exprarith_dec_q48` takes a rest bit beside the digits (as `exprarith_dec_ffp`) and reports the new flag `EXA_INEXACT`.
- **Which reading is exact.** `decvalid` marks a number as a decimal literal read by `fetchnum`/`fetchfrac`; a value `evalconst` computed (`constotype`) keeps the FFP path of `quickconst` (#13, #1070).
- **Saturation (decision 3).** Under a Quick type so far a literal of 32768 and more stays a Float in the build's code (as the original's `numdofloat`); the conversion to the Quick destination saturates (`$7FFFFFFF`, `$80000000`), so `q=32768.0` and `q=40000.5` give the spec's values without a new path.
- **Data.q (the user's decision of 2026-12-03, "#1250 review").** `Data.q` with a point is valid from -32768 up to below 32768 by its written value (`quickexact`: the cut value below 32768, or -32768 exactly when negated and exact); a value outside is a Float there, which `dodata` refuses as "Bad Data", as the original does (`Data.q 32768.0`, `-32768.00001`, `40000.5`). The first version of the fix saturated `Data.q` (as #1070's clamp did); the spec's saturation requirement no longer names `Data.q`, a requirement of its own does.
- **The class rule (decision 5).** `cls_pcq` (a literal with a point whose digits are below 2^47) replaces `cls_pcfits` only beside a Quick-class operand of `+ - * / Mod` or a comparison; the operator tells such a literal so (`CS_Q48`, also through a unary minus and for the root of a 48.16 `Case`). At a bit operator a literal of 32768 and more stays a Float, which the operator refuses (`q AND 40000.5`, the user's decision of 2026-12-03; the first version made it Quick class there). `cls_big` makes a whole literal from 2^31 to 2^47-1 Quick class at the same operators. The matrix model (`pc_q48`, `wc_big`, `SIB_Q48`) has the same rule.
- **Exactness by the digits (decided 2026-12-03, "Neue Prüfung behalten").** Whether a literal with a point is exact in 16.16 is judged on all its digits (`EXA_INEXACT`), without the limit of 12 fraction digits of `litinexact`: `0.0000152587890625` is a Quick (`w AND 0.0000152587890625` 0, `l/0.0000152587890625` 196608 for `l=3`; test `literal-exact-digits`, `extension = 1250`, the original's refusal its declared deviation (the user's decision of 2026-12-03, "#1250: literal-exact-digits an extension; merge"); the original refuses the literal, #1239).
- **The Case (decision 5).** `p5caseconst` was not extended: a literal Case of a 48.16 `Select` (`docase` sets `evalcase48`; the root is classed as beside a Quick) whose value is beyond 32 bits is loaded as the 48.16 pair (`p5constapply` with take 0) and compared as the Select's pair (`P5C_PAIR`, `selq48case`'s run-time compare). Without it the pass made such a Case a Float (`const_type`), and `Case 5368709117.5` matched 5368709117 in FFP.
- **A whole literal whose shifts overflow** (`9999999999`, refused by the reader before) is left to the pass when the pass takes the constant (`p5takesconst`) and refused by `p5end` unless it is a 48.16 constant (`p5wideok`) or when the pass gives up; elsewhere the reader refuses it at once, as before. #1248 extends this to every literal from 2^32.
- **#1248 (decision 6).** `fetchnum` takes the written value of a whole literal from the digits (`decq48`): from 2^32 it is left to the pass (`p5lit.wide`) or refused at once where the pass does not take the constant (`Data`, `p5takesconst` false in `constmode`); beyond 2^47-1 it is refused at once everywhere. Measured with blitz2 2.10 (and the port before): `r.l=4294967296` 0, `b.b=4294967301` 5, `r.l=47244640255` -1, `Data.l 4294967297` 1, `#c=4294967297` 1, `r.l=5368709117` 1073741821; `x.q=q+140737488355328` "Numeric Over Flow".
- **Test expectations that follow the class rule.** `expr-q48-bigconst` `div_gt`: `99898.5` beside a Quick is a 48.16 constant, the 48.16 quotient -0.99998999 is rounded down to -1, so `(l+q-lx)/99898.5>-1` is false (it was a Float); accepted by the user on 2026-12-03 ("Ja, so lassen"). `expr-constmod-exact` does not change (`100000.5 Mod 3`: the other operand is whole, the literal stays a Float), unlike the expectation of task 3.3.
