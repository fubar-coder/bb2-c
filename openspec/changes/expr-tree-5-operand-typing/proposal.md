# Proposal

## Why

The goal of #1180: the type of an operation depends on the wanted type and on both operands, not on their order. User, 2026-11-21 ("#1178 direction: variant C; expression tree planned"): `base+q*4` must give the same as `q*4+base`, in a later step. Requirement handed from #1178 (2026-11-22, "#1178 Q1"): for #1178 it only matters that after the expression tree 4.5 comes out there (`NPrint 1+1+1+q` with `q=1.5`; 4 until this change). After changes 1-9 the whole expression is a tree before emission; this change replaces the flow typing by operand typing. It is the named change of results of the series.

It also fixes #1183 (bug-orig, compiler, wrong-result; severity proposed 1): since #1177 a comparison compares a one-element left operand with its own value, but a compound left operand (`q*2`, `q+q`), a negated one (`-q`) and a Long constant on the left under a Float context are still evaluated in the type the expression is wanted in, so a Quick inside is cut and the boolean is wrong (`r.l=(q*2>2.5)` with `q=1.5`: 0, expected -1). The change `compare-compound-left` planned that fix on its own; its count (`~/.local/share/bb2-c-work/cmp-compound-1-1/report.md`) showed that the left operand's types are still decided in reading order, before the comparison operator is read, so the fix needs bottom-up typing, which is this change. User decision, 2026-11-24 (`rounds/tree/decisions.md`, "#1183 folded into step 5"): #1183 is folded into step 5; the recorded order "#1180 steps 1-4, #1183, step 5" (`rounds/quick`, 2026-11-22) becomes "steps 1-4, step 5 with #1183". `compare-compound-left` is archived unimplemented (`openspec/changes/archive/2026-11-24-compare-compound-left`).

## What Changes

