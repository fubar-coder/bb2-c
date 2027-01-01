; defer-cdlibs-reported (OpenSpec change scope-cleanup, #1477) - an error
; without a handler in a program with open Defers and the original
; libraries: it is reported as without a Defer, and the program ends.  The
; Defers do not run (a limit).
; Correct: the announced requester and no other, and the program does not
; go on.
DEFTYPE .l
.dw_boom
  Dc.b "Boom",0
  Even
Statement dw_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement dw_raise{}
  Defer dw_run{"2"}
  MOVE.l #dw_boom,d0:TRAP #0
  NPrint "wrong"
End Statement

!TestCase{reported}
  Defer dw_run{"1"}
  !ExpectError{"Boom","reported"}
  dw_raise{}
  NPrint "wrong"
!EndTestCase
