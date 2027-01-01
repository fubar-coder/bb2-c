; defer-setint-error (OpenSpec change scope-cleanup, #1477) - a runtime error
; in a SetInt routine, while the main program has an open Defer: rundebuglib
; reports it from the next statement of the main program, and the program
; ends, as without a Defer.  Whether the statement runs is left open (today
; it does not).
; Correct: the announced requester and no other, and the program does not go on.
DEFTYPE .l
.ds_boom
  Dc.b "Boom",0
  Even
Statement ds_run{}
End Statement

!TestCase{reported}
  Defer ds_run{}
  !ExpectError{"Boom","reported"}
  SetInt 5
    MOVE.l #ds_boom,d0:TRAP #0
  End SetInt
  For j=1 To 50
    VWait
  Next
  NPrint "went on"
!EndTestCase
