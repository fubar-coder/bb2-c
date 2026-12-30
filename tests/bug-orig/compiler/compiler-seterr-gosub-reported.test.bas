; compiler-seterr-gosub-reported (#1469) - as compiler-seterr-gosub-ended,
; with no other handler: an error behind the call is reported.
; Correct: the requester with the message; the program ends there.
; Original: the handler of the ended call takes the error.
DEFTYPE .l
.sg_boom
  Dc.b "Boom",0
  Even
Macro inner                           ; !inner{label}: the handler of a subroutine
  SetErr
    GetReg d0,sp0:MOVE.l d0,a7        ; its stack has gone
    NPrint "the handler runs"
    Goto `1
  End SetErr
End Macro

!TestCase{after_return}
  MOVE.l a7,d0:PutReg d0,sp0
  Gosub ar_sub
  Gosub ar_other                      ; the stack in use again
  Goto ar_on
.ar_sub
  !inner{ar_on}
  Return
.ar_other
  !ExpectError{"Boom","reported"}
  MOVE.l #sg_boom,d0:TRAP #0
  Return
.ar_on
!EndTestCase

!TestCase{pop_gosub}
  MOVE.l a7,d0:PutReg d0,sp0
  Gosub pg_sub
  Goto pg_on
.pg_sub
  !inner{pg_on}
  Pop Gosub
  Goto pg_out
.pg_other
  !ExpectError{"Boom","reported"}
  MOVE.l #sg_boom,d0:TRAP #0
  Return
.pg_out
  Gosub pg_other
.pg_on
!EndTestCase
