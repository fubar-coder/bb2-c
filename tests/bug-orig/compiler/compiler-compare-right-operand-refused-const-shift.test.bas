; compiler-compare-right-operand-refused-const-shift (#1182) - a point
; constant as the left operand of a shift whose right operand is a
; comparison, under a Float destination.
; BUG(orig) (#1182): the comparison's boolean is a Word, and the left
; operand is converted down to Word before the operation: with l1=3
; rf.f=1.5 LSL (l1<>l1) computes 1 LSL 0 and gives 1.
; Correct: the shifted constant is the Quick variable of its value and
; keeps its fraction bits (the user's decision of 2026-12-08, "Wie
; Quick-Variable"; spec compiler/expression-types, "A shift count is a
; whole number", scenario "A constant with a point as the shifted
; operand"): 1.5 LSL 0 is 1.5 (its variable form under a Float
; destination: expr-tsr-shift-float).
!TestCase{compare_right_shifted_constant}
  l1.l=3 : rf.f=0
  rf=1.5 LSL (l1<>l1)
  !CheckFltNear{rf,1.5,0,"rf_lsl_compare"}
!EndTestCase
