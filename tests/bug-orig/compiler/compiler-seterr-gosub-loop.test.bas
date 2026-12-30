; compiler-seterr-gosub-loop (#1469) - as compiler-seterr-gosub-ended, for
; a program whose every SetErr stands in front of the first label
; (child.bas): a Gosub into a loop behind the loop's SetErr reaches it
; through the end of the loop, and its Return stands inside the loop.
; Correct: the handler in front of the loop takes the error behind the call.
; Original: that of the loop, on the stack of the ended call.
DEFTYPE .l
!TestCase{loop_at_the_start}
  *r.TLRun=!RunProgram{"@TESTDIR@/child","child"}
  !CheckStrEq{*r\printed,"returned 3"+Chr$(10)+"outer handler"+Chr$(10),"printed"}
!EndTestCase
