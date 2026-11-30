; expr-tsr-qmul (type-system-rework, packages P3 and P2) - the product of
; two Quicks is compilerlib's qmx (the exact product cut down to 1/65536,
; saturated to a Quick) at the top under a Quick destination, and qmw (its
; low 32 bits) where only those are taken: a term of a + or - chain under
; a Quick (H(a), decision (i)), a Word or Byte destination.  The values
; are those of the 48.16 rules (the user's decision of 2026-11-30, "the
; Quick packages after the situation analysis").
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

!TestCase{saturated}
  q1.q=12.5 : q2.q=3.25 : r.q=0
  r=q1*q2
  !CheckQEq{r,40.625,"value"}
  q1=-12.5 : r=q1*q2
  !CheckQEq{r,-40.625,"negative"}
  q2=-3.25 : r=q1*q2
  !CheckQEq{r,40.625,"both_negative"}
  q1=200 : q2=200 : r=q1*q2
  !CheckEq{Peek.l(&r),$7FFFFFFF,"above"}
  q2=-200 : r=q1*q2
  !CheckEq{Peek.l(&r),$80000000,"below"}
  q1=-0.5 : Poke.l &q2,1 : r=q1*q2
  !CheckEq{Peek.l(&r),$FFFFFFFF,"cut_down"}
  q1=-128 : q2=256 : r=q1*q2
  !CheckEq{Peek.l(&r),$80000000,"minimum"}
  q1=12.5 : r=q1*1.5
  !CheckQEq{r,18.75,"constant"}
!EndTestCase

!TestCase{low}
  q1.q=200 : q2.q=200 : q4.q=0.5 : r.q=0 : rw.w=0 : rb.b=0
  r=q1*q2+q4
  !CheckEq{Peek.l(&r),$9C408000,"term"}
  r=q4-q1*q2
  !CheckEq{Peek.l(&r),$63C08000,"subtracted"}
  rw=q1*q2
  !CheckEq{rw,-25536,"word"}
  rb=q1*q2
  !CheckEq{rb,64,"byte"}
  q1=-0.5 : Poke.l &q2,1 : rw=q1*q2
  !CheckEq{rw,-1,"word_cut_down"}
!EndTestCase

; the code: q3=q1*q2 calls a routine (jsr), no 48.16 widening of the
; factors (subx.l Dn,Dn: $9180 masked) and no addx.l of a pair
!TestCase{code}
  q1.q=1.5 : q2.q=2.5 : q3.q=0
.a1
  q3=q1*q2
.a2
  !CheckQEq{q3,3.75,"value"}
  !CheckEq{count{?a1,?a2,$9180,$F1F8},0,"subx_l"}
  !CheckEq{count{?a1,?a2,$D180,$F1F8},0,"addx_l"}
!EndTestCase
