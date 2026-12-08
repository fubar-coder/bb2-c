; expr-float-point-compare.test/point_in_arith.bas: a constant with a point
; in an arithmetic operand of AND under a Float destination compiles, the
; Quick variable of its value (the decision of 2026-12-08, "Wie
; Quick-Variable")
vw.w=3
vq.q=2.75
rf.f=vw AND (vq+0.5)
NPrint rf
End
