; compiler-compare-right-operand-refused-const (#1182) - a Float constant
; as left operand of a bit operator whose right operand is a comparison.
; BUG(orig) (#1182): the comparison's boolean is a Word, and the left
; operand is converted down to Word before the operation: with l1=3
; rf.f=1.5 AND (l1=l1) computes 1 AND -1 and gives 1.
; Correct: a Float constant is refused as a Float variable is
; (compiler-compare-right-operand-refused): a Float has no AND, OR, EOR
; or shift, so the expression is refused with "Illegal Operator for Type"
; (spec compiler/expression-types).
!TestCase{compare_right_float_constant}
  l1.l=3 : rf.f=0
  rf=1.5 AND (l1=l1)
  !CheckEq{rf,1,"rf_and_compare"}
!EndTestCase
