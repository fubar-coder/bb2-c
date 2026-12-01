; expr-pair-call (#1241) - a library function or procedure call on the
; right of an operation whose left operand is a 48.16 value (a Quick
; product): the typing pass computes such a right operand one register
; higher, above the left operand's register pair (p5shift).  It also moved
; the actions of the call's arguments, which start at d0 by themselves, so
; the arguments were computed into d1.. while the call read d0..: with
; q1*q2*q4 on the left, Abs(q5*q6) got the low half of the pair (26
; instead of 37), a procedure its parameters one register off (g{7} gave
; 860174).  A port bug of the 48.16 evaluation, not of the original.
; Correct: every value equals that of the same expression with the call's
; result in a temporary variable first (the five lines of the issue also
; against their values); calls in arguments, in deeper chains, on both
; sides of a comparison, under a Long and a Quick destination; a string
; function in an argument and an array element (no call) on the right as
; the boundary.  The values under a Long are positive: Abs returns a Float,
; so a negative result with a fraction is cut towards zero (q1-Abs(q5*q6)
; -23) where the Quick temporary rounds down (q1-t -24); not this bug.
Function.q f{a.q,b.q,c.q,d.q}
  Function Return a+b+c+d
End Function
Function.l g{a.l}
  Function Return a+1
End Function
Function.q h{a.l,b.q,c.l}
  Function Return a*100+b+c*10
End Function

!TestBatchInit
  q1.q=1.5 : q2.q=2.5 : q4.q=3.5 : q5.q=4.5 : q6.q=5.5
  l1.l=0 : e.l=0 : t.q=0 : u.q=0 : qd.q=0 : eq.q=0 : r.l=0
!EndTestBatchInit

!TestCase{issue_lines}
  l1=q1*q2*q4+Abs(q5*q6)
  !CheckEq{l1,37,"abs_product"}
  l1=q1*q2*q4+f{q5*q6,q1*q2,q1,q2}
  !CheckEq{l1,45,"procedure_four"}
  l1=q1*q2*q4+g{7}
  !CheckEq{l1,21,"procedure_long"}
  l1=q1*q2*q4+Abs(q5)
  !CheckEq{l1,17,"abs_variable"}
  l1=q1*q2*q4+Int(q5)
  !CheckEq{l1,17,"int_variable"}
!EndTestCase

!TestCase{against_temporary}
  l1=q1*q2*q4+Abs(q5*q6)
  t=Abs(q5*q6) : e=q1*q2*q4+t
  !CheckEq{l1,e,"abs_product"}
  l1=q1*q2*q4+f{q5*q6,q1*q2,q1,q2}
  t=f{q5*q6,q1*q2,q1,q2} : e=q1*q2*q4+t
  !CheckEq{l1,e,"procedure_four"}
  l1=q1*q2*q4+g{7}
  t=g{7} : e=q1*q2*q4+t
  !CheckEq{l1,e,"procedure_long"}
  l1=q1*q2*q4+h{3,q5*q6,4}
  t=h{3,q5*q6,4} : e=q1*q2*q4+t
  !CheckEq{l1,e,"procedure_three_mixed"}
  l1=q5*q6*q4-Abs(q1*q2)
  t=Abs(q1*q2) : e=q5*q6*q4-t
  !CheckEq{l1,e,"abs_subtracted"}
  l1=q1*q2*q4+Len(Str$(q5*q6))
  t=Len(Str$(q5*q6)) : e=q1*q2*q4+t
  !CheckEq{l1,e,"string_function_argument"}
!EndTestCase

!TestCase{nested_calls}
  l1=q1*q2*q4+Abs(q5*q6-Abs(q1*q2*q4))
  t=Abs(q1*q2*q4) : t=Abs(q5*q6-t) : e=q1*q2*q4+t
  !CheckEq{l1,e,"abs_in_abs"}
  l1=q1*q2*q4+f{Abs(q5*q6),q1*q2*q4+Abs(q5),q1,g{2}}
  t=Abs(q5) : u=q1*q2*q4+t : t=f{Abs(q5*q6),u,q1,g{2}} : e=q1*q2*q4+t
  !CheckEq{l1,e,"calls_in_procedure_arguments"}
  l1=q1*q2*q4+Abs(g{3}*q5)
  t=Abs(g{3}*q5) : e=q1*q2*q4+t
  !CheckEq{l1,e,"procedure_in_abs"}
!EndTestCase

!TestCase{deeper_chains}
  l1=q1+(q2+q4*Abs(q5*q6))
  t=Abs(q5*q6) : e=q1+(q2+q4*t)
  !CheckEq{l1,e,"single_left_operands"}
  l1=q1*q2+(q4*q5+Abs(q5*q6))
  t=Abs(q5*q6) : e=q1*q2+(q4*q5+t)
  !CheckEq{l1,e,"pair_in_pair"}
  l1=q1*q2*q4+(q5*q6+Abs(q1*q2)*q4)
  t=Abs(q1*q2) : e=q1*q2*q4+(q5*q6+t*q4)
  !CheckEq{l1,e,"call_times_quick"}
  l1=q1*q2+q4*q5+g{7}+Abs(q5*q6)
  t=g{7} : u=Abs(q5*q6) : e=q1*q2+q4*q5+t+u
  !CheckEq{l1,e,"chain_of_sums"}
!EndTestCase

!TestCase{comparisons}
  r=0 : If q1*q2*q4<Abs(q5*q6) Then r=-1
  !CheckEq{r,-1,"if_pair_less_call"}
  r=0 : If q1*q2<Abs(q5*q6) Then r=-1
  !CheckEq{r,-1,"if_product_less_call"}
  r=0 : If Abs(q5*q6)>q1*q2*q4 Then r=-1
  !CheckEq{r,-1,"if_call_greater_pair"}
  r=0 : If q1*q2*q4=f{q1,q2,q4,q5*q1-q5} Then r=-1
  t=f{q1,q2,q4,q5*q1-q5} : e=0 : If q1*q2*q4=t Then e=-1
  !CheckEq{r,e,"if_pair_equal_procedure"}
  r=(q1*q2*q4<Abs(q5*q6))
  !CheckEq{r,-1,"value_pair_less_call"}
  r=(q1*q2*q4>=g{20})
  !CheckEq{r,0,"value_pair_not_above_procedure"}
!EndTestCase

!TestCase{destinations}
  qd=q1*q2*q4+Abs(q5*q6)
  t=Abs(q5*q6) : eq=q1*q2*q4+t
  !CheckQEq{qd,eq,"quick_abs_product"}
  !CheckQEq{qd,37.875,"quick_abs_value"}
  qd=q1*q2*q4+f{q5*q6,q1*q2,q1,q2}
  t=f{q5*q6,q1*q2,q1,q2} : eq=q1*q2*q4+t
  !CheckQEq{qd,eq,"quick_procedure_four"}
  !CheckQEq{qd,45.625,"quick_procedure_value"}
  qd=q1*q2*q4+g{7}
  !CheckQEq{qd,21.125,"quick_procedure_long"}
!EndTestCase

!TestCase{array_element}
  Dim a.q(3)
  a(2)=q5*q6
  l1=q1*q2*q4+a(2)
  t=a(2) : e=q1*q2*q4+t
  !CheckEq{l1,e,"element_right"}
  l1=q1*q2*q4+a(Int(q1*q2)-1)
  !CheckEq{l1,e,"element_index_call"}
!EndTestCase
