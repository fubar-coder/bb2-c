# Slice 3: Division by Zero from the pass (task 4.1)

Base main 80e346690; prev = 80e346690 with `PREV_NOTLARGER=ON`, no
`PREV_GROW`. The list: `prev-intended/4.1.txt`. The findings: design.md,
"Findings of task 4.1".

## Size of `blitz2-compiler`

| | bytes |
|---|---|
| before (80e346690) | 219,256 |
| after | 220,228 |
| difference | +972 |

The estimate of design D5 was +150 to +300. Above it: `p5divearly` (the
immediate criterion on the pass's tree, 382 bytes, already written with a
Word walk and a table for the comparisons), `p5divcheck` and
`exprtyping_divzero` (the check at the end of the expression), and the old
body of `p5divzero`, kept as `p5divbuild` for the trees the classes do not
type (design.md, "Findings of task 4.1"); it goes with `p5buildval` and
`p5ffpbuild` in task 5.2.

## The moved errors

`const-eval-errors` (all others unchanged):

| source | before | after |
|---|---|---|
| `first-div0-type` `a.l=1/(1/2)+1.5+nofunc{}` | error 2 Division by Zero | error 2 Procedure not found |
| `first-div0-wholetype` `a.l=1/(1/2)+nofunc{}` | error 2 Division by Zero | error 2 Procedure not found |
| `first-div0-beyond` `a.l=1/(100+28-128)+nofunc{}` | error 2 Division by Zero | error 2 Procedure not found |
| `first-div0-point` `x.f=1/(0.1*3-0.3)+nofunc{}` | error 2 Division by Zero | error 2 Procedure not found |
| `div0-point-exact` `x.f=1/(0.1*3*10-3)` | error 3 Division by Zero (line 3's `1/0`) | error 2 Division by Zero |

New sources (the commit before in brackets): `div0-point-quick`
`x.q=1/(0.1*3*10-3)` (compiles), `div0-point-mod`
`x.f=10 Mod (0.1*3*10-3)` (compiles), `div0-point-sum`
`x.f=a.l+1/(0.1*3*10-3)` (compiles), `div0-fallback`
`x.f=1/(1E-6*1E-6*1E-6*1E-6-1E-6*1E-6*1E-6*1E-6)` (Division by Zero),
`div0-compare` `If 1/(0.12345678=0.12345678*0.22345678) Then End`
(Illegal Operator for Type), `div0-string-tree`
`If a$="x" AND 1/(1/2) Then End` (Division by Zero); each "error 2
Division by Zero" now. `const-fold-values` case `divisor_exact_zero`
removed (`div0-point-exact` takes its place).

## The checks shown to fail without their `divzeroerr`

Scratch builds, not committed:

- `p5divcheck`'s `divzeroerr` disabled: `const-eval-errors` fails in
  `div0-point`, `div0-point-exact` (error 3), `div0-type-long`,
  `first-div0-type-hash`, `div0-point-quick`, `div0-point-mod`,
  `div0-point-sum`, `div0-fallback` (ok), `div0-compare` (Illegal
  Operator for Type), `div0-string-tree` (ok).
- `p5divzero`'s immediate `divzeroerr` disabled: `const-eval-errors`
  fails in `div0-asm`, `div0-asm-not`, `first-div0-float`,
  `first-div0-mod`, `first-div0-name`, `first-div0-string`,
  `first-literal-div0`, `first-div0-func`; `expr-errors` in `div0name`.

## prev

`ctest -R 'prev|corpus|compiler_|site_examples|ted_ab'` (1,591 tests):
only `blitz2_const_eval_errors_prev` differs, in the nine data sources of
the list (the moved errors above and the new sources the prev compiler
compiles or refuses otherwise); with the list the test passes. No
executable changed or grew; `prev_results` (libraries, files TED writes),
`corpus_cd_prev`, the corpus and the site examples pass. No source of the
sets (corpus, CD, site examples) newly errors. The one other failure of
the run, `bug_orig_compiler_panic_remtask__lock_after_panic`, is an open
bug-orig test (fails on purpose).
