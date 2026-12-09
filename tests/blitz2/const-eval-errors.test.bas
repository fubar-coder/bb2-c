; const-eval-errors - the errors of the constant evaluations (spec
; compiler/expression-types, "A constant evaluation keeps its values and
; errors", and compiler/expression-limits, "The first of two errors is
; reported"; OpenSpec change single-expression-emitter, task 4.1, its
; inventory reports/constants.md): the data sources of
; const-eval-errors.test/ each have one or two errors in a # constant, a
; CNIF condition, an operand of the inline assembler, the size of a
; NewType field, Dcb, a ~ constant or an expression; each compile ends
; with the first one, message and line (asserted in
; const-eval-errors.test.toml): a library a constant evaluation may not
; use ("Illegal Constant Expression": mathffp's, modlib, compilerlib), a
; value that is not whole ("Illegal Constant Expression", the data sources
; frac-*: #c=1.9, #c=Pi, #c=1.5 LSR 1; #1297, as the originals; also
; negated: #c=-1.5, #c=-Pi, #1296), a
; division of constants by 0 ("Division by Zero"), a literal beyond 32
; bits ("Numeric Over Flow"), an operand of the assembler beyond its
; field ("Illegal Displacement"), an operator a type has none of, a
; string or a variable in a constant.  The case here compiles the forms
; without the errors.
; Correct: each compile reports the first error, the error the previous
; compiler reports (a value that is not whole: the originals' error); the
; case gives its values.
#c1=1*2+3
#c2=10/(3-2)
!TestCase{without_errors}
  !CheckEq{#c1,5,"sum"}
  !CheckEq{#c2,10,"quotient"}
!EndTestCase
