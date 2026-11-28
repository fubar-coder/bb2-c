; expr-tsr-ab3-fold (#1229; type-system-rework task 3.4) - AB3 mode folds
; a constant expression to the value of its variable form, as blitz2 does
; (spec compiler/expression-types, "A constant expression gives the value
; of its variable form" and "Both compiler modes follow the rework's
; rules"): each case checks the constant form and the variable form (each
; constant a variable of its type) of the cases of the tests/blitz2 test
; expr-fold-mod-division.
; AmiBlitz3's values are the declared deviations of its cells, each with
; the row of docs/ab3/variant.md that records the difference.
; Correct: the values of the spec's scenarios.

; a Mod over a constant division (#1229)
!TestCase{ab3_fold_mod_division}
  b7.b=7 : b3.b=3 : b100.b=100
  xl.l=(7/-3) MOD 3
  !CheckEq{xl,1,"x_constants"}
  yl.l=(b7/-b3) MOD b3
  !CheckEq{yl,1,"y_variables"}
  xq.q=100 MOD (7/3)
  !CheckQEq{xq,0,"x2_quick_constants"}
  yq.q=b100 MOD (b7/b3)
  !CheckQEq{yq,0,"y2_quick_variables"}
!EndTestCase
