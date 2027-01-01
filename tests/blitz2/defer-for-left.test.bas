; defer-for-left (OpenSpec change scope-cleanup, #1477) - a For loop left by
; Goto without Pop For counts as still open: its Defers, and those of the
; blocks that the Goto leaves with it, wait, at the latest until the call
; ends.  The bounds are constants, so the loop has nothing on the stack.
; Correct: each statement runs once, at the Return and not at the Goto.
DEFTYPE .l
Statement dt_run{a$}
  Shared t$
  t$=t$+a$
End Statement

!TestCase{at_return}
  t$=""
  Gosub ar_sub
  t$=t$+"/"
  !CheckStrEq{t$,".A/","order"}
  Goto ar_on
.ar_sub
  For i=1 To 3
    Defer dt_run{"A"}
    Goto ar_out
  Next
.ar_out
  t$=t$+"."
  Return
.ar_on
!EndTestCase

!TestCase{while_around}
  t$=""
  Gosub wa_sub
  t$=t$+"/"
  !CheckStrEq{t$,".BA/","order"}
  Goto wa_on
.wa_sub
  While t$=""
    Defer dt_run{"A"}
    For i=1 To 3
      Defer dt_run{"B"}
      Goto wa_out
    Next
  Wend
.wa_out
  t$=t$+"."
  Return
.wa_on
!EndTestCase

!TestCase{later_seterr}               ; a SetErr, ClrErr or Defer of a block further out
  t$=""                               ; can run them, each once
  Gosub ls_sub
  t$=t$+"/"
  !Check{t$=".A,/" OR t$=".,A/","order"}
  Goto ls_on
.ls_sub
  For i=1 To 3
    Defer dt_run{"A"}
    Goto ls_out
  Next
.ls_out
  t$=t$+"."
  SetErr
    t$=t$+"wrong"
  End SetErr
  t$=t$+","
  Return
.ls_on
!EndTestCase

!TestCase{pop_gosub_goto}             ; a Goto behind Pop Gosub out of the block of the
  t$=""                               ; Gosub: that block counts as not left
  Gosub pg_sub
  t$=t$+"/"
  !CheckStrEq{t$,".A/","order"}
  Goto pg_on
.pg_sub
  While t$=""
    Defer dt_run{"A"}
    Gosub pg_inner
  Wend
.pg_out
  t$=t$+"."
  Return
.pg_inner
  Pop Gosub
  Goto pg_out
.pg_on
!EndTestCase
