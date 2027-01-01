; defer-leave (OpenSpec change scope-cleanup, #1477) - a Goto out of a block
; runs the statements of the Defers of the blocks it leaves, from the inside
; out, and a Pop For, Pop While, Pop Repeat, Pop If or Pop Select those of
; its block and of the blocks inside it, at the Pop.  A Goto in the same
; block runs none.  (The ends of the blocks: defer-blocks; a For left
; without Pop For: defer-for-left.)
; Correct: the checks.  t$ is the way through a case: a letter for each
; deferred statement that has run, a dot for the program between them.
DEFTYPE .l
Statement dv_run{a$}
  Shared t$
  t$=t$+a$
End Statement

!TestCase{two_blocks}
  t$="":n=0
  While n<3
    n+1
    Defer dv_run{"W"}
    If n=2
      Defer dv_run{"I"}
      t$=t$+"."
      Goto tb_out
    EndIf
    t$=t$+","
  Wend
  t$=t$+"wrong"
.tb_out
  t$=t$+"/"
  !CheckStrEq{t$,",W.IW/","order"}
!EndTestCase

!TestCase{goto_up}                    ; out of the block, to a label in front of it
  t$="":n=0
.gu_again
  n+1
  If n<3
    Defer dv_run{Str$(n)}
    t$=t$+"."
    Goto gu_again
  EndIf
  t$=t$+"/"
  !CheckStrEq{t$,".1.2/","order"}
!EndTestCase

!TestCase{same_block}
  t$=""
  If 1
    Defer dv_run{"A"}
    Goto sb_on
    t$=t$+"wrong"
.sb_on
    t$=t$+"."
  EndIf
  t$=t$+"/"
  !CheckStrEq{t$,".A/","order"}
!EndTestCase

!TestCase{inner_block_only}           ; the outer block goes on
  t$=""
  If 1
    Defer dv_run{"A"}
    Repeat
      Defer dv_run{"B"}
      If 1 Then Goto io_on
      t$=t$+"wrong"
    Forever
.io_on
    t$=t$+"."
  EndIf
  !CheckStrEq{t$,"B.A","order"}
!EndTestCase

!TestCase{pop_for}
  t$="":m=5:s=1
  For i=1 To 5
    Defer dv_run{Str$(i)}
    If i=2 Then Pop For:t$=t$+".":Goto pf_out
  Next
  t$=t$+"wrong"
.pf_out
  t$=t$+"/"
  For i=1 To m Step s                 ; with values on the stack
    Defer dv_run{Str$(i)}
    If i=3
      Defer dv_run{"I"}
      Pop For
      t$=t$+"."
      Goto pg_out
    EndIf
  Next
  t$=t$+"wrong"
.pg_out
  t$=t$+"/"
  !CheckStrEq{t$,"12./12I3./","order"}
!EndTestCase

!TestCase{pop_two_for}
  t$="":m=2
  If 1
    Defer dv_run{"A"}
    For i=1 To m
      Defer dv_run{"B"}
      For j=1 To m
        Defer dv_run{"C"}
        If j=2
          Pop For
          t$=t$+"."
          Pop For
          t$=t$+","
          Goto pt_out
        EndIf
      Next
    Next
    t$=t$+"wrong"
.pt_out
    t$=t$+"/"
  EndIf
  !CheckStrEq{t$,"CC.B,/A","order"}
!EndTestCase

!TestCase{pop_while_repeat}
  t$="":n=0
  While n<3
    n+1
    Defer dv_run{"W"}
    If n=2 Then Pop While:t$=t$+".":Goto pw_out
  Wend
.pw_out
  t$=t$+"/"
  Repeat
    Defer dv_run{"R"}
    If 1
      Defer dv_run{"I"}
      Pop Repeat
      t$=t$+"."
      Goto pr_out
    EndIf
  Forever
.pr_out
  t$=t$+"/"
  !CheckStrEq{t$,"WW./IR./","order"}
!EndTestCase

!TestCase{pop_if}
  t$=""
  If 1
    Defer dv_run{"A"}
    Pop If
    t$=t$+"."
    Goto pi_out
  EndIf
.pi_out
  t$=t$+"/"
  !CheckStrEq{t$,"A./","order"}
!EndTestCase

!TestCase{pop_select}                 ; in a body, and with the value on the stack
  t$="":k=3
  MOVE.l a7,d0:PutReg d0,s
  Select k
    Case 3
      Defer dv_run{"A"}
      Pop Select
      t$=t$+"."
      Goto ps_1
  End Select
.ps_1
  t$=t$+"/"
  Select k
    Defer dv_run{"B"}
    Pop Select
    t$=t$+"."
    Goto ps_2
    Case 3
      t$=t$+"wrong"
  End Select
.ps_2
  t$=t$+"/"
  Select "a"+Str$(k)
    Defer dv_run{"C"}
    Pop Select
    t$=t$+"."
    Goto ps_3
    Case "a3"
      t$=t$+"wrong"
  End Select
.ps_3
  MOVE.l a7,d0:PutReg d0,v
  !CheckStrEq{t$,"A./B./C.","order"}
  !CheckEq{v-s,0,"stack"}
!EndTestCase

!TestCase{handler_leaves}             ; the handler of the block leaves it
  t$="":n=0
  While n<3
    n+1
    SetErr
      t$=t$+"h"
      Goto hl_out
    End SetErr
    Defer dv_run{Str$(n)}
    If n=2
      MOVEQ #0,d0:TRAP #0
      t$=t$+"wrong"
    EndIf
  Wend
.hl_out
  t$=t$+"/"
  !CheckStrEq{t$,"1h2/","order"}
!EndTestCase
