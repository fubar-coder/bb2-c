# The evaluations the typing pass refuses (task 5.1)

The inventory of the evaluations whose code is still the build's (the
pass refuses them, `p5begin`/`p5end`) and of the constant evaluations
whose value is still computed by running code (`constpcat`), on main
2ecacf976 (after slice 3), and the tests that reach each case.

## Method

A debug counter, not committed (a scratch diff of `eval.c`, `libcall.c`,
`compile.c`, `clirun.c` and the runners): `p5end` recorded each refused
evaluation with its reason (the first of the refusal's conditions that
holds; for a mark without a tree the `p5fail` that set it), the type
asked for, the type the build got and whether no type was asked (`unk`);
`evalconst2` recorded each run of the code (`constpcat`); the end of each
compile the number of evaluations the pass took. The compiler appended
the records to `CORPUS:p5count.log` of its volume, the runners collected
the files before they removed a work directory. Runs: `ctest --preset
all` (2,915 of 2,915 passed with the counter) and `ctest --preset
bug-orig` (19 of 26 fail on purpose, as without it). Counted: 4,389
compiles of the port's compiler (the prev build has no counter): 715 CD
sources (`corpus_cd`; AB3 mode is suspended, so `corpus_cd_ab3` is not
built), the corpus with and without runtime error checking (74 and 138),
the site examples (136), the drivers and data sources of the tests
(3,326). An evaluation compiled twice (a constant evaluated on each
pass) is counted twice.

The pass took 1,335,141 evaluations. It refused:

| Case | Refused at | Evaluations (of them CD) | Compile units | Example | Test that reaches it |
|---|---|---|---|---|---|
| an operand of the inline assembler (`constmode`) | `p5end` | 163,999 (16,576) | 2,574 | `MOVEQ #2*3+1,d0` | const-eval (assembler), const-eval-errors (lib-asm, div0-asm, over-moveq) |
| a string expression (a string asked for, or a string result) | `p5end`: `asked > T_FLOAT`, `p5hasstr` | 104,956 (12,619) | 3,505 | `a$=a$+b$` | expr-strings, every `NPrint "..."` |
| a string comparison in a numeric expression | `p5end`: `p5hasstr` | 3,307 (607) | 258 | `NPrint "w ",(a$<b$)*300` (expr-print-cmp-typeword:18); the CD's `QUIKASM.BB2` line 1424 | expr-print-cmp-typeword, expr-strings, the expression matrix (`corpus_exprmatrix_*`), const-eval-errors (div0-string) |
| deeper than `P5DEPTH` (a chain of more than 64 terms) | `p5end`: `root->depth > P5DEPTH` | 34 | 14 | `sum.l = !k1000+!k1000+!k1000` | expr-limits (chain_1000), expr-stack (chain_3000, after) |
| a literal beyond the pass's range (an FFP value from 2^60 on, or below 2^-60: no exact num/den) | `p5elemdone`'s `p5ffpq`, the mark `bad` | 36 | 7 | `f=9E+18` (corpus `t40_print.bas` line 61) | corpus (t40_print), printlib-ffptoascii-tiny-overflow, const-eval (beyond_pass, new), expr-div0-notree (new) |

Not reached by any compile of the sets, and not reachable:

| Case | Why it cannot occur |
|---|---|
| more than `P5MARKS` (48) nested evaluations (`p5over`) | an evaluation nests in another only as an element (an array index, a function's parameter), and the build allows at most 31 pending elements ("Expression too Complex", expr-limits calls32): measured, `a(a(...(1/0)...))` with 30 arrays is "Division by Zero", with 31 "Expression too Complex" (the design's "63 arrays nested in their indexes" does not hold) |
| a `P5STACK` (192) overflow | a pending node of the pass is a pending element of the build, at most 32 over all nested evaluations: `1+a(1+a(...(1/0)...))` compiles with 15 levels and is "Expression too Complex" with 16 |
| an evaluation outside a unit (`p5begin`: `!exprtree_building()`) | `evalbuild` is called by `maineval2` only while a unit is built, else through `evalunit`, which begins one |
| `asked == T_ADDR` | no caller asks for an address: an assignment to a pointer (`*p=&v`) asks for a Long |
| `unk && asked` | the callers with `unk` (`evalu`, `evalu2`, `bakevalu`, `bakevalubefore`: `getap`, If, Case, Select) ask for no type (0) |
| no root (`p5sp` not one above the mark) and the other `p5fail` (`p5pop`, an element without a leaf, a leaf type beyond `T_STRING`, `p5wrap` without its action) | not counted in any compile |

## The code-run fallback of the constant evaluations (`constpcat`)

Reached 0 times in the sets: every constant evaluation (`#` constants,
CNIF, `~`, sizes, Dcb, Ds, the assembler's operands) took the pass's
value (`constknown`, task 4.4). It is reached where the pass has no tree:
a literal beyond its range in a constant evaluation (`#b1 =
5000000000000000000.0`, `MOVE.l #5000000000000000000.0,d0`; both give 0,
as with the original compilers, whose code `SPFix` the value). The new
case `beyond_pass` of const-eval pins these values (passes on 2ecacf976,
also in its `_originals` cell); task 5.4 removes `constpcat` once the
pass has the tree for such a literal.

## "Division by Zero" without a tree of the pass

Since task 4.3 a division of two constants by 0 is reported from the
pass's subtree (`p5divzero`); an evaluation without a tree reports none.
The routes the round entry and tasks.md name for it (more than `P5MARKS`
nested evaluations, a `P5STACK` overflow) cannot occur (above). The route
that occurs is the literal beyond the pass's range: its evaluation is
marked bad, and a division of constants beside it is not reported:
`x.f = 5000000000000000000.0 + 1/0` and `x.f = 0.0000000000000000001 *
(2/(1-1))` compile without an error. In a constant evaluation the
literal cannot stand beside a division: its operator is a Float
operation, "Illegal Constant Expression" before the division is read
(`#c=1.5+1/0` too). The test expr-div0-notree (label `bug-port`, in the
preset `bug-orig`) requires "Division by Zero" at the line of each and
fails on 2ecacf976; task 5.2 gives such a literal a tree (and so makes it
pass).

## What slice 4 takes from this

- 5.2: the depth (the walks along the left operands); the literal beyond
  the pass's range as a node of the tree (expr-div0-notree passes). The
  marks and the pending stack need no new bound: their limits cannot be
  reached (above); D6's choice between the arena and a raised bound is
  measured and named in the slice's report.
- 5.3: the string comparison as a leaf (the only frequent refusal of a
  numeric evaluation); `T_ADDR`, `unk && asked` and an evaluation outside
  a unit have no caller: their conditions go (an address as a Long, no
  type asked as `want = 0`), without a test that reaches them.
- 5.4: `constpcat` is reached only by the literal beyond the pass's
  range; with its tree (5.2) the code-run path has no case left.
- Strings and the assembler's operands stay refused by the pass (D1; the
  assembler's operands have no code, only the value of the pass's tree).
