; expr-float-point-compare.test/point_in_arith.bas: a constant with a point
; in an arithmetic operand of AND stays refused under a Float destination
; (the decision of 2026-11-28; the original refuses it too)
vw.w=3
vq.q=2.75
rf.f=vw AND (vq+0.5)
NPrint rf
End
