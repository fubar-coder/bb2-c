; expr-tsr-chain-wrap (type-system-rework, H(a), package P1) - the result
; of a + or - chain of Quick class converted to a Quick wraps modulo 2^32
; in 16.16, whatever its terms (the user's decisions of 2026-11-30,
; "review 2, Quick * and chains; H" and "the Quick packages after the
; situation analysis": (i) a product or quotient as a term is exact, only
; the chain wraps; (a) a minus sign at the top wraps like 0-q); a product
; that is itself the result saturates (Q12); the intermediates before a
; product, a quotient or a comparison stay exact; without a destination
; the full value.  The chain is computed in 32 bits (the original's add.l
; per term): no 48.16 pair, no saturation code.
; count{a,b,w,m}: the words w (masked with m) in the code from label a to
; label b
Function.l count{a.l,b.l,w.l,m.l}
  n.l=0
  While a<b
    If (Peek.w(a) AND m)=w Then n=n+1
    a=a+2
  Wend
  Function Return n
End Function

!TestCase{values}
  q1.q=30000 : q2.q=30000 : q4.q=0.5 : r.q=0
  r=q1+q2
  !CheckEq{Peek.l(&r),$EA600000,"sum_wraps"}
  r=q1-(-q2)
  !CheckEq{Peek.l(&r),$EA600000,"difference_wraps"}
  r=(q1+q2)/2
  !CheckQEq{r,30000,"intermediate_exact"}
  r=-(q1+q2)
  !CheckEq{Peek.l(&r),$15A00000,"minus_sign_of_a_chain"}
  q1=-32768 : r=0-q1
  !CheckEq{Peek.l(&r),$80000000,"zero_minus"}
  r=-q1
  !CheckEq{Peek.l(&r),$80000000,"minus_sign"}
  q1=200 : q2=200
  r=q1*q2+q4
  !CheckEq{Peek.l(&r),$9C408000,"product_as_a_term"}
  r=q1*q2
  !CheckEq{Peek.l(&r),$7FFFFFFF,"product_saturates"}
  r=q1*q2-q1*q2
  !CheckQEq{r,0,"products_exact"}
  q5.q=20000 : r=q5/q4+q5
  !CheckEq{Peek.l(&r),$EA600000,"quotient_as_a_term"}
  l.l=100000 : w.w=1000
  r=q4+l-w
  !CheckEq{Peek.l(&r),$82B88000,"long_terms"}
  r=(q1 LSL 8)+q4
  !CheckEq{Peek.l(&r),$C8008000,"shift_as_a_term"}
!EndTestCase

; a chain under a Word or Byte destination, without one, a constant chain
!TestCase{other_places}
  q1.q=30000 : q2.q=30000 : q3.q=30000.5 : rw.w=0 : rb.b=0 : r.q=0
  rw=q1+q2+q3
  !CheckEq{rw,24464,"word"}
  rb=q1+q2
  !CheckEq{rb,96,"byte"}
  !CheckEq{q1+q2=60000,-1,"compared_exactly"}
  r=40000+1.5
  !CheckEq{Peek.l(&r),$9C418000,"constant_chain"}
!EndTestCase

; the code: q3=q1+q2 is one add.l, no addx.l ($D180|...) of a pair and no
; bvc.s ($68xx) to a saturation
!TestCase{code}
  q1.q=1.5 : q2.q=2.25 : q3.q=0
.a1
  q3=q1+q2
.a2
  !CheckQEq{q3,3.75,"value"}
  !CheckEq{count{?a1,?a2,$D080,$F1F8},1,"add_l"}
  !CheckEq{count{?a1,?a2,$D180,$F1F8},0,"addx_l"}
  !CheckEq{count{?a1,?a2,$6800,$FF00},0,"bvc_s"}
!EndTestCase
