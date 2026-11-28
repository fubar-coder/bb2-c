; expr-tsr-ab3-div0 (#1235, type-system-rework) - in AB3 mode as in blitz2
; a division by a run-time 0 raises the CPU's division trap for every type
; (spec compiler/expression-types, "A division or Mod by a run-time 0 raises
; the division trap"; tests/blitz2/expr-tsr-div0-trap): without runtime
; error checking the program stops in the system's "Software Failure"
; requester.  AmiBlitz3 v3.14.0 goes on with a value for a Long and a Quick
; divisor, as blitz2 1.95: its cells declare it (docs/ab3/variant.md, row
; tsr_div0).
; Correct: each case stops at its division.

; a Long divisor
!TestCase{long}
  vl.l=100 : zl.l=0
  rl.l=vl/zl
  !Check{0,"after"}
!EndTestCase

; a Quick divisor
!TestCase{quick}
  vq.q=7.5 : zq.q=0
  rq.q=vq/zq
  !Check{0,"after"}
!EndTestCase
