; expr-tsr-ab3-fold (#1225, #1229, #1230, #1233, #1236; type-system-rework
; task 3.4) - AB3 mode folds a constant expression to the value of its
; variable form, as blitz2 does (spec compiler/expression-types, "A
; constant expression gives the value of its variable form" and "Both
; compiler modes follow the rework's rules"): each case checks the
; constant form and the variable form (each constant a variable of its
; type) of the cases of the tests/blitz2 tests expr-fold-division,
; expr-fold-mod-division, expr-fold-compare-point, expr-fold-shift and
; expr-fold-shift-quick.
; AmiBlitz3's values are the declared deviations of its cells, each with
; the row of docs/ab3/variant.md that records the difference.
; Correct: the values of the spec's scenarios.

; a constant division (#1225)
!TestCase{ab3_fold_division}
  q.q=1.25 : b1.b=1 : b3.b=3
  xl.l=1-1.25/3
  !CheckEq{xl,0,"x_constants"}
  yl.l=b1-q/b3
  !CheckEq{yl,0,"y_variables"}
  xq.q=1-1.25/3
  !CheckEq{Peek.l(&xq),38230,"x_quick_constants"}
  yq.q=b1-q/b3
  !CheckEq{Peek.l(&yq),38230,"y_quick_variables"}
!EndTestCase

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

; a comparison of two equal fraction constants under a Quick (#1230)
!TestCase{ab3_fold_compare_point}
  f1.f=0.1 : f2.f=0.1
  xq.q=(0.1=0.1)
  !CheckQEq{xq,-1,"x_constants"}
  yq.q=(f1=f2)
  !CheckQEq{yq,-1,"y_variables"}
!EndTestCase

; a constant shift as the 68000 shifts (#1233)
!TestCase{ab3_fold_shift}
  b8.b=8 : b1.b=1 : b40.b=40
  xl.l=-8 ASR 40
  !CheckEq{xl,-1,"x_asr_constants"}
  yl.l=-b8 ASR b40
  !CheckEq{yl,-1,"y_asr_variables"}
  xl=-8 LSR 1
  !CheckEq{xl,2147483644,"x_lsr_constants"}
  yl=-b8 LSR b1
  !CheckEq{yl,2147483644,"y_lsr_variables"}
!EndTestCase

; a constant shift beside a Quick (#1236)
!TestCase{ab3_fold_shift_quick}
  qa.q=1.25 : qb.q=1.75 : b3.b=3 : c3.b=3
  xw.w=qb+(3 LSR 3)
  !CheckEq{xw,1,"x_word_constants"}
  yw.w=qb+(b3 LSR c3)
  !CheckEq{yw,1,"y_word_variables"}
  xl.l=(qa+(3 LSR 3)>1.5)
  !CheckEq{xl,0,"x_compare_constants"}
  yl.l=(qa+(b3 LSR c3)>1.5)
  !CheckEq{yl,0,"y_compare_variables"}
  xq.q=qa+3 LSR 3
  !CheckQEq{xq,1.625,"x_quick_shift_exception"}
  yq.q=qa+b3 LSR c3
  !CheckQEq{yq,1.625,"y_quick_shift_exception"}
!EndTestCase
