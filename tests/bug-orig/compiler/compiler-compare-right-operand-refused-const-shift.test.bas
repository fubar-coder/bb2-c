; compiler-compare-right-operand-refused-const-shift (#1182) - a point
; constant as the left operand of a shift whose right operand is a
; comparison, under a Float destination.
; BUG(orig) (#1182): the comparison's boolean is a Word, and the left
; operand is converted down to Word before the operation: with l1=3
; rf.f=1.5 LSL (l1<>l1) computes 1 LSL 0 and gives 1.
; Correct: a point constant shifted under a Float destination is refused
; (decision 2026-11-28): a Float has no shift, so the expression is
; refused with "Illegal Operator for Type" (spec
; compiler/expression-types).
!TestCase{compare_right_shifted_constant}
  l1.l=3 : rf.f=0
  rf=1.5 LSL (l1<>l1)
  !CheckEq{rf,1,"rf_lsl_compare"}
!EndTestCase
