; compiler-seterr-for-reported (#1468) - as compiler-seterr-for-ended, with
; no other handler: an error behind the loop is reported.
; Correct: the requester with the message; the program ends there.
; Original: the handler of the ended loop takes the error.
DEFTYPE .l
.sf_boom
  Dc.b "Boom",0
  Even
Macro inner                           ; !inner{label}: the handler of a loop
  SetErr
    GetReg d0,sp0:MOVE.l d0,a7        ; the loop's stack has gone
    NPrint "the handler runs"
    Goto `1
  End SetErr
End Macro

!TestCase{after_next}
  n=2
  MOVE.l a7,d0:PutReg d0,sp0
  For i=1 To 2
    !inner{nx_on}
  Next
  For j=1 To n                        ; the stack in use again
    !ExpectError{"Boom","reported"}
    MOVE.l #sf_boom,d0:TRAP #0
  Next
.nx_on
!EndTestCase

!TestCase{pop_for}
  n=2
  MOVE.l a7,d0:PutReg d0,sp0
  For i=1 To 3
    !inner{pf_on}
    If i=2
      Pop For
      Goto pf_out
    EndIf
  Next
.pf_out
  For j=1 To n                        ; the stack in use again
    !ExpectError{"Boom","reported"}
    MOVE.l #sf_boom,d0:TRAP #0
  Next
.pf_on
!EndTestCase
