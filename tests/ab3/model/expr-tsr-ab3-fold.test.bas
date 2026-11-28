; expr-tsr-ab3-fold (#1229, #1233; type-system-rework task 3.4) - AB3 mode
; folds a constant expression to the value of its variable form, as blitz2
; does (spec compiler/expression-types, "A constant expression gives the
; value of its variable form" and "Both compiler modes follow the rework's
; rules"): each case checks the constant form and the variable form (each
; constant a variable of its type) of the cases of the tests/blitz2 tests
; expr-fold-mod-division and expr-fold-shift.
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

; a constant shift as the 68000 shifts (#1233)
!TestCase{ab3_fold_shift}
  b8.b=8 : b1.b=1 : b40.b=40
  xl.l=-8 ASR 40
  !CheckEq{xl,-1,"x_asr_constants"}
  yl.l=-b8 ASR b40
  !CheckEq{yl,-1,"y_asr_variables"}
  xl=-8 LSR 1
  !CheckEq{xl,32764,"x_lsr_constants"}
  yl=-b8 LSR b1
  !CheckEq{yl,32764,"y_lsr_variables"}
!EndTestCase
