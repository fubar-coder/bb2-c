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
