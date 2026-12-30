; seterr-passon-reported (OpenSpec change seterr-scope, #1466) - as
; seterr-passon, with no other handler: the error is reported, as without a
; SetErr.
; Correct: the handler runs once ("run 1"), then the requester with the
; message; the program ends there.  In the original End SetErr goes on
; behind the handler.
DEFTYPE .l
.sr_boom
  Dc.b "Boom",0
  Even

!TestCase{end_seterr}
  SetErr
    r+1:NPrint "run ",r
    !ExpectError{"Boom","reported"}
  End SetErr
  If n=0 Then n=1:MOVE.l #sr_boom,d0:TRAP #0
!EndTestCase

!TestCase{end_seterr_block}
  n=1
  While n
    SetErr
      r+1:NPrint "run ",r
      !ExpectError{"Boom","reported"}
    End SetErr
    If n=1 Then n=2:MOVE.l #sr_boom,d0:TRAP #0
    n=0
  Wend
!EndTestCase

!TestCase{errfail_in_handler}
  SetErr
    r+1:NPrint "run ",r
    !ExpectError{"Boom","reported"}
    ErrFail
  End SetErr
  If n=0 Then n=1:MOVE.l #sr_boom,d0:TRAP #0
!EndTestCase

!TestCase{errfail_behind}
  SetErr
    r+1:NPrint "run ",r
    Goto rb_on
  End SetErr
  MOVE.l #sr_boom,d0:TRAP #0
.rb_on
  !ExpectError{"Boom","reported"}
  ErrFail
!EndTestCase
