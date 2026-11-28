; expr-tsr-intrinsic-checked (#1235, type-system-rework task 4.5) - Int
; of a 48.16 argument with runtime error checking (the user's answers of
; 2026-11-28: inline, with the error check when it is on, the check
; switched as the other overflow checks): with the option "overflow
; checking" on too, a whole part beyond the Long range ends in the error
; "OverFlow Error" (runerrlib's message); with the option off the Long
; wraps (its low 32 bits, as without runtime error checking:
; expr-tsr-intrinsic) and no error comes.  A value in the range gives its
; value in either case; Frac always fits a Quick.
; The original's values, where they differ, are the declared deviations.
; Correct: the error at the Int beyond the Long range only with overflow
; checking on, else the wrapped value.

; in the range: the value, no error
!TestCase{in_range}
  q.q=1.5 : l.l=100000
  c.l=Int(q+l)
  !CheckEq{c,100001,"value"}
  c=Int(-q-l)
  !CheckEq{c,-100001,"negative"}
  r.q=Frac(-q-l)
  !CheckQEq{r,-.5,"frac"}
!EndTestCase

; beyond the Long range: the error with overflow checking (the check
; wrapped does not run), else the wrapped value (the announced error
; does not come)
!TestCase{beyond_long}
  q.q=1.5 : m.l=$40000000
  !ExpectError{"OverFlow Error","overflow"}
  c.l=Int(q*m*4)
  !CheckEq{c,$80000000,"wrapped"}
!EndTestCase

; below the Long range: the same
!TestCase{below_long}
  q.q=1.5 : m.l=$40000000
  !ExpectError{"OverFlow Error","overflow"}
  c.l=Int(-q*m*4-0.5)
  !CheckEq{c,$80000000,"wrapped"}
!EndTestCase
