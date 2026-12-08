; expr-float-point-compare (#1243) - a bit operator, shift or NOT under a
; Float destination or a Float parameter whose operand is a comparison
; with a constant with a point.  The typing refuses a constant with a
; point as an operand of such an operator under a Float destination (the
; decision of 2026-11-28), but its search went into the comparison too and
; so refused rf.f=vw AND (vq>0.5) with "Illegal Operator for Type"; with a
; variable instead of the constant the line compiled.  A port bug of the
; expression typing, not of the original.
; Correct: a comparison's result is a whole boolean; its operands are no
; operands of the bit operator (spec compiler/expression-types, "Bit
; operators take the whole part of a fraction"), the lines compile and
; give the original's values (vw=3, vq=2.75, vf=2.6), but for the Float
; sum: rf.f=vf+(vw AND (vq>0.5)) is 5.6 (2.6+3), where the original gives 5
; (a comparison in a Float sum, as rf.f=fh+(l1=l1) of #1182, fixed in the
; port).  A constant with a point in an arithmetic operand of the bit
; operator is the Quick variable of its value since the user's decision
; of 2026-12-08 ("Wie Quick-Variable"): the data source point_in_arith.bas
; compiles (its value 3.0: expr-tsr-bitop-float; the original refuses it,
; which this test, of a port bug, does not compare).
Function.f fnf{x.f}
  Function Return x
End Function

!TestBatchInit
  vw.w=3 : vq.q=2.75 : vf.f=2.6 : kq.q=0.5
  rf.f=0 : rq.q=0
!EndTestBatchInit

!TestCase{point_constant_in_the_comparison}
  rf=vw AND (vq>0.5)
  !CheckFltNear{rf,3.0,0.000001,"and_compare_right"}
  rf=vw AND (0.5<vq)
  !CheckFltNear{rf,3.0,0.000001,"and_compare_left"}
  rf=(0.5<vq) AND (1.5>vq)
  !CheckFltNear{rf,0.0,0.000001,"compare_and_compare"}
  rf=NOT (vq>0.5)
  !CheckFltNear{rf,0.0,0.000001,"not_compare"}
  rf=NOT (vq<0.5)
  !CheckFltNear{rf,-1.0,0.000001,"not_compare_false"}
  rf=vw AND (vf>2.5)
  !CheckFltNear{rf,3.0,0.000001,"and_float_compare"}
  rf=vf+(vw AND (vq>0.5))
  !CheckFltNear{rf,5.6,0.00001,"in_a_float_sum"}
  rf=vw LSL (vq<0.5)
  !CheckFltNear{rf,3.0,0.000001,"lsl_compare"}
  rf=fnf{(vq>0.5) AND vw}
  !CheckFltNear{rf,3.0,0.000001,"float_parameter"}
!EndTestCase

!TestCase{unchanged_lines}
  rf=vw AND (vq>kq)
  !CheckFltNear{rf,3.0,0.000001,"and_compare_variable"}
  rf=vw AND (vw>1)
  !CheckFltNear{rf,3.0,0.000001,"and_compare_whole"}
  rq=vw AND (vq>0.5)
  !CheckQEq{rq,3,"quick_destination"}
!EndTestCase
