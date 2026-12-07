# Slice 4, rest of task 5.4: what it can still save

Read-only analysis of d31f0bf4c (an analyst's report, 2026-12-07; line
numbers are d31f0bf4c's). Figures are measured where marked, else
estimates.

**Bottom line:** the rest of 5.4 can bring `blitz2-compiler` from 220,160
to about 218.1 KB with low risk, and to about 216.5-217.4 KB with the two
risky parts: still +3 to +4.7 KB against e80cc740a (213,460). The
design's -3.5 to -5 KB is not reachable.

## Method

- `git archive d31f0bf4c`, built once with the `amiga` preset (LTO, -Os);
  `blitz2-compiler` 220,160 bytes, as in `slice4.md`.
- Function sizes from the LTO link's ltrans assembly (`-save-temps`, each
  function label made global, `nm -n` deltas); the linked program's symbol
  table lacks 393 static functions. Frames from `-fstack-usage`.
- Removals measured as cumulative trial edits of `eval.c` (sizes only;
  nothing run). For question 2 also 85616252b and 2352d4e69 (216,996 and
  219,372).

## Question 1: what the rest of 5.4 can save

| Routine | Size (LTO) | Note |
|---|---|---|
| `binopact` (with `operate` inlined) | 438 | |
| `compareop` | 132 | |
| `mixedop` | 676 | handler part about 140 |
| `cmplq` | 408 | the pass's code, stays |
| `convprep` / `opprep` / `overuse` | 448 / 380 / 38 | |
| `negemit` / `notemit` / `cutact` | 92 / 56 / 6 | |
| `rawcut` / `rawcutact` | 26 / 22 | |
| `evalbuild` | 5,972 | `p5end`, `binopbuild`, `cmpconst`, `ownleft`, `idxnarrow` inlined |
| `p5buildval1` | 3,122 | `p5libmul` and the `exprfold_libdep` branch inlined |
| `p5nofold` | 86 | |

Cumulative trial edits from 220,160:

| Step | Edit | Size | Delta | Figure |
|---|---|---|---|---|
| E0 | `p5end` noinline (user's decision) | 219,492 | -668 | measured |
| E1 | `idxnarrow`, `rawcutact` and their use in `evalbuild` (eval.c:1187-1191) removed | 219,296 | -196 | measured |
| E2 | `operate` reduced to strings, `compareop` gone, `mixedop`'s handler part gone (eval.c:1445-1488, 2365, 2184-2200) | 218,596 | -700 | measured; needs E3 first |
| E3 | Long Mod of constants and lmullib's product folded in C: `p5libmul`, the `exprfold_libdep` branch (eval.c:5893-5907), `p5nofold`, `!p5nofold(p)` at eval.c:8731, the Long Mod part of the nocando at eval.c:1795 | 218,028 | -568 | measured; about -420 `p5libmul`, about -150 the Mod part |
| E5 | D7 upper bound: `convprep` only "Can't Convert Types", `opprep` only "Illegal Operator for Type" plus `strcomp`, `binopprep` without `tokuse` | 217,116 | -912 | upper bound |
| E4 | `cmpconst` and `ownleft` stubbed to FALSE | 216,400 | -716 | upper bound |

What stays, and replacement costs (estimates):

- `negemit`, `notemit`, `cutact` stay: `recordact` runs them outside a
  unit (eval.c:283-295); about 150 bytes.
- `mixedop`'s switch and `cmplq` stay (the pass's code, eval.c:8030,
  7932); the design's "-1,360 (mixed)" was never available.
- `doop`, the handlers, `convtype`/`convtypef`, `modpow2right` stay
  (`p5doop`, eval.c:6647, 7589).
- E2 needs a Float Mod fold too (SPFix of both through the FFP table, then
  the Long Mod): +60 to +120 bytes.
- Not checked: that no other operator subtree keeps `P5F_BUILD`
  (eval.c:8731-8736); an `interr2` in the reduced `operate` over the prev
  set settles it.
