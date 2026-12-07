; const-fold-values-compare - If 0.1*3=0.3 (#1293, a bug of the port, fixed;
; OpenSpec change constant-fold-pass-values, tasks 1.1 and 2.3).  The fold
; compares the decimal values (design D2f): 0.1*3 equals 0.3, true (-1), as
; the original (blitz2 1.95 with the CD's libraries) and the variable form
; give.  It runs on the port only (the original's value is the correct
; one).
; Correct: the values of the checks.

!TestCase{comparison}
  If 0.1*3=0.3 Then mb1.l=-1 Else mb1.l=0
  ma.f=0.1 : If ma*3=0.3 Then mv1.l=-1 Else mv1.l=0
  !CheckEq{mb1,-1,"mb1"}
  !CheckEq{mv1,-1,"mv1"}
!EndTestCase
