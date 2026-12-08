; compiler-compare-right-point-and (#1182) - a constant with a point as
; the left operand of AND whose right operand is a comparison, under a
; Float destination and as the argument of a function with a Float
; parameter: rf.f=1.5 AND (l1=l1) and fnf{1.5 AND (l1=l1)} with l1=3.
; The constant is the Quick variable of its value, its whole part 1 taken
; by the AND (the user's decision of 2026-12-08, "Wie Quick-Variable";
; spec compiler/expression-types, "Bit operators take the whole part of a
; fraction"): 1 AND -1 is 1, converted to the Float 1.0; the line gives
; the warning constfrac.  The original gives the same value (it converts
; the 1.5 down to the Word 1 before the operation, #1182, whose fix the
; shift of compiler-compare-right-operand-refused-const-shift shows).
Function.f fnf{x.f}
  Function Return x
End Function

!TestCase{compare_right_point_constant}
  l1.l=3 : rf.f=0
  rf=1.5 AND (l1=l1)
  !CheckFltNear{rf,1.0,0,"rf_and_compare"}
!EndTestCase

!TestCase{compare_right_point_constant_param}
  l1.l=3 : rf.f=0
  rf=fnf{1.5 AND (l1=l1)}
  !CheckFltNear{rf,1.0,0,"param_and_compare"}
!EndTestCase
