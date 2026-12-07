; expr-div0-notree - "Division by Zero" of two constants beside a literal
; beyond the num/den of the typing pass (an FFP value from 2^60 on or
; below 2^-60; OpenSpec change single-expression-emitter, tasks 5.1 and
; 5.2, reports/fallbacks.md): such a literal is a Float node of the pass
; whose exact value it does not know (its FFP value is the build's), so
; the evaluation has the pass's tree, from which a division of two
; constants by 0 is decided (task 4.3).  Before task 5.2 the literal
; left the evaluation without a tree and the division was not reported
; (the original reported it, by running the operands' code): #1288.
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
