; defer-setint-steps (OpenSpec changes scope-cleanup and defer-block-heads, #1477) -
; as defer-setint, but the interruption comes at every instruction: the trace
; exception of a 68000 stops behind each one while the program registers and ends
; Defers and handlers, in more nested calls than the store of Defer blocks holds and in
; Statements, up to an error that a handler takes.  At each place the
; structure (libs/seterrlib) is walked, and a subroutine of the program with Defers of
; its own runs on the system stack.  A program without a SetInt does not test for that
; stack, so there is one here.
; Correct: the structure is right at every place, the subroutine changes
; nothing of it and none of its statements runs, and each statement of the
; main program runs as often as without the trace.  Two controls, each with something
; broken on purpose: the walk finds it, and so does the comparison.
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
.st_bad                               ; places with a wrong structure, or a changed one
  Dc.l 0
.st_mixed                             ; places where the head is being written
  Dc.l 0
.st_most                              ; the most Defer blocks outside the frames
  Dc.l 0
.st_a4
  Dc.l 0,0
.st_mainb                             ; the main program's Defer block
  Dc.l 0
.st_places                            ; the places for Defers of each other one
  Dc.l 0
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
  MOVEM.l st_a4,a4-a5
  JSR st_look
  ADD.l d0,st_bad
  JSR st_sum
  MOVE.l d0,-(a7)
  JSR st_int
  MOVEM.l st_a4,a4-a5
  JSR st_sum
  CMP.l (a7)+,d0
  BEQ st_same
  ADDQ.l #1,st_bad
.st_same
  MOVEM.l (a7)+,d0-d7/a0-a6
  RTE

; The structure: at -32768(a5) P of the newest Defer block outside the frames, at
; -32764 that block, at -32760 the newest one in a frame.  Of a block B: below
; it its places, at B the block before it (0: the main program's), 4 its P, 8 the block
; behind it, 12 and 24 its two handlers
.st_look                              ; d0 = 1: it is wrong; changes nothing else
  MOVEM.l d1-d6/a0-a2,-(a7)
  MOVE.l -32760(a5),d0
  MOVEQ #20,d4
.st_frame
  CMPI.l #-1,d0
  BEQ st_calls
  BTST #0,d0
  BEQ st_wrong
  SUBQ.l #1,d0
  MOVEA.l d0,a0
  MOVEQ #8,d3
.st_place                             ; the places up to the link, which is odd
  MOVE.l (a0)+,d1
  BEQ st_empty
  BTST #0,d1
  BNE st_link
  CMPI.l #$1000,d1
  BCS st_wrong
.st_empty
  SUBQ.l #1,d3
  BNE st_place
  BRA st_wrong
.st_link
  CMP.l d0,d1                         ; it leads further out
  BLS st_wrong
  MOVE.l d1,d0
  SUBQ.l #1,d4
  BNE st_frame
  BRA st_wrong
.st_calls
  MOVEA.l -32764(a5),a1
  MOVE.l 4(a1),d0
  CMP.l -32768(a5),d0
  BEQ st_head
  ADDQ.l #1,st_mixed
.st_head
  MOVEQ #0,d2                         ; P of the block further in, that block
  SUBA.l a2,a2
  MOVEQ #0,d5
.st_block
  ADDQ.l #1,d5
  CMPI.l #30,d5
  BEQ st_wrong
  CMP.l 4(a1),d2                      ; P rises on the way out
  BCC st_wrong
  MOVE.l 4(a1),d2
  MOVE.l a2,d0
  BEQ st_first
  CMPA.l 8(a1),a2                     ; the way back
  BNE st_wrong
.st_first
  MOVE.l 12(a1),d1
  BSR st_hand
  BNE st_wrong
  MOVE.l 24(a1),d1
  BSR st_hand
  BNE st_wrong
  TST.l (a1)
  BEQ st_right
  MOVEA.l a1,a0
  MOVE.l st_places(pc),d3
.st_place2
  MOVE.l -(a0),d1
  BEQ st_empty2
  BTST #0,d1
  BNE st_wrong
  CMPI.l #$1000,d1
  BCS st_wrong
.st_empty2
  SUBQ.l #1,d3
  BNE st_place2
  MOVEA.l a1,a2
  MOVEA.l (a1),a1
  BRA st_block
.st_right
  CMP.l st_most(pc),d5
  BLE st_most1
  MOVE.l d5,st_most
.st_most1
  MOVEQ #0,d0
  BRA st_looked
.st_wrong
  MOVEQ #1,d0
.st_looked
  MOVEM.l (a7)+,d1-d6/a0-a2
  RTS
.st_hand                              ; EQ: d1 is no handler or one, in front of it a place
  TST.l d1
  BEQ st_hand2
  BTST #0,d1
  BNE st_hand2
  CMPI.l #$1000,d1
  BCS st_hand1
  MOVEA.l d1,a0
  MOVE.w -2(a0),d1
  ANDI.w #$8003,d1
  BEQ st_hand2                        ; 0: no place outside the blocks inside its own
  CMPI.w #$8000,d1
  RTS
.st_hand1
  MOVEQ #1,d1
.st_hand2
  RTS

.st_sum                               ; d0 = over all Defer blocks, the free ones too
  MOVEM.l d1/a0-a2,-(a7)
  MOVEQ #0,d0
  LEA -32768(a5),a0
  MOVEA.l st_mainb(pc),a1
.st_sum1
  LEA 36(a1),a2                       ; up to behind its handlers
.st_sum2
  ADD.l (a0)+,d0
  ROL.l #1,d0
  CMPA.l a2,a0
  BNE st_sum2
  MOVE.l 8(a1),d1
  BEQ st_sum3
  MOVEA.l d1,a1
  MOVEA.l a1,a0
  MOVE.l st_places(pc),d1
  LSL.l #2,d1
  SUBA.l d1,a0
  BRA st_sum1
.st_sum3
  MOVEM.l (a7)+,d1/a0-a2
  RTS

.st_find                              ; the main program's block, the places of the others
  MOVEA.l -32764(a5),a0
.st_find1
  TST.l (a0)
  BEQ st_find2
  MOVEA.l (a0),a0
  BRA st_find1
.st_find2
  MOVE.l a0,st_mainb
  MOVE.l 8(a0),d0
  SUB.l a0,d0                         ; one lies behind the other
  SUBI.l #36,d0
  LSR.l #2,d0
  MOVE.l d0,st_places
  RTS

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
  If lvl<10
    Gosub st_sub
    lvl-1
  EndIf
  If lvl=9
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
  Return                              ; not reached: call 9 leaves with a Pop Gosub
.st_back                              ; as call 8
  MOVEQ #0,d0:TRAP #0
.st_taken
  Return
.st_go
  SetInt 5                            ; gone at once
    r2+1
  End SetInt
  ClrInt 5
  JSR st_find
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
  NPrint "instructions ",k,", head being written ",x,", blocks ",z,", statements ",n
  !CheckEq{b,0,"structure"}
  !CheckEq{r,0,"subroutine"}
  !CheckEq{n,plain,"main_program"}
  !CheckEq{v-s,0,"stack"}
  !Check{k>1000,"steps"}
  !Check{x>0,"head_being_written"}
  !Check{z>8,"more_than_eight"}
!EndTestCase

!TestCase{walk_finds_it}               ; the controls
  Goto wf_go
.wf_sub
  Defer st_main{}
  MOVEM.l d0-d2/a0,-(a7)
  MOVEQ #0,d1
  JSR st_look                         ; right
  MOVE.l d0,d2
  MOVEA.l -32764(a5),a0
  ADDQ.l #1,-4(a0)                    ; a place that holds no routine
  JSR st_look
  ADD.l d0,d1
  SUBQ.l #1,-4(a0)
  MOVE.l (a0),-(a7)                   ; a block that leads to itself
  MOVE.l a0,(a0)
  JSR st_look
  ADD.l d0,d1
  MOVE.l (a7)+,(a0)
  MOVE.l #$12344,-32760(a5)           ; a frame that is none
  JSR st_look
  ADD.l d0,d1
  MOVE.l #-1,-32760(a5)
  MOVE.l d1,wf_found
  MOVE.l d2,wf_right
  MOVEM.l (a7)+,d0-d2/a0
  Return
.wf_found
  Dc.l 0
.wf_right
  Dc.l 0
.wf_go
  n=0
  JSR st_find
  Gosub wf_sub
  MOVE.l wf_right,d0:PutReg d0,a
  MOVE.l wf_found,d0:PutReg d0,b
  !CheckEq{a,0,"right"}
  !CheckEq{b,3,"wrong"}
  !CheckEq{n,1,"defer"}
!EndTestCase

!TestCase{without_the_test}            ; the other control: a program without a SetInt
  Goto wt_go
.wt_super                             ; the subroutine on the system stack
  MOVEM.l d2-d7/a2-a4/a6,-(a7)
  MOVEM.l st_a4,a4-a5
  JSR wt_sub
  MOVEM.l (a7)+,d2-d7/a2-a4/a6
  RTE
.wt_sub
  Defer st_int2{}
  Return
.wt_run
  MOVEM.l d0-d1/a0-a1/a5-a6,-(a7)
  MOVEM.l a4-a5,st_a4
  MOVEA.l 4,a6
  LEA wt_super(pc),a5
  JSR -30(a6)                         ; Supervisor
  MOVEM.l (a7)+,d0-d1/a0-a1/a5-a6
  Return
.wt_go
  r=0
  Gosub wt_run
  q=r
  CLR.b -32756(a5)                    ; the program has a SetInt: no longer
  Gosub wt_run
  MOVE.b #-1,-32756(a5)
  !CheckEq{q,0,"with_it"}
  !CheckEq{r,1,"without_it"}
!EndTestCase
