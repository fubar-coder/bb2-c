; expr-float-point-compare-ab3 (#1243) - AB3 mode shares the expression
; typing of blitz2 (tests/blitz2/expr-float-point-compare.test.bas): a bit
; operator or NOT under a Float destination or a Float parameter whose
; operand is a comparison with a constant with a point was refused
; ("Illegal Operator for Type"), as the search for such a constant went
; into the comparison.
; Correct: the lines compile and give their whole values (vw=3, vq=2.75,
; vf=2.6), converted to Float at the end.
Function.f fnf{x.f}
  Function Return x
End Function

!TestBatchInit
  vw.w=3 : vq.q=2.75 : vf.f=2.6
  rf.f=0
!EndTestBatchInit

!TestCase{ab3_point_constant_in_the_comparison}
  rf=vw AND (vq>0.5)
  !CheckFltNear{rf,3.0,0.000001,"and_compare_right"}
  rf=vw AND (0.5<vq)
  !CheckFltNear{rf,3.0,0.000001,"and_compare_left"}
  rf=(0.5<vq) AND (1.5>vq)
  !CheckFltNear{rf,0.0,0.000001,"compare_and_compare"}
  rf=NOT (vq>0.5)
  !CheckFltNear{rf,0.0,0.000001,"not_compare"}
  rf=vw AND (vf>2.5)
  !CheckFltNear{rf,3.0,0.000001,"and_float_compare"}
  rf=fnf{(vq>0.5) AND vw}
  !CheckFltNear{rf,3.0,0.000001,"float_parameter"}
!EndTestCase
