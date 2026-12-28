; for-pop (#1451) - Pop For: several in a row remove the inner and then the
; outer loops, each with what it has on the stack, and the count goes back at
; the end of a block or branch and behind Goto and Return.  a7 is read before
; the outer For and behind the exit (through d0: PutReg a7 would give a7-60)
; and put back, so a wrong one does not disturb the next check; the 32 bytes
; above it are free, so that one that is too high overwrites nothing.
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

!TestCase{constant_in_variable}
  n=5
  !spin
  For i=1 To n
    For j=1 To 5
      If i=2 AND j=3 Then Pop For:Pop For:Goto cv_out
    Next
  Next
.cv_out
  !spout
  !CheckEq{i*10+j,23,"counters"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{variable_in_constant}
  n=5:s=1
  !spin
  For i=1 To 5
    For j=1 To n Step s
      If i=2 AND j=3 Then Pop For:Pop For:Goto vc_out
    Next
  Next
.vc_out
  !spout
  !CheckEq{i*10+j,23,"counters"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{word_in_long}                ; the counters' types differ
  n=5:s=1
  !spin
  For i=1 To n Step s
    For w.w=1 To n Step s
      If i=2 AND w=3 Then Pop For:Pop For:Goto wl_out
    Next
  Next
.wl_out
  !spout
  !CheckEq{i*10+w,23,"counters"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{three_loops}                 ; one, two and three loops at once
  Dim ts(3)
  n=3:s=1
  For m=1 To 3
    !spin
    For i=1 To n
      For w.w=1 To 3
        For q.q=1 To n Step s
          If m=1
            Pop For
            Goto tl_one
          EndIf
          If m=2
            Pop For:Pop For
            Goto tl_two
          EndIf
          If m=3
            Pop For:Pop For:Pop For
            Goto tl_out
          EndIf
        Next
.tl_one
        Pop For:Pop For
        Goto tl_out
      Next
.tl_two
      Pop For
      Goto tl_out
    Next
.tl_out
    !spout
    ts(m)=sd
  Next
  !CheckEq{ts(1),0,"one"}
  !CheckEq{ts(2),0,"two"}
  !CheckEq{ts(3),0,"three"}
!EndTestCase

!TestCase{branches}                    ; Else, Case, Default, While, Repeat
  Dim bs(8)
  n=9
  For m=1 To 7
    !spin
    For w.w=1 To 9
      For i=1 To n
        If m<3
          If m=1
            Pop For:Goto br_one
          Else
            Pop For:Pop For:Goto br_out
          EndIf
        EndIf
        Select m
          Case 3
            Pop Select:Pop For
            Goto br_one
          Case 4
            Pop Select:Pop For:Pop For
            Goto br_out
          Default
            If m=5 Then Pop Select:Pop For:Pop For:Goto br_out
        End Select
        While m=6
          Pop For:Pop For
          Goto br_out
        Wend
        Repeat
          If m=7 Then Pop For:Goto br_one Else Pop For:Pop For:Goto br_out
        Until 1
      Next
.br_one
      Pop For
      Goto br_out
    Next
.br_out
    !spout
    bs(m)=sd
  Next
  !CheckEq{bs(1),0,"if"}
  !CheckEq{bs(2),0,"else"}
  !CheckEq{bs(3),0,"case"}
  !CheckEq{bs(4),0,"second_case"}
  !CheckEq{bs(5),0,"default"}
  !CheckEq{bs(6),0,"while"}
  !CheckEq{bs(7),0,"repeat"}
!EndTestCase

!TestCase{without_goto}                ; the end of the block alone, not a Goto
  Dim wg(5)
  For m=1 To 5
    n=9:t=0:k=m
    !spin
    For i=1 To n
      For j=1 To 9
        If m=1
          Pop For
          t=1
        Else
          If m=2 Then Pop For:Pop For:Goto wg_out
        EndIf
        While k=3
          Pop For
          t=1:k=0
        Wend
        Repeat
          If k=4 Then Pop For:t=1
        Until 1
        If t=1 Then Goto wg_one
        Select m
          Case 6                       ; not reached: the count of each branch
            Pop For
          Case 7
            Pop For:Pop For
          Default
            t=2
        End Select
        Pop For:Pop For
        Goto wg_out
      Next
.wg_one
      Pop For
      Goto wg_out
    Next
.wg_out
    !spout
    wg(m)=sd
  Next
  !CheckEq{wg(1),0,"if"}
  !CheckEq{wg(2),0,"else"}
  !CheckEq{wg(3),0,"while"}
  !CheckEq{wg(4),0,"one_line"}
  !CheckEq{wg(5),0,"behind"}
!EndTestCase

!TestCase{behind_goto}                 ; the count goes back in the same block
  n=9:m=0
  Dim bg(3)
.bg_again
  m+1
  !spin
  For w.w=1 To 3
    For i=1 To n
      If m=2 Then Goto bg_two
      Pop For
      Goto bg_one
.bg_two
      Pop For:Pop For
      Goto bg_out
    Next
.bg_one
    Pop For
    Goto bg_out
  Next
.bg_out
  !spout
  bg(m)=sd
  If m<2 Then Goto bg_again
  !CheckEq{bg(1),0,"one_and_one"}
  !CheckEq{bg(2),0,"two"}
!EndTestCase

!TestCase{behind_return}
  n=9
  Goto rt_go
.rt_sub
  For w.w=1 To 3
    For i=1 To n
      If m=2 Then Goto rt_two
      Pop For:Pop For
      r=1
      Return
.rt_two
      Pop For:Pop For
      r=2
      Return
    Next
  Next
  Return
.rt_go
  !spin
  m=1:Gosub rt_sub:k=r
  m=2:Gosub rt_sub:k=k*10+r
  !spout
  !CheckEq{k,12,"returned"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{loop_behind_pop}             ; a loop opened behind a Pop For
  n=9:c=0
  !spin
  For w.w=1 To n
    For i=1 To 9
      Pop For
      For q.q=1 To n
        c+1
        If q=3 Then Pop For:Pop For:Goto lb_out
      Next
      Goto lb_out
    Next
  Next
.lb_out
  !spout
  !CheckEq{c,3,"passes"}
  !CheckEq{sd,0,"stack"}
!EndTestCase
