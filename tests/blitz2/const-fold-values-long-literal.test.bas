; const-fold-values-long-literal - a literal of more than 19 significant
; digits in a fold (OpenSpec change constant-fold-pass-values, task 1.1; the
; other overflow forms: const-fold-values, case overflow_forms).  The
; literal's exact decimal value leaves 64 bits (design D2.2: the fallback,
; the value of the variable form bit for bit).  The original refuses such a
; literal ("Numeric Over Flow", #1250), so this test runs on the port only.
; Correct: the values of the checks, those of the previous compiler.

!TestCase{in_a_sum}
  df1.f=0.12345678901234567890123+0.5
  da.f=0.12345678901234567890123
  dv1.f=da+0.5
  !CheckEq{Peek.l(&df1),$9F9ADD40,"df1"}
  !CheckEq{Peek.l(&dv1),$9F9ADD40,"dv1"}
!EndTestCase
