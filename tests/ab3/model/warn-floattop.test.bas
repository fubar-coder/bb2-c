; warn-floattop - the warning floattop (change type-system-rework, spec
; compiler/warnings): the top operation with a Quick under a Float
; destination is computed in Float (q/100 .20875, not the 48.16 quotient
; .2087402), at a destination and at a typed Float parameter.
Statement wft_pf{x.f}
  SHARED wft_p.f
  wft_p=x
End Statement
!TestCase{floattop}
  q.q=20.875
  f1.f=q/100
  wft_pf{q/100}
  !CheckFltNear{f1,0.20875,0.0000001,"destination"}
  !CheckFltNear{wft_p,0.20875,0.0000001,"parameter"}
!EndTestCase
