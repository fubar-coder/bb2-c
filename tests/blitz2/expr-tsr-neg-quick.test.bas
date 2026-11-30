; expr-tsr-neg-quick (type-system-rework, review 2 option C) - a unary
; minus of a Quick that is the whole expression under a Quick destination
; is the 16.16 negation, neg.l, as in the original: it wraps like 0-q
; (the user's decision of 2026-11-30), -(-32768.0) is -32768.0; not the
; 48.16 negation of the register pair (neg.l / negx.l) and its
; saturation.  Two minus signs give the value itself.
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
  q1.q=12.5 : r.q=0
  r=-q1
  !CheckQEq{r,-12.5,"negative"}
  q1=-0.25 : r=-q1
  !CheckQEq{r,0.25,"positive"}
  q1=-32768 : r=-q1
  !CheckEq{Peek.l(&r),$80000000,"minimum_wraps"}
  Poke.l &q1,$7FFFFFFF : r=-q1
  !CheckEq{Peek.l(&r),$80000001,"maximum"}
  q1=-32768 : r=--q1
  !CheckEq{Peek.l(&r),$80000000,"two_minus_signs"}
!EndTestCase

; the code: one neg.l ($4480|n), no negx.l ($4080|n), no subx.l of the
; widened pair or the saturation ($9180|n<<9|n)
!TestCase{code}
  q2.q=3.5 : s.q=0
.a1
  s=-q2
.a2
  !CheckQEq{s,-3.5,"value"}
  !CheckEq{count{?a1,?a2,$4480,$FFF8},1,"neg_l"}
  !CheckEq{count{?a1,?a2,$4080,$FFF8},0,"negx_l"}
  !CheckEq{count{?a1,?a2,$9180,$F1F8},0,"subx_l"}
!EndTestCase
