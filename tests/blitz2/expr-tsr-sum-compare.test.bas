; expr-tsr-sum-compare (type-system-rework, packages P5a and P5b) - a sum
; or difference of two Quicks compared with a value of the Quick range is
; computed in 32 bits with its overflow: without one the cmp.l of the two,
; with one the true sum is beyond the Quick range and its sign decides
; (spec "Comparisons compare the full value"); a difference compared with
; 0 is the cmp.l of the two values; such a sum or difference divided by
; 2^k or multiplied by 2^-k is the 32-bit sum halved with its 33rd bit
; (roxr.l) and shifted (the exact 48.16 value cut down).  The values are
; those of the 48.16 rules (the user's decision of 2026-11-30, "the Quick
; packages after the situation analysis").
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

!TestCase{compare}
  q1.q=12.5 : q2.q=3.25 : q4.q=1.25 : c.l=0 : w.w=16
  c=0 : If q1+q2>q4 Then c=1
  !CheckEq{c,1,"greater"}
  c=0 : If q1+q2<q4 Then c=1
  !CheckEq{c,0,"less"}
  c=0 : If q1+q2>=w Then c=1
  !CheckEq{c,0,"word"}
  c=0 : If q1-q2=9.25 Then c=1
  !CheckEq{c,1,"equal"}
  q1=30000 : q2=30000 : q4=32767
  c=0 : If q1+q2>q4 Then c=1
  !CheckEq{c,1,"overflow_greater"}
  c=0 : If q1+q2<=q4 Then c=1
  !CheckEq{c,0,"overflow_less_or_equal"}
  c=0 : If q1+q2<>q4 Then c=1
  !CheckEq{c,1,"overflow_not_equal"}
  q1=-30000 : q4=-32768
  c=0 : If q1-q2<q4 Then c=1
  !CheckEq{c,1,"overflow_below"}
  c=0 : If q1-q2=q4 Then c=1
  !CheckEq{c,0,"overflow_equal"}
  !CheckEq{q1+q2<q4,0,"value"}
!EndTestCase

!TestCase{difference_zero}
  q1.q=1.5 : q2.q=2.5 : c.l=0
  c=0 : If q1-q2<0 Then c=1
  !CheckEq{c,1,"less"}
  q1=-30000 : q2=30000
  c=0 : If q1-q2<0 Then c=1
  !CheckEq{c,1,"overflow_less"}
  c=0 : If q2-q1>0 Then c=1
  !CheckEq{c,1,"overflow_greater"}
  q1=7 : q2=7
  c=0 : If q1-q2=0 Then c=1
  !CheckEq{c,1,"equal"}
!EndTestCase

!TestCase{halve}
  q1.q=30000 : q2.q=30000 : r.q=0
  r=(q1+q2)/2
  !CheckQEq{r,30000,"overflow_half"}
  r=(q1+q2)/4
  !CheckQEq{r,15000,"overflow_quarter"}
  r=(q1+q2)*0.5
  !CheckQEq{r,30000,"overflow_times_half"}
  q1=-30000
  r=(q1-q2)/2
  !CheckQEq{r,-30000,"difference_overflow"}
  q1=30000 : q2=-30000
  r=(q1-q2)*0.5
  !CheckQEq{r,30000,"difference_overflow_positive"}
  q1=-1.5 : Poke.l &q2,1
  r=(q1+q2)/2
  !CheckEq{Peek.l(&r),$FFFF4000,"cut_down"}
  q1=-32768 : q2=-32768
  r=(q1+q2)/2
  !CheckQEq{r,-32768,"minimum"}
!EndTestCase

; the code: no 48.16 pair (addx.l, subx.l)
!TestCase{code}
  q1.q=1.5 : q2.q=2.5 : q3.q=0 : c.l=0
.a1
  If q1+q2>q3 Then c=1
  q3=(q1+q2)/2
.a2
  !CheckQEq{q3,2,"value"}
  !CheckEq{count{?a1,?a2,$D180,$F1F8},0,"addx_l"}
  !CheckEq{count{?a1,?a2,$9180,$F1F8},0,"subx_l"}
!EndTestCase
