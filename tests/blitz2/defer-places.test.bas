; defer-places (OpenSpec change defer-block-heads, #1477) - the order of all
; statements where Defers of different blocks and subroutines could get in
; each other's way: a handler in a For left open, two subroutines that an
; On..Goto connects, an On..Goto out of an If, a Goto back, an If of a
; procedure with a label in it, a subroutine in the text of the For that
; calls it.  The expected orders are those of the scenarios of the change
; (model/scenarios.py).  Correct: the checks.  t$ is the way through a case:
; a digit for each deferred statement that has run, a letter for each other
; statement, H for the handler.
; (With Pop Gosub: defer-places-popgosub, since that changes the rules for
; the whole program; a For left and a Return: defer-places-unchecked; the
; main program without a Gosub: defer-places-main.)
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
Statement dq_mark{}                    ; an If with a label and a Gosub of its own
  Shared t$
  If 1
    Defer dq_run{"1"}
.mk_9
    Defer dq_run{"2"}
  EndIf
  t$=t$+"c"
  Gosub mk_sub
  Statement Return
.mk_sub
  t$=t$+"d"
  Return
End Statement

!TestCase{for_handler}                 ; the handler of the For left open ends
  t$="":n=0                            ; with the While around it
  SetErr
    t$=t$+"H"
    Goto fh_out
  End SetErr
  While n<2
    n+1
    For i=1 To 3
      SetErr
        t$=t$+"x"
        Goto fh_out
      End SetErr
      Goto fh_9
    Next
.fh_9
    t$=t$+"c"
  Wend
  t$=t$+"d"
  MOVEQ #0,d0:TRAP #0
  t$=t$+"y"
.fh_out
  !CheckStrEq{t$,"ccdH","order"}
!EndTestCase

!TestCase{on_goto_connects}            ; both at the Return of the second
  t$="":x=1
  Gosub og_a
  t$=t$+"c"
  !CheckStrEq{t$,"ab21c","order"}
  Goto og_on
.og_a
  Defer dq_run{"1"}
  t$=t$+"a"
  On x Goto og_l
  t$=t$+"y"
  Return
.og_l
  Defer dq_run{"2"}
  t$=t$+"b"
  Return
.og_on
!EndTestCase

!TestCase{on_goto_out_of_if}           ; the first pass jumps, the second not
  t$="":n=0
  While n<2
    n+1
    Defer dq_run{"1"}
    If 1
      Defer dq_run{"2"}
      On n Goto oi_9
    EndIf
    t$=t$+"d"
.oi_9
    t$=t$+"c"
  Wend
  t$=t$+"f"
  !CheckStrEq{t$,"c212dc1f","order"}
!EndTestCase

!TestCase{goto_back}                   ; the second Defer is executed first
  t$=""
  If 1
    Goto gb_8
.gb_9
    Defer dq_run{"1"}
    Goto gb_7
.gb_8
    Defer dq_run{"2"}
    Goto gb_9
.gb_7
    t$=t$+"c"
  EndIf
  t$=t$+"f"
  !CheckStrEq{t$,"c12f","order"}
!EndTestCase

!TestCase{procedure_label_in_if}
  t$=""
  dq_mark{}
  !CheckStrEq{t$,"21cd","order"}
!EndTestCase

!TestCase{sub_in_for_text}
  t$="":n=2
  For i=1 To n
    Gosub ft_inner
    Goto ft_on
.ft_inner
    Defer dq_run{"1"}
    t$=t$+"b"
    Return
.ft_on
    Defer dq_run{"4"}
    t$=t$+"c"
  Next
  t$=t$+"f"
  !CheckStrEq{t$,"b1c4b1c4f","order"}
!EndTestCase

!TestCase{on_goto_beside}              ; an If left by On..Goto, one beside it:
  t$="":x=1                            ; each Defer once, not at the jump
  Gosub ob_sub
  !CheckStrEq{Left$(t$,1),".","jump"}
  !CheckEq{dq_count{"1"},1,"first"}
  !CheckEq{dq_count{"2"},1,"second"}
  !CheckEq{Len(t$),4,"length"}
  Goto ob_on
.ob_sub
  If 1
    Defer dq_run{"1"}
    On x Goto ob_out
  EndIf
  t$=t$+"y"
.ob_out
  t$=t$+"."
  If 1
    Defer dq_run{"2"}
    t$=t$+"a"
  EndIf
  Return
.ob_on
!EndTestCase
