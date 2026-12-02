; compiler-compare-right-operand-refused-const-param (#1182) - a Float
; constant as left operand of a bit operator whose right operand is a
; comparison, as the argument of a function with a Float parameter.
; BUG(orig) (#1182): the comparison's boolean is a Word, and the left
; operand is converted down to Word before the operation: with l1=3
; fnf{1.5 AND (l1=l1)} computes 1 AND -1 and passes 1.
; Correct: a Float constant is refused as a Float variable is
; (compiler-compare-right-operand-refused): a Float has no AND, OR, EOR
; or shift, so the expression is refused with "Illegal Operator for Type"
; (spec compiler/expression-types).
Function.f fnf{x.f}
  Function Return x
End Function
!TestCase{compare_right_float_constant_param}
  l1.l=3 : rf.f=0
  rf=fnf{1.5 AND (l1=l1)}
  !CheckEq{rf,1,"param_and_compare"}
!EndTestCase
