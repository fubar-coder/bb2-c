; const-fold-values-fallback - Float-class folds whose exact decimal value
; leaves 64 bits (0.12345678^3: denominator 10^24; OpenSpec change
; constant-fold-pass-values, task 3.1), each beside its variable form.  They
; are computed in FFP as the variable form computes them (the fallback,
; design D2.2): a Float Mod by the steps of the run-time Float Mod, a
; comparison by SPCmp.  fallback_compare_wide: the exact difference of the
; two sides leaves 64 bits (a comparison the classes cannot decide), not
; "equal".  The port only: the original (blitz2 1.95) does not compile the
; source ("Numeric Over Flow" at its first fold, the Float Mod).
; Correct: the values of the checks, those of the variable forms.

!TestCase{fallback_mod}
  fm.f=0.12345678*0.12345678*0.12345678 Mod 0.001
  a.f=0.12345678
  vm.f=a*a*a Mod 0.001
  !CheckEq{Peek.l(&fm),Peek.l(&vm),"fm"}
  !CheckEq{Peek.l(&fm),$E99B3D2F,"fm value"}
!EndTestCase

!TestCase{fallback_compare}
  If 0.12345678*0.12345678*0.12345678>0.0018 Then c1.l=-1 Else c1.l=0
  If 0.12345678*0.12345678*0.12345678=0.001881676 Then c2.l=-1 Else c2.l=0
  a.f=0.12345678
  If a*a*a>0.0018 Then v1.l=-1 Else v1.l=0
  If a*a*a=0.001881676 Then v2.l=-1 Else v2.l=0
  !CheckEq{c1,v1,"c1"}
  !CheckEq{c2,v2,"c2"}
  !CheckEq{c1,-1,"c1 value"}
  !CheckEq{c2,0,"c2 value"}
!EndTestCase

!TestCase{fallback_compare_wide}
  If 0.12345678=0.12345678*0.22345678 Then c3.l=-1 Else c3.l=0
  a.f=0.12345678 : b.f=0.22345678
  If a=a*b Then v3.l=-1 Else v3.l=0
  !CheckEq{c3,v3,"c3"}
  !CheckEq{c3,0,"c3 value"}
!EndTestCase

; The two live sites of the SPFlt fold (OpenSpec change
; constant-fold-pass-values, #1342): a Float-class whole operand (a Long
; converted by SPFlt), and a Quick-class operand below 256 (1.5 LSL 2, 1.5
; LSL 6) read as its 16.16 value.  U = 0.12345678^3.
!TestCase{fallback_spflt_whole}
  ufl1.f=0.12345678*0.12345678*0.12345678*2
  ufl2.f=2-0.12345678*0.12345678*0.12345678
  If 0.12345678*0.12345678*0.12345678>1 Then ucm1.l=-1 Else ucm1.l=0
  uan.f=0.12345678
  uvr1.f=uan*uan*uan*2
  uvr2.f=2-uan*uan*uan
  If uan*uan*uan>1 Then uvr3.l=-1 Else uvr3.l=0
  !CheckEq{Peek.l(&ufl1),Peek.l(&uvr1),"ufl1"}
  !CheckEq{Peek.l(&ufl2),Peek.l(&uvr2),"ufl2"}
  !CheckEq{ucm1,uvr3,"ucm1"}
  !CheckEq{Peek.l(&ufl1),$F6A29338,"ufl1 value"}
  !CheckEq{Peek.l(&ufl2),$FFC25841,"ufl2 value"}
  !CheckEq{ucm1,0,"ucm1 value"}
!EndTestCase

!TestCase{fallback_spflt_quick}
  ufl3.f=0.12345678*0.12345678*0.12345678*(1.5 LSL 2)
  ufl4.f=0.12345678*0.12345678*0.12345678*(1.5 LSL 6)
  uan.f=0.12345678
  uqk2.q=1.5 LSL 2
  uqk6.q=1.5 LSL 6
  uvr4.f=uan*uan*uan*uqk2
  uvr5.f=uan*uan*uan*uqk6
  !CheckEq{Peek.l(&ufl3),Peek.l(&uvr4),"ufl3"}
  !CheckEq{Peek.l(&ufl4),Peek.l(&uvr5),"ufl4"}
  !CheckEq{Peek.l(&ufl3),$B8F9EE3A,"ufl3 value"}
  !CheckEq{Peek.l(&ufl4),$B8F9EE3E,"ufl4 value"}
!EndTestCase
