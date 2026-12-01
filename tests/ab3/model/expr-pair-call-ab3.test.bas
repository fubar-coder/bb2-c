; expr-pair-call-ab3 (#1241) - AB3 mode shares the typing pass of blitz2
; (tests/blitz2/expr-pair-call.test.bas): a library function or procedure
; call on the right of an operation whose left operand is a 48.16 value (a
; Quick product) got its arguments one register too high (Abs(q5*q6)
; right of q1*q2*q4 read the low half of the pair).
; Correct: the values of the issue's lines under a Quick destination and
; those of the same expression with the call's result in a temporary
; variable first, also under a Long and in a comparison.  The issue's
; values under a Long are not checked here: AmiBlitz3 computes such a
; chain in the destination's type (row tsr_destination of
; docs/ab3/variant.md), which a test of a port bug may not declare.
Function.q pc_f{a.q,b.q,c.q,d.q}
  Function Return a+b+c+d
End Function
Function.l pc_g{a.l}
  Function Return a+1
End Function

!TestBatchInit
  q1.q=1.5 : q2.q=2.5 : q4.q=3.5 : q5.q=4.5 : q6.q=5.5
  l1.l=0 : e.l=0 : t.q=0 : qd.q=0 : eq.q=0 : r.l=0
!EndTestBatchInit

!TestCase{ab3_pair_call}
  qd=q1*q2*q4+Abs(q5*q6)
  !CheckQEq{qd,37.875,"abs_product"}
  t=Abs(q5*q6) : eq=q1*q2*q4+t
  !CheckQEq{qd,eq,"abs_product_temporary"}
  qd=q1*q2*q4+pc_f{q5*q6,q1*q2,q1,q2}
  !CheckQEq{qd,45.625,"procedure_four"}
  qd=q1*q2*q4+pc_g{7}
  !CheckQEq{qd,21.125,"procedure_long"}
  qd=q1*q2*q4+Abs(q5)
  !CheckQEq{qd,17.625,"abs_variable"}
  qd=q1*q2*q4+Int(q5)
  !CheckQEq{qd,17.125,"int_variable"}
  l1=q1*q2*q4+Abs(q5*q6)
  t=Abs(q5*q6) : e=q1*q2*q4+t
  !CheckEq{l1,e,"long_abs_product_temporary"}
  l1=q1*q2+(q4*q5+Abs(q5*q6))
  t=Abs(q5*q6) : e=q1*q2+(q4*q5+t)
  !CheckEq{l1,e,"pair_in_pair"}
  r=0 : If q1*q2*q4<Abs(q5*q6) Then r=-1
  !CheckEq{r,-1,"if_pair_less_call"}
!EndTestCase
