; defer-places-popgosub (OpenSpec change defer-block-heads, #1477) - a Defer
; behind a Pop Gosub belongs to the call of the caller, and a While of the
; caller left by Pop Gosub and a Goto.  A Pop Gosub changes which Defers of a
; program may share a place, so these cases are a program of their own.  The
; expected orders are those of model/scenarios.py of the change.  Correct:
; the checks.  t$ is the way through a case: a digit for each deferred
; statement that has run, a letter for each other statement.
DEFTYPE .l
Statement dq_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Function.l dq_count{c$}
  Shared t$
  n=0
  For k=1 To Len(t$)
    If Mid$(t$,k,1)=c$ Then n+1
  Next
  Function Return n
End Function

!TestCase{sub_in_front}                ; the subroutine with the Pop Gosub stands
  t$=""                                ; in front of the caller
  Gosub pf_u
  t$=t$+"i"
  !CheckStrEq{t$,"21i","order"}
  Goto pf_on
.pf_v
  Pop Gosub
  Goto pf_8
.pf_8
  Defer dq_run{"2"}
  Return
.pf_u
  Defer dq_run{"1"}
  Gosub pf_v
  t$=t$+"y"
  Return
.pf_on
!EndTestCase

!TestCase{goto_to_front}               ; the Goto leads to the front of the caller
  t$=""
  Gosub tf_u
  t$=t$+"i"
  !CheckStrEq{t$,"21i","order"}
  Goto tf_on
.tf_v
  Pop Gosub
  Goto tf_8
.tf_u
  Goto tf_7
.tf_8
  Defer dq_run{"2"}
  Return
.tf_7
  Defer dq_run{"1"}
  Gosub tf_v
  t$=t$+"y"
  Return
.tf_on
!EndTestCase

!TestCase{while_beside}                ; each Defer once, not at the jump
  t$=""
  Gosub wb_sub
  !CheckStrEq{Left$(t$,1),".","jump"}
  !CheckEq{dq_count{"1"},1,"first"}
  !CheckEq{dq_count{"2"},1,"second"}
  !CheckEq{Len(t$),4,"length"}
  Goto wb_on
.wb_sub
  While t$=""
    Defer dq_run{"1"}
    Gosub wb_inner
  Wend
  t$=t$+"y"
.wb_out
  t$=t$+"."
  If 1
    Defer dq_run{"2"}
    t$=t$+"a"
  EndIf
  Return
.wb_inner
  Pop Gosub
  Goto wb_out
.wb_on
!EndTestCase