- E5 is an upper bound: the library check of constant evaluations works
  through `tokuse` in `cfetchmode` and must be restated in the pass; the
  pass's preparation must cover every routine its conversions call with
  runtime error checking (`overuse`, `relockeep`). Replacement +150 to +400,
  net -500 to -750; changes library order and drops libraries in many
  executables.
- E4 is an upper bound: the flags (`ELF_FFP`, `ELF_DROP`, `EXF_ABSORBED`,
  the constant in the compared type) change the leaves' code; replacement 0
  to +300, the `blit`/`bcst`/`bconv` bookkeeping in `recordact`
  (eval.c:303-323) perhaps another -100 to -150; net -400 to -800, low
  confidence.

Range: firm part (E0-E3 plus the Float Mod fold) about -2,050 bytes, near
218.1 KB (size: high confidence; "no other `P5F_BUILD` case": medium).
With D7 and `cmpconst`/`ownleft` a further -0.9 to -1.5 KB, 216.6 to
217.2 KB (low confidence).

Side finding: in a build of d31f0bf4c unchanged, `evalbuild`'s frame is
already 264 bytes with `p5end` inlined (208 at 2352d4e69 and 85616252b).
0e1bf16db (`p5end` noinline) brings it to 84; `compiler-expr-depth`
passes there.

## Question 2: can 5.2's walks be more compact?

| Walk | Before | After (parts) | Delta |
|---|---|---|---|
| `typed` | 3,340 | 2,700 + `typed_bin` 1,110 + `typed_compare_end` 252 | +722 |
| `cls_of` | 1,874 | 486 + `cls_node` 1,696 + `cls_largs` 172 | +480 |
| `frac_value` | 1,252 | 190 + `frac_pre` 460 + `frac_post` 468 + `frac_shift_post` 416 + `frac_right` 102 | +384 |
| `p5apply` | 2,922 | 174 + `p5applypre` 200 + `p5applypost` 1,614 + `p5binpre` 1,100 | +166 |
| `cls_val` | 3,382 | 218 + `cv_node` 3,312 | +148 |
| build's values (`p5foldchain`, `p5known`, `p5buildval`, `p5ffpbuild`) | | | +216 |
| memos and small ones | | | about +240 |

The growth is the price of the split (duplicated prologues, state as many
scalars, state in `n->fr`). Possible reductions, estimates: one generic
driver with callbacks -100 to -250; split state through `n->fr` or a
struct -60 to -150; fewer `noinline` parts -30 to -80 each but 100 to 300
bytes more per right-nesting level (6 to 19 KB of the 32 KB stack at
`P5DEPTH` 64): not compatible; the `p5foldchain` pattern fits only
`cls_val` (+148); the memos keep long chains linear and stay. Realistic
total -200 to -500 at 1 to 2 implementer runs plus a new stack proof.

## Question 3: the Mod subtrees and `p5libmul`

Facts:

- The Mod core exists in C in the compiler and is host-tested:
  `exprarith_whole(ETO_MOD, ...)` models `domodword`/`domodlong` (floor Mod,
  exprarith.h:51-62); the build's value model calls it for a Long Mod
  (eval.c:5909-5917); only the fold is off (`p5nofold`, eval.c:8731;
  exprfold.c:361).
- Byte and Word Mod of constants are already folded by the port's rule
  with either modlib.
- `exprarith_whole` MUL Long is the product modulo 2^32, `exprarith_q16`
  MUL is qmul; `#m=196608*30000` and the folded `f=196608*30000` already
  give 1603272704 with either lmullib; only the inline-assembler operand
  goes through `p5libmul`.
- The library entries `domodword`, `domodlong`, `domodfloat`
  (modlib.c:120, 184, 253) and `lmultiply`, `qmultiply` (lmullib.c:61,
  161) are hand assembler for speed; only `domodquick` is C on an
  always-inline core (`mod_w`, modlib.c:64, 156-160).

