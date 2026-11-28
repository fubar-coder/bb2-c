; expr-tsr-intrinsic-checked (#1235, type-system-rework task 4.5) - Int
; of a 48.16 argument with runtime error checking (the user's answer of
; 2026-11-28: inline, with the error check when it is on): a whole part
; beyond the Long range ends in the error "OverFlow Error" (runerrlib's
; message); one in the range gives its value as without the checking
; (expr-tsr-intrinsic); Frac always fits a Quick.
; The original's values, where they differ, are the declared deviations.
; Correct: the error at the Int beyond the Long range.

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

; beyond the Long range: the error
!TestCase{beyond_long}
  q.q=1.5 : m.l=$40000000
  !ExpectError{"OverFlow Error","overflow"}
  c.l=Int(q*m*4)
  !Check{0,"after"}
!EndTestCase

; below the Long range: the error
!TestCase{below_long}
  q.q=1.5 : m.l=$40000000
  !ExpectError{"OverFlow Error","overflow"}
  c.l=Int(-q*m*4-0.5)
  !Check{0,"after"}
!EndTestCase
