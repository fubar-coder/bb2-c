; literal-q48-const (#1250) - a constant with a point of 32768 and more
; beside a Quick-class operand of + - * / Mod or a comparison is a 48.16
; constant of its written value, the magnitude cut down to 1/65536 (spec
; compiler/expression-types, "A constant with a point beyond the Quick
; range beside a Quick is a 48.16 constant"); assigned to a Quick such a
; constant is the largest Quick of its sign ("A constant with a point
; under a Quick destination saturates beyond the Quick range").  The
; original reads it as a Float operand (its FFP value) and wraps it under
; a Quick; its values are the declared deviations.  (Under a bit operator
; it stays a Float: literal-q48-const-bitop; Data.q: literal-data-quick-*.)
; Correct: the values of the spec's scenarios; a negative 48.16 constant
; (a minus before it) is the negated cut value, its product rounded down.
!TestCase{beside_a_quick}
  q=2
  r.l=q*100000.5
  !CheckEq{r,200001,"r_product"}
  q2=0.5
  xq.q=(q2+100000.3)-100000
  !CheckEq{Peek.l(&xq),$0000CCCC,"x_sum"}
!EndTestCase

!TestCase{negative_constant}
  q=2
  r.l=q*-100000.3
  !CheckEq{r,-200001,"r_negative_product"}
  q=1
  xq.q=q-100000.3+100000
  !CheckEq{Peek.l(&xq),$0000B334,"x_difference"}
  xq=q+(-100000.3)+100000
  !CheckEq{Peek.l(&xq),$0000B334,"x_negated"}
!EndTestCase

!TestCase{saturated}
  q1.q=40000.5
  !CheckEq{Peek.l(&q1),$7FFFFFFF,"q1_40000_5"}
  q2.q=32768.0
  !CheckEq{Peek.l(&q2),$7FFFFFFF,"q2_32768_0"}
  q3.q=-40000.5
  !CheckEq{Peek.l(&q3),$80000000,"q3_m40000_5"}
!EndTestCase

!TestCase{below_the_limit}
  q1.q=32767.9999
  !CheckEq{Peek.l(&q1),$7FFFFFF9,"q1_32767_9999"}
  q2.q=32767.99998
  !CheckEq{Peek.l(&q2),$7FFFFFFE,"q2_32767_99998"}
  ; beside a Quick (the FFP value 32768.0 was a Float operand)
  q=0
  w.q=q+32767.9999
  !CheckEq{Peek.l(&w),$7FFFFFF9,"w_beside_a_quick"}
!EndTestCase
