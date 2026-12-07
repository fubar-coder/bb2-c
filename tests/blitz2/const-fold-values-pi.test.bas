; const-fold-values-pi - #pc=Pi, the constant evaluation of Pi, beside its
; use in a Float (OpenSpec change constant-fold-pass-values, task 1.1; the
; other forms with Pi: const-fold-values, case pi_folds).  A constant
; evaluation cuts Pi to 3 (design D7: it stays); the original refuses
; it ("Illegal Constant Expression": a constant evaluation may not call
; mathffp), so this test runs on the port only.
; Correct: the values of the checks, those of the previous compiler.

!TestCase{pi_constant}
  #pc=Pi
  pk1.f=#pc : pk2.f=#pc*2
  !CheckEq{Peek.l(&pk1),$C0000042,"pk1"}
  !CheckEq{Peek.l(&pk2),$C0000043,"pk2"}
!EndTestCase
