; defer-for-left (OpenSpec changes scope-cleanup and defer-block-heads, #1477) - a For loop
; left by Goto without Pop For: in a program with a Defer the compiler writes the
; missing Pop For, so the loop ends at the Goto as any other block does, its Defers run
; and nothing of it stays on the stack, with constant bounds and with others.
; Correct: each statement runs once, at the Goto, from the inside out; the stack pointer
; is the one in front of the loop.
DEFTYPE .l
Statement dt_run{a$}
  Shared t$
  t$=t$+a$
End Statement

!TestCase{at_the_goto}
  t$=""
  Gosub ar_sub
  t$=t$+"/"
  !CheckStrEq{t$,"A./","order"}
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
  !CheckStrEq{t$,"BA./","order"}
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

!TestCase{later_seterr}               ; nothing of it is left for a SetErr behind it
  t$=""
  Gosub ls_sub
  t$=t$+"/"
  !CheckStrEq{t$,"A.,/","order"}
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

!TestCase{pop_gosub_for}              ; the same out of a For with values on the stack: it
  t$="":n=3                           ; is the caller's, so the compiler writes no Pop For
  Gosub pf_sub
  t$=t$+"/"
  !CheckStrEq{t$,".A/","order"}
  !Check{w<u,"stack_behind_the_goto"}
  Goto pf_on
.pf_sub
  MOVE.l a7,d0:PutReg d0,u
  For i=1 To n
    Defer dt_run{"A"}
    Gosub pf_inner
  Next
.pf_out
  MOVE.l a7,d0:PutReg d0,w
  t$=t$+"."
  GetReg d0,u:MOVE.l d0,a7            ; takes them off, so the Return finds its call
  Return
.pf_inner
  Pop Gosub
  Goto pf_out
.pf_on
!EndTestCase

!TestCase{for_behind_pop_gosub}       ; a For that begins behind the Pop Gosub is no loop of
  t$="":n=3                           ; the caller: the compiler writes its Pop For
  Gosub fb_a
  t$=t$+"/"
  !CheckStrEq{t$,"x.A/","order"}
  Goto fb_on
.fb_a
  Defer dt_run{"A"}
  Gosub fb_b
  t$=t$+"wrong"
  Return
.fb_b
  Pop Gosub
  For i=1 To n
    If i=2 Then Goto fb_out
    t$=t$+"x"
  Next
.fb_out
  t$=t$+"."
  Return
.fb_on
!EndTestCase

!TestCase{two_loops}                  ; with values on the stack, and a Defer behind them
  t$="":n=3:k=1
  MOVE.l a7,d0:PutReg d0,s
  Gosub tl_sub
  MOVE.l a7,d0:PutReg d0,v
  t$=t$+"/"
  !CheckStrEq{t$,"CDCBA.E/","order"}
  !CheckEq{v-s,0,"stack"}
  !CheckEq{w-u,0,"stack_behind_the_goto"}
  Goto tl_on
.tl_sub
  MOVE.l a7,d0:PutReg d0,u
  While n
    Defer dt_run{"A"}
    For i=1 To n Step k
      Defer dt_run{"B"}
      For j=n To 1 Step -1
        Defer dt_run{"C"}
        If j=2
          Defer dt_run{"D"}
          Goto tl_out
        EndIf
      Next
    Next
  Wend
.tl_out
  MOVE.l a7,d0:PutReg d0,w
  Defer dt_run{"E"}
  t$=t$+"."
  Return
.tl_on
!EndTestCase

!TestCase{in_a_while}                 ; to a label in front of the Wend: once in each pass
  t$="":n=0
  While n<3
    n+1
    Defer dt_run{"W"}
    For i=1 To 3
      Goto iw_9
    Next
.iw_9
    t$=t$+"."
  Wend
  !CheckStrEq{t$,".W.W.W","order"}
!EndTestCase

!TestCase{no_entry}                   ; a loop without a Defer of its own, in a subroutine
  t$="":a=0
  For k=1 To 20
    Gosub ne_sub
  Next
  !CheckEq{a,20,"returned"}
  Goto ne_on
.ne_sub
  For i=1 To k
    Goto ne_out
  Next
.ne_out
  a+1
  Return
.ne_on
!EndTestCase
