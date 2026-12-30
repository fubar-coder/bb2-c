; seterr-blocks-reported (OpenSpec change seterr-scope, #1466) - as
; seterr-blocks, with no other handler: an error behind the block is
; reported.
; Correct: the requester with the message; the program ends there.  The
; original's handler of the ended block takes the error.
DEFTYPE .l
.sb_boom
  Dc.b "Boom",0
  Even
Macro inner                           ; !inner{label}: the handler of a block
  SetErr
    NPrint "the handler runs"
    Goto `1
  End SetErr
End Macro

!TestCase{in_while}
  n=1
  While n
    !inner{wh_on}
    n=0
  Wend
  !ExpectError{"Boom","reported"}
  MOVE.l #sb_boom,d0:TRAP #0
.wh_on
!EndTestCase

!TestCase{in_if}
  n=1
  If n
    !inner{ib_on}
  EndIf
  !ExpectError{"Boom","reported"}
  MOVE.l #sb_boom,d0:TRAP #0
.ib_on
!EndTestCase

!TestCase{if_popped}
  n=1
  If n
    !inner{pi_on}
    Pop If
    Goto pi_out
  EndIf
.pi_out
  !ExpectError{"Boom","reported"}
  MOVE.l #sb_boom,d0:TRAP #0
.pi_on
!EndTestCase
