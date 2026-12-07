; expr-div0-notree - "Division by Zero" of two constants in an evaluation
; that has no tree of the typing pass (OpenSpec change
; single-expression-emitter, task 5.1, reports/fallbacks.md): a literal
; beyond the range of the pass (an FFP value from 2^60 on) leaves the
; evaluation to the build's code, and since task 4.3 the division of two
; constants by 0 is decided from the pass's tree only, so the compile
; does not report it (the original did, by running the operands' code).
; The data sources of expr-div0-notree.test/ each have such a division
; beside the literal (one from 2^60 on, one below 2^-60); each compile
; must end with "Division by Zero" at its line (asserted in
; expr-div0-notree.test.toml).  (In a # constant the literal's operator
; comes first: a Float operation there is "Illegal Constant Expression",
; const-eval-errors.)  The case here compiles the form without the
; division.
; Correct: each compile reports "Division by Zero"; the case gives its
; values.
!TestCase{without_division}
  x.f = 5000000000000000000.0 + 1/1
  !CheckEq{x > 4000000000000000000.0,-1,"sum"}
!EndTestCase
