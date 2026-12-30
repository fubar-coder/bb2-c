; seterr-empty (OpenSpec change seterr-scope, #1466) - a program whose only
; SetErr is empty: it registers no handler.
; Correct: the error behind it is reported, as without a SetErr.  The
; original goes on behind the End SetErr, as if the command had worked.
DEFTYPE .l
.se_boom
  Dc.b "Boom",0
  Even
!TestCase{only_empty}
  SetErr
  End SetErr
  !ExpectError{"Boom","reported"}
  If n=0 Then n=1:MOVE.l #se_boom,d0:TRAP #0
!EndTestCase
