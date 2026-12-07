; const-fold-values-compare - If 0.1*3=0.3 (#1293, an open bug of the port;
; OpenSpec change constant-fold-pass-values, task 1.1, slice 0).  The port
; folds the comparison as false; the correct value is true (-1), as the
; original (blitz2 1.95 with the CD's libraries) and the variable form give.
; The check holds today's value, so the test passes until the fix (task 2.3),
; which changes mb1 to -1 and sets fixed = 1293; it runs on the port only
; (the original's value is the correct one).
; Correct: the values of the checks, those of the previous compiler.

!TestCase{comparison}
  If 0.1*3=0.3 Then mb1.l=-1 Else mb1.l=0
  ma.f=0.1 : If ma*3=0.3 Then mv1.l=-1 Else mv1.l=0
  !CheckEq{mb1,0,"mb1"}
  !CheckEq{mv1,-1,"mv1"}
!EndTestCase
