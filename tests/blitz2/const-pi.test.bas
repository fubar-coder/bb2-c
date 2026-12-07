; const-pi - Pi in a constant expression (OpenSpec change
; single-expression-emitter, task 2.6): Pi is a constant of the typing
; pass, a Float beside every operand; a constant expression with it is
; folded when the program is compiled, its value the build's FFP fold (one
; move of the value, no SPDiv or SPMul at run time), as the forms of the
; CD's 3D demos (FUN_VECTORS, CUBERENDER, SIN) write it.
; calls{a,b}: the library calls of the code from label a to label b: JSR
; with an absolute address ($4EB9, the routines of the libraries) and
; JSR d16(a6) ($4EAE, mathffp's)
Function.l calls{a.l,b.l}
  n.l=0
  While a<b
    w.l=Peek.w(a) AND $FFFF
    If w=$4EB9
      n=n+1 : a=a+4
    EndIf
    If w=$4EAE
      n=n+1 : a=a+2
    EndIf
    a=a+2
  Wend
  Function Return n
End Function

!TestBatchInit
  theta.f=2 : yr.q=3 : n.l=5 : r.l=0
!EndTestBatchInit

!TestCase{folded}
.fa
  co.f=Pi/32/2
  d.f=Pi/180.0
  t.f=2*Pi
.fb
  !CheckEq{Peek.l(&co),$C90FDA3C,"pi_32_2"}
  !CheckEq{Peek.l(&d),$8EFA353B,"pi_180"}
  !CheckEq{Peek.l(&t),$C90FDA43,"two_pi"}
  !CheckEq{calls{?fa,?fb},0,"calls"}
!EndTestCase

!TestCase{operand}
.oa
  thi.f=theta*(Pi/180.0)
.ob
  !CheckFltNear{thi,0.0349066,0.000001,"theta_pi_180"}
  ; SPMul only: Pi/180.0 is one move
  !CheckEq{calls{?oa,?ob},1,"calls_theta"}
.sa
  s.f=Sin((2*Pi)*n/3600)
.sb
  !CheckFltNear{s,0.00872654,0.000001,"sin_two_pi"}
  ; SPFlt of n, SPMul, SPDiv and Sin: 2*Pi is one move
  !CheckEq{calls{?sa,?sb},4,"calls_sin"}
.qa
  yra.q=yr*(Pi/180)
.qb
  !CheckEq{Peek.l(&yra),$00000D67,"quick_pi_180"}
!EndTestCase

!TestCase{destinations}
  f.f=Pi : !CheckEq{Peek.l(&f),$C90FDA42,"float"}
  q.q=Pi : !CheckEq{Peek.l(&q),$0003243F,"quick"}
  l.l=Pi : !CheckEq{l,3,"long"}
  q=-Pi : !CheckEq{Peek.l(&q),$FFFCDBC1,"quick_negated"}
  l=-Pi*100 : !CheckEq{l,-314,"long_product"}
  q=Pi*2 : !CheckEq{Peek.l(&q),$0006487E,"quick_product"}
!EndTestCase

!TestCase{compare}
  r=0 : If Pi>3.14 Then r=1
  !CheckEq{r,1,"greater"}
  r=0 : If Pi<3.15 Then r=1
  !CheckEq{r,1,"less"}
  r=0 : If Pi>4 Then r=1
  !CheckEq{r,0,"not_greater"}
  r=(Pi>3) : !CheckEq{r,-1,"value"}
  r=0 : If yr<Pi Then r=1
  !CheckEq{r,1,"variable"}
!EndTestCase
