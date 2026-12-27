; select-pop (#1453) - several Pop Select in a row leave several nested Selects
; from the inside out, one each: in the bodies and in the code in front of the
; first Case.  The count goes back at the end of a block or branch and behind
; Goto and Return.  a7 is read through d0 (PutReg a7 would give a7-60) and put
; back, so a wrong one does not disturb the next check; the 32 bytes above it
; are free, so that one that is too high overwrites nothing.
DEFTYPE .l

Macro spin
  LEA -32(a7),a7
  MOVE.l a7,d0:PutReg d0,sp0
End Macro
Macro spout                            ; the difference is in sd
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  LEA 32(a7),a7
  sd=sp1-sp0
End Macro

!TestBatchInit
  vb.b=5:vw.w=5:vl=5:vq.q=5:one=1:s$="five"
!EndTestBatchInit

!TestCase{body_in_before}              ; the inner one in a body, the outer in front
  !spin
  Select vl
    Select vw
      Case 5:Pop Select:Pop Select:Goto bb_out
    End Select
    Case 5:vl=5
  End Select
.bb_out
  !spout
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{before_in_before}            ; both in front of their first Case
  !spin
  Select vq*one
    v=1
    Select vw
      v=2
      Pop Select:Pop Select:Goto bi_out
      Case 5:v=3
    End Select
    Case 5:v=4
  End Select
.bi_out
  !spout
  !CheckEq{v,2,"value"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{before_in_body}              ; the outer one in a body
  !spin
  Select vl
    Case 5
      Select vw
        Pop Select:Pop Select:Goto ib_out
        Case 5:v=3
      End Select
  End Select
.ib_out
  !spout
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{string_and_number}
  !spin
  Select s$
    Select vw
      v=2
      Pop Select:Pop Select:Goto sn_1
    End Select
    Case "five":v=4
  End Select
.sn_1
  Select vb
    Select s$
      Case "five":Pop Select:Pop Select:Goto sn_2
    End Select
    Case 5:v=4
  End Select
.sn_2
  !spout
  !CheckEq{v,2,"value"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{branches}                    ; the count of each branch and block
  Dim bs(6)
  For m=1 To 5
    !spin
    Select vl
      Select vw
        If m=1
          Pop Select:Goto br_one
        Else
          If m=2 Then Pop Select:Pop Select:Goto br_out
        EndIf
        While m=3
          Pop Select:Pop Select
          Goto br_out
        Wend
        Select m
          Case 4:Pop Select:Pop Select:Goto br_one
          Default:Pop Select:Pop Select:Pop Select:Goto br_out
        End Select
      End Select
.br_one
      Pop Select
      Goto br_out
      Case 5:v=9
    End Select
.br_out
    !spout
    bs(m)=sd
  Next
  !CheckEq{bs(1),0,"if"}
  !CheckEq{bs(2),0,"else"}
  !CheckEq{bs(3),0,"while"}
  !CheckEq{bs(4),0,"case"}
  !CheckEq{bs(5),0,"default"}
!EndTestCase

!TestCase{behind_goto}                 ; the count goes back in the same block
  Dim bg(3)
  For m=1 To 2
    !spin
    Select vl
      Select vw
        If m=2 Then Goto bg_two
        Pop Select
        Goto bg_one
.bg_two
        Pop Select:Pop Select
        Goto bg_out
      End Select
.bg_one
      Pop Select
      Goto bg_out
      Case 5:v=9
    End Select
.bg_out
    !spout
    bg(m)=sd
  Next
  !CheckEq{bg(1),0,"one_and_one"}
  !CheckEq{bg(2),0,"two"}
!EndTestCase

!TestCase{behind_return}
  Goto rt_go
.rt_sub
  Select vl
    Select vw
      If m=2 Then Goto rt_two
      Pop Select:Pop Select
      r=1
      Return
.rt_two
      Pop Select:Pop Select
      r=2
      Return
    End Select
    Case 5:r=9
  End Select
  Return
.rt_go
  !spin
  m=1:Gosub rt_sub:k=r
  m=2:Gosub rt_sub:k=k*10+r
  !spout
  !CheckEq{k,12,"returned"}
  !CheckEq{sd,0,"stack"}
!EndTestCase