The register question: a C entry with `BL_REG(d0)`/`BL_REG(d1)`
parameters and `BLITZ_ALIAS(entry, cfunc)` is the entry itself; an
always-inline core is inlined into it, result in d0; GCC's callee-saved
set meets the operator contract. Costs of a C core inside the library:
speed (`mod_w` saved d2: "28 of the 40 cycles", budgets.txt 592, 664); a
32-bit `/` or `%` in a library is a libgcc call, a link error with
`-nostdlib -ffreestanding` (cmake/BlitzLibrary.cmake:102-105, 211), and
`domodlong` calls `ldivide`/`lmultiply` by token, which the host cannot
express; every executable with a Mod or a product changes; LTO for
libraries adds nothing over a header and conflicts with
`-fno-toplevel-reorder`. So the header is sensible as the reference core
for the compiler and the host tests, which `exprarith.c` already is;
moving it to `shared/` saves no compiler bytes.

| Option | Values with both library sets | Removes the build's operator code | Compiler size |
|---|---|---|---|
| (a) no fold, the pass writes the run-time modlib call | all kept | yes | about -550 to -650 |
| (b) fold by calling the loaded modlib at compile time | not feasible (token JSRs resolved only at link, eval.c:2640; no `LIBF_CONSTOK`) | - | - |
| (c) fold in C by the port's rule (`exprarith`) | port's libraries kept; with the CD's, 10 cells change | yes | about -750 |

Changes with (c):

- `tests/bug-orig/compiler/compiler-expr-1235-dl-b-01` and `-pl-b-01`: 5
  cells each (`...-mod-cb-cw-B`, `cb-cl`, `cw-cb`, `cw-cl`, `cl-cb`) move
  from `[deviations."libs=cd"]` to `[deviations."compiler=orig195,libs=cd"]`.
- No other test has a constant-constant Mod cell under `libs=cd`.
- The generator: `tools/lib/exprmatrix/model.c` (`lib_modl`, line 563) and
  `tools/tests/test_exprmatrix_model.cpp` learn "a constant Long Mod of the
  port's compiler is the floor Mod, also with cd".
- Executables with a constant Long or Float Mod change (a move instead of
  two moves and a call): a `PREV_INTENDED` list, all smaller or equal.
- The fold differs from the original compiler with the original modlib
  only for a negative divisor (#1197/#1198, `modlib-mod-negative-divisor`).

lmullib the same way: the `exprfold_libdep` branch (eval.c:5893-5907),
`p5libmul` (5799-5808), `exprfold_libdep` (exprfold.c:387) and
`tokeroutine`'s use from the fold go (about -420, inside E3); `callregs`
stays. `tests/bug-orig/libs/lmullib-cross-swap`:
`check.constant_product.assembler` moves from `[deviations."libs=cd"]` to
`[deviations."compiler=orig195,libs=cd"]`. `reports/constants.md` (68-72,
123-128) and D4 change from "calls that library's routine" to "the port's
rule in C".

## Question 4: reachable net size, recommendation

| State | `blitz2-compiler` | Against e80cc740a |
|---|---|---|
| d31f0bf4c | 220,160 | +6,700 |
| Firm part (E0-E3, Float Mod fold) | about 218,100 | about +4,650 |
| Plus D7, `cmpconst`/`ownleft` | 216,600 to 217,200 | +3,100 to +3,750 |
| Plus walk compaction | 216,100 to 217,000 | +2,650 to +3,550 |

Recommendation: finish the firm part of 5.4 (E1-E3 with option (c), then
E2), move D7 and `cmpconst`/`ownleft` to a later change or drop them, do
not compact the walks for size. Not analysed: the code that reproduces
the build's constant values (`p5buildval1` 2,742 after E3, `p5ffpbuild`
614, `p5constkeep`/`p5constlowered`/`p5constmodfrac`/`p5today`/
`p5todaybin` about 1,130; together about 4.5 KB) exists so a folded
constant keeps the build's value; removing it changes values: a decision
of its own.
