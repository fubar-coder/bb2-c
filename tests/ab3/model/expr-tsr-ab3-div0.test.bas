; expr-tsr-ab3-div0 (#1235, type-system-rework) - in AB3 mode as in blitz2
; a Long or Quick division by a run-time 0 gives a value without runtime
; error checking and the program goes on (spec compiler/expression-types,
; "A division or Mod by a run-time 0"; tests/blitz2/expr-tsr-div0-value):
; a Long `/` the library's largest number, a Quick `/` (a 48.16 quotient)
; the largest Quick with the dividend's sign.
; Correct: every check holds and the program ends.

; a Long divisor
!TestCase{long}
  vl.l=100 : zl.l=0 : rl.l=0
  rl=vl/zl
  !CheckEq{rl,$7FFFFFFF,"value"}
!EndTestCase

; a Quick divisor
!TestCase{quick}
  vq.q=7.5 : zq.q=0 : rq.q=0
  rq=vq/zq
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"value"}
  vq=-7.5 : rq=vq/zq
  !CheckEq{Peek.l(&rq),$80000001,"negative"}
!EndTestCase
