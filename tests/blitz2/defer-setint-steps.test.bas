; defer-setint-steps (OpenSpec change scope-cleanup, #1477) - as
; defer-setint, but the interruption comes at every instruction: the trace
; exception of a 68000 stops behind each one while the program adds and
; removes entries, above and below handlers, with a new block of records and
; an error that a handler takes.  At each place the chain
; (libs/seterrlib) is walked, and a subroutine of the program with Defers of
; its own runs on the system stack.
; Correct: the chain is complete at every place, the subroutine changes
; nothing of it and none of its statements runs, and each statement of the
; main program runs as often as without the trace.
DEFTYPE .l
Statement st_main{}
  Shared n
  n+1
End Statement
Statement st_proc{l.l}
  Defer st_main{}
  If l Then Statement Return
  Defer st_main{}
End Statement

Statement st_int2{}                   ; of the subroutine
  Shared r
  r+1
End Statement

!TestCase{every_instruction}
  Goto st_go
.st_old
  Dc.l 0
.st_steps                             ; the instructions
  Dc.l 0
.st_bad                               ; places with a wrong chain, or a changed one
  Dc.l 0
.st_mixed                             ; places where the head is being written
  Dc.l 0
.st_most                              ; the most entries
  Dc.l 0
.st_a4
  Dc.l 0,0
.st_top                               ; its operand: the head of the chain
  TokeJsr $d807
.st_on
  MOVEM.l d0-d1/a0-a1/a5-a6,-(a7)
  MOVEM.l a4-a5,st_a4
  MOVEA.l 4,a6
  LEA st_on1(pc),a5
  JSR -30(a6)                         ; Supervisor
  MOVEM.l (a7)+,d0-d1/a0-a1/a5-a6
  RTS
.st_on1
  MOVE.l $24,st_old
  MOVE.l #st_step,$24
  ORI.w #$8000,(a7)
  RTE
.st_off
  MOVEM.l d0-d1/a0-a1/a5-a6,-(a7)
  MOVEA.l 4,a6
  LEA st_off1(pc),a5
  JSR -30(a6)
  MOVEM.l (a7)+,d0-d1/a0-a1/a5-a6
  RTS
.st_off1
  MOVE.l st_old,$24
  ANDI.w #$7fff,(a7)
  RTE
.st_step
  MOVEM.l d0-d7/a0-a6,-(a7)
  ADDQ.l #1,st_steps
  MOVEA.l st_top+2,a0
  MOVEA.l 4(a0),a1                    ; the newest entry
  MOVE.l (a1),d0
  CMP.l (a0),d0
  BNE st_mix
  MOVE.w 6(a1),d0
  CMP.w 8(a0),d0
  BEQ st_walk
.st_mix
  ADDQ.l #1,st_mixed
.st_walk
  MOVEQ #0,d1                         ; P and d of the entry above
  MOVEQ #0,d2
  MOVEQ #0,d4
.st_next
  CMPA.l #$1000,a1
  BCS st_wrong
  MOVE.l (a1),d0
  CMPI.l #-1,d0
  BEQ st_end
  CMP.l d1,d0
  BCS st_wrong                        ; P never falls on the way out
  BNE st_p
  CMP.w 6(a1),d2
  BLT st_wrong                        ; and d never grows in a call
.st_p
  MOVE.l d0,d1
  MOVE.w 6(a1),d2
  CMPI.w #1,4(a1)
  BHI st_wrong
  BEQ st_defer                        ; no routine while its statement runs
  TST.l 16(a1)
  BEQ st_wrong
.st_defer
  ADDQ.l #1,d4
  CMPI.l #30,d4
  BEQ st_wrong
  MOVEA.l 8(a1),a1
  BRA st_next
.st_wrong
  ADDQ.l #1,st_bad
.st_end
  CMP.l st_most(pc),d4
  BLE st_run
  MOVE.l d4,st_most
.st_run
  MOVEA.l st_top+2,a0
  MOVEA.l 4(a0),a1
  MOVE.l (a0),-(a7)
  MOVE.l 4(a0),-(a7)
  MOVE.w 8(a0),-(a7)
  MOVE.l 4(a1),-(a7)
  MOVE.l 8(a1),-(a7)
  MOVE.l 16(a1),-(a7)
  MOVEM.l st_a4,a4-a5
  JSR st_int
  MOVEA.l st_top+2,a0
  MOVEA.l 4(a0),a1
  MOVEQ #0,d0
  MOVE.l (a7)+,d1:CMP.l 16(a1),d1:BEQ st_o1:ADDQ.l #1,d0
.st_o1
  MOVE.l (a7)+,d1:CMP.l 8(a1),d1:BEQ st_o2:ADDQ.l #1,d0
.st_o2
  MOVE.l (a7)+,d1:CMP.l 4(a1),d1:BEQ st_o3:ADDQ.l #1,d0
.st_o3
  MOVE.w (a7)+,d1:CMP.w 8(a0),d1:BEQ st_o4:ADDQ.l #1,d0
.st_o4
  MOVE.l (a7)+,d1:CMP.l 4(a0),d1:BEQ st_o5:ADDQ.l #1,d0
.st_o5
  MOVE.l (a7)+,d1:CMP.l (a0),d1:BEQ st_o6:ADDQ.l #1,d0
.st_o6
  ADD.l d0,st_bad
  MOVEM.l (a7)+,d0-d7/a0-a6
  RTE

.st_int                               ; what an interrupt routine calls
  Defer st_int2{}
  If r=0
    Defer st_int2{}
    SetErr
      r+1
    End SetErr
    Defer st_int2{}
    ClrErr
    SetErr
      r+1
    End SetErr
  EndIf
  Gosub st_int1
  Return
.st_int1
  Defer st_int2{}
  Pop Gosub
  Return

.st_sub                               ; what the program does
  lvl+1
  Defer st_main{}
  For i=1 To 2
    Defer st_main{}
    SetErr
      m+1
    End SetErr
    Defer st_main{}
    SetErr
      m+1
    End SetErr
    If i=2
      Defer st_main{}
      ClrErr
    EndIf
  Next
  st_proc{0}
  st_proc{1}
  If lvl<5
    Gosub st_sub
    lvl-1
  EndIf
  If lvl=4
    Defer st_main{}
    Pop Gosub
    Goto st_back
  EndIf
  Return
.st_part
  lvl=0:m=0:n=0
  SetErr
    m+100
    Goto st_taken
  End SetErr
  Defer st_main{}
  Gosub st_sub
  Return                              ; not reached: call 4 leaves with a Pop Gosub
.st_back                              ; as call 3
  MOVEQ #0,d0:TRAP #0
.st_taken
  Return
.st_go
  Gosub st_part                       ; without the trace
  plain=n
  MOVE.l a7,d0:PutReg d0,s
  r=0
  JSR st_on
  Gosub st_part
  JSR st_off
  MOVE.l a7,d0:PutReg d0,v
  MOVE.l st_steps,d0:PutReg d0,k
  MOVE.l st_bad,d0:PutReg d0,b
  MOVE.l st_mixed,d0:PutReg d0,x
  MOVE.l st_most,d0:PutReg d0,z
  NPrint "instructions ",k,", head being written ",x,", entries ",z,", statements ",n
  !CheckEq{b,0,"chain"}
  !CheckEq{r,0,"subroutine"}
  !CheckEq{n,plain,"main_program"}
  !CheckEq{v-s,0,"stack"}
  !Check{k>1000,"steps"}
  !Check{x>0,"head_being_written"}
  !Check{z>8,"more_than_eight"}
!EndTestCase
