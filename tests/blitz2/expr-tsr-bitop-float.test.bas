; expr-tsr-bitop-float (#1235, type-system-rework) - a bit operator or NOT
; with whole operands compiles under a Float destination (spec compiler/
; expression-types, "Bit operators take whole operands", scenario "Whole
; operands under a Float destination"): its whole result converts to Float
; at the end (rf.f=b AND 1 with b.b=3 is 1.0); a constant with a point is
; the Quick variable of its value (rf.f=vw AND 1.5 1.0); a Float operand
; stays refused (the data source expr-tsr-bitop.test/float_dest.bas).  The
; original refuses the operator under a Float destination ("Illegal
; Operator for Type"): its compile result is the declared deviation of its
; cells.
; Correct: the values of the spec's scenarios.
!TestCase{and_of_whole_under_float}
  b.b=3
  rf.f=b AND 1
  !CheckFltNear{rf,1.0,0.000001,"rf_and"}
!EndTestCase

!TestCase{not_of_whole_under_float}
  w.w=5
  rf.f=Not w
  !CheckFltNear{rf,-6.0,0.000001,"rf_not"}
!EndTestCase

!TestCase{or_beside_float_term}
  b.b=3
  rf.f=(b OR 4)+0.5
  !CheckFltNear{rf,7.5,0.000001,"rf_or"}
!EndTestCase

; Not with a whole operand in a Float sum under a Quick destination: the
; whole result converted by the Float operation that takes it, as under a
; Float destination (type-system-rework 3.1; before: 3.96875, the Not's
; whole value taken as a Float)
!TestCase{not_in_a_float_sum_under_a_quick}
  q=1.5 : f.f=2.5 : b.b=3
  rq.q=q+(f+Not b)
  !CheckQEq{rq,0,"rq_not_in_float_sum"}
!EndTestCase

; a constant with a point as an operand under a Float destination is the
; Quick variable of its value (the user's decision of 2026-12-08, "Wie
; Quick-Variable"; spec scenarios "A constant with a fraction as an operand
; under a Float destination" and "A constant with a point in a comparison
; under a Float destination"): vw AND 1.5 1.0 and Not 1.5 -2.0 (each with
; the warning constfrac), vw AND (vq+0.5) 3.0 (the Quick 3.25 cut to 3, no
; warning: the 0.5 is not an operand of the AND), each as with the Quick
; variable qh=1.5 or qz=0.5
!TestCase{point_constants_under_float}
  vw.w=3 : vq.q=2.75 : qh=1.5 : qz=0.5
  rf.f=vw AND 1.5
  !CheckFltNear{rf,1.0,0,"rf_and_const"}
  rf=vw AND qh
  !CheckFltNear{rf,1.0,0,"rf_and_var"}
  rf=Not 1.5
  !CheckFltNear{rf,-2.0,0,"rf_not_const"}
  rf=vw AND (vq+0.5)
  !CheckFltNear{rf,3.0,0,"rf_and_sum_const"}
  rf=vw AND (vq+qz)
  !CheckFltNear{rf,3.0,0,"rf_and_sum_var"}
!EndTestCase