- **Readable tables of today's type rules first** (user, 2026-11-24): a C tool derives from `exprtype.c` tables per operator group (operator, left type, right type, wanted type -> result type and conversions, the exceptions as notes with their issues, constants and elements in their own table); they go into the docs with a build check that they equal the tool's output. The decision round showed each candidate rule as the same tables beside today's.
- **Operand typing by the decided rule P+** (below): a typing pass over the built tree; bottom-up each node gets the type and format its operands give (operator, left type, right type), top-down the wanted type; neither depends on the order of the operands of `+`, `*`, `AND`, `OR`, `EOR`, the comparisons, nor on the place of a subexpression in a chain.
- **The left operand of a comparison is typed by its own operands**, whatever its shape (compound, negated, a Long constant under a Float context), as the right operand since #1177 (scope (a): every left operand); `-q` already has its raw value (`quick-long-arithmetic`, design decision 7) and stays a scenario as a guard.
- **48.16 intermediates** where a Long is wanted or takes part: a register pair (D0 the low 32 bits, a 16.16 value; D1 the high 32 bits) with a fast path decided at compile time, its arithmetic in an own 68k routine set (an own, faster 48.16 division, aim below libgcc's 3566 cycles); no libgcc or libnix in the libraries.
- **Shared C for the compiler**: `exprtyping.c` (the typing pass as a pure function) and `exprarith.c` (whole, 16.16 and 48.16 arithmetic on `int64_t`, bit-exact with the 68k routines: `qmul`, `qdivide` with its last bit, division by zero, `domodlong`), compiled by blitz2 and the host tests; constant folding of whole, Quick and 48.16 operations in C with `exprarith.c` instead of running the emitted code (byte-identical; Float folding stays as today). The matrix model stays an independent implementation, the oracle of both.
- The bug-fix workflow for the order dependence: one new bug-orig issue, #N (new), "the value depends on the order of the operands", with the table of changed cases (user, 2026-11-24, "expr-tree-5 Q4 batch 1", F4: a new bug-orig issue); the issue is created by the coordinator. One fix commit with `Fixes #N` and `Fixes #1183`; tests `compiler-expr-N-*`; one fix-overview row; #1180 stays the enhancement issue.
- The bug-fix workflow for #1183 (rule 4, spec `testing/bug-fix-workflow`): the BASIC model test `tests/bug-orig/compiler/compiler-compare-compound-left.test.bas/.toml` gets `fixed-orig = 1183` and the originals' values as `compiler=orig195` deviations (no `.expect`/`.orig`); the #1183 part of #1177's kind-F row in `docs/blitz2/deviations.md` becomes its own entry; `BUG(orig) (#1183)` (marker at `ownleft`, `eval.c`) becomes `Fixed (#1183)`; `Fixes #1183`.

## The decided rule P+

Decided by the user on 2026-11-24 (`~/.local/share/bb2-c-work/decisions/rounds/tree/decisions.md`, from "Q*W and Q*L with a 32.16 result" to "expr-tree-5: shared C for typing, arithmetic and folding; task 2.2"; the analysis `~/.local/share/bb2-c-work/expr-tree-5-analysis/report.md`, section 1): the C7 family of rules, C7K-long's skeleton ("C7K-long as working assumption") with the analysis's changes 1-8 and the answers F1-F7 ("expr-tree-5 Q4 (P+ round 1)", "(P+ round 2)"): "Result: the rule is P+ (changes 1-8 of the analysis) with these answers." The parts, each with its source, are design decision 6.

- **AB3 mode**: the same rule ("expr-tree-5 Q4 batch 1", F3); the port then differs from AmiBlitz3 there (`docs/ab3/variant.md` entry; affected oracle tests marked, counted in task 4.2).
- **Cost**: the measured cycles are accepted, but the implementation still tries to make the slower forms faster, possibly also indirectly by tree optimizations ("expr-tree-5 Q4: cost and the wide division").
- **The wide division**: an own, faster routine: an own 68k routine, no libgcc/libnix. Finding of task 2.1 (`expr-tree-5-rules.md`, "libgcc's 64-bit arithmetic"): libgcc's `__muldi3`/`__divdi3` do not link in a Blitz library by themselves, they call `__mulsi3`, `__udivsi3` and `__umodsi3`, which this toolchain has in libnix13 and libc, not in libgcc; no library of the port links any libgcc routine today (`blitzhelp.h`: "no libgcc in libraries").

## Not in scope

Optimisations the tree allows beyond the ones named in the tasks (#1180 step 6: folding beyond pairs, immediates, register saves; `x/2*2` as an even-number operation, TODO.md); the comparison of strings and the boolean's type in the context (#1177's rule, unchanged); index typing (#1179); string operations.

## Results that change

Named (rule 3), counted by the matrix model with P+ (task 2.2, model fixed for qdivide's last bit and division by zero; `exprmatrix candidates`, rule set `P+`):

- **Matrix cells**: the 723 named cells of `tests/corpus/tests-exprmatrix/named-cells.tsv` (written by `exprmatrix expect`, checked by `exprmatrix_committed`): 199 with another value, 420 that compile now (a constant with a fraction beside `AND`, `OR`, `EOR`, which #1188 and #1179 refused: lifted), 104 refused now (a constant with a point as a shift count); the only matrix cells allowed to change; the bug-orig/fixed tests of these cells.
- **The 376 places of #1178**: none changes value for the random value sets (positive and negative).
- **#1183's count cases**: 2 of 8 change, both fixes (`rq.q=(l1+1>40000)` 0 -> -1, `rf.f=(100000001>l3)` 0 -> -1); `r.l=(w+v>c)`, `r.l=(w-(-v)>c)`, `r.l=(q*1000>50000)`, `rf.f=(l1/3>3.2)`, `rq.q=(l1/3>3.2)`, `rb.b=(b1+b2>150)` keep today's -1.
- **CD**: 8371 expressions in 226 programs retyped by the count of typings (991 in 96 without differences of the record only); 122 expressions in 26 programs newly with a 48.16 operation (39 of them `If`/`Print`); for some random value set 32 expressions in 14 programs change value, with whole values only 4 expressions at two places of one program (QUIKASM.BB2:1068, a Word sum that overflows today, and QUIKASM.BB2:3079 `x.w=((l LSR 3)+1.5)-q`, negative .5 results one lower). The exact list of executables comes from the prev run of task 4.2 (named in `PREV_INTENDED` explicitly, not `ON`).
- `tests/blitz2/quick-arith-long.bas` lines 20/21 (`NPrint 1+1+1+q` 4 -> 4.5, `NPrint w+v+q` 8 -> 8.5); `If` forms change 8 changes (`If l1/3>3.2`, `If w/2>q`, `If w/2*2<>x`, `If w/2*2=q`); `r.l=l+q+p` 13 -> 14; `NPrint q+&l-&l` 1 -> 1.5; `If base<i*4+base` (i=20000) false -> true; `If q=0.1` false -> true; `rb.b=b AND 1.5` compiles (1), `rb.b=b LSL 2.0` (12 today and in the original) and `q LSL 2.0` / `q LSL 2.5` are refused; a 48.16 division by 0 under a Word or Byte destination 32767 / 127 (today -1). CD: none of these forms.
- The 648 matrix cells with a whole-number constant on the left under Float (`df/pf-a/b-agree-01`: the code changes, the values not); `docs/blitz2/expression-types.md`, the bug-orig test `compiler-compare-compound-left` turning FIXED; the generated `docs/blitz2/expression-type-tables.md` (regenerated with the decided rule; its Constants row `2.0` under B changes, F6), the site's "The type of an expression".

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: ADDED the order independence (type and format), the left operand of a comparison, a Quick keeping its fraction, the formats (16.16 and 48.16), rounding once where the result is used, constants with a point, a whole-number subexpression in the fractional format, `Mod` (by 0 as today per type), Quick as a whole number, bit operators taking the whole part of a fraction, shift counts, the 16.16 values pinned as today's, a 48.16 division by 0 in the wanted type's format; MODIFIED "A Quick operand is computed with its fraction", "A Long operand that sets the type itself", "Comparisons that were right keep their results", "No other result changes"; REMOVED "Known limits of the left operand until the expression tree", "The expected type flows as before", "Rounding happens once per operation", "A whole-valued literal stays whole under a Byte type", "A fraction literal with a bit operator under a Byte type is refused", "A bit operator with a fraction constant in a later index is refused".

## Impact

The tool `tools/lib/exprtype_tables/`, `tools/exprtables` and the generated page `docs/blitz2/expression-type-tables.md` with its build check (first group); `tools/lib/exprmatrix/model.c` (the decided rule, `EM_RULES_DECIDED`) and `expect.c` (the named-cell list); `programs/blitz2/src/exprtyping.c` and `exprarith.c` (new, shared with the host tests), `exprtype.c` and its golden table, `exprtree.c`, `eval.c`, the constant folding; the 48.16 routines in `libs/compilerlib`; the matrix's generated tests (`exprmatrix expect`), the #1178 tests; docs, site; `docs/ab3/variant.md` (AB3 mode), the bug-orig test `compiler-compare-compound-left`, `docs/blitz2/deviations.md` (#1183's own entry and the new issue's). After `expr-tree-4b-lookaheads` (archived).

## Decided after task 2.2

`rounds/tree/decisions.md`, "expr-tree-5 after 2.2: 2.0 under bit operators, division and Mod by 0" and "expr-tree-5: bit operators and shifts with fractions; Quick /0; Mod /0" (2026-11-25): `AND`, `OR`, `EOR` and `NOT` take a Quick or a fraction constant on either side with the fraction cut (lifting the refusals of #1188 and #1179 for them); a shift count is a whole constant without a point or a variable or expression of a whole or Quick type (a constant with a point refused, a Quick cut as in the original); a division by 0 gives the largest value in the destination's format with the dividend's sign; `Mod` by 0 as today per type. The #13 row of `docs/blitz2/deviations.md` ("code only") does not hold for `q LSL 2.0` (task 5.1b).
