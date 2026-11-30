; expr-tsr-pow2 (type-system-rework, package P4) - a Quick divided by a
; power of two 2^k or multiplied by 2^-k is the shift asr.l #k (the
; quotient or product cut down to 1/65536, spec "An operation with a Quick
; is computed in 48.16", is floor(q / 2^k)); a Quick multiplied by 2^k is
; lsl.l #k where only its low 32 bits are taken (a term of a + or - chain,
; a Word or Byte destination) and asl.l #k with the saturation of a product
; (Q12) at the top under a Quick destination (k up to 8; a larger power
; takes the product's code).  The values are those of the 48.16 rules
; (the user's decision of 2026-11-30, "the Quick packages after the
; situation analysis", P4).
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

!TestCase{divide}
  q.q=-12.5 : r.q=0 : rw.w=0
  r=q/2
  !CheckQEq{r,-6.25,"half"}
  r=q/4
  !CheckQEq{r,-3.125,"quarter"}
  r=q*0.5
  !CheckQEq{r,-6.25,"times_half"}
  r=q*0.25
  !CheckQEq{r,-3.125,"times_quarter"}
  Poke.l &q,$FFFFFFFF
  r=q/2
  !CheckEq{Peek.l(&r),$FFFFFFFF,"cut_down"}
  r=q*0.5
  !CheckEq{Peek.l(&r),$FFFFFFFF,"cut_down_times_half"}
  q=-32768 : r=q/32768
  !CheckQEq{r,-1,"by_32768"}
  q=3 : rw=q/2
  !CheckEq{rw,1,"word"}
  q=-3 : rw=q/2
  !CheckEq{rw,-2,"word_floor"}
!EndTestCase

!TestCase{multiply}
  q.q=20000 : p.q=0.5 : r.q=0 : rw.w=0 : rl.l=0
  r=q*2
  !CheckEq{Peek.l(&r),$7FFFFFFF,"saturated"}
  q=-20000 : r=q*2
  !CheckEq{Peek.l(&r),$80000000,"saturated_below"}
  Poke.l &q,$3FFFFFFF : r=q*2
  !CheckEq{Peek.l(&r),$7FFFFFFE,"in_range"}
  q=20000 : r=q*2+p
  !CheckEq{Peek.l(&r),$9C408000,"term_wraps"}
  rw=q*2
  !CheckEq{rw,-25536,"word"}
  rl=q*2
  !CheckEq{rl,40000,"long"}
  q=200 : r=q*256
  !CheckEq{Peek.l(&r),$7FFFFFFF,"by_256_saturated"}
  q=100 : r=q*256
  !CheckQEq{r,25600,"by_256"}
  q=10 : r=q*512
  !CheckQEq{r,5120,"by_512"}
  q=-1.25 : r=q*4
  !CheckQEq{r,-5,"negative"}
!EndTestCase

; the code: q3=q1/2 is asr.l #1 ($E280|n), no DIVU ($80C0 masked); q3=q1*2
; is add.l Dn,Dn and its saturation, no MULU ($C0C0 masked)
!TestCase{code}
  q1.q=7.5 : q3.q=0
.a1
  q3=q1/2
.a2
  q3=q1*2
.a3
  !CheckQEq{q3,15,"value"}
  !CheckEq{count{?a1,?a2,$E280,$FFF8},1,"asr_l"}
  !CheckEq{count{?a1,?a2,$80C0,$F1C0},0,"divu"}
  !CheckEq{count{?a2,?a3,$C0C0,$F1C0},0,"mulu"}
!EndTestCase
