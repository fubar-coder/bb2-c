; defer-place (OpenSpec change scope-cleanup, #1477) - what the trap handler
; behind errtraplib (rundebuglib's with runtime error checking, exec's
; without) is given for an error without a handler when Defers were open: the
; place of the error, its stack pointer and its registers but d1, once,
; behind the Defers.  A4 and A5 are not the program's at the error.  A spy in
; place of that trap handler keeps them and goes on in the case.
; Correct: the checks.
DEFTYPE .l
.sr_boom
  Dc.b "Boom",0
  Even
Statement hit{k}
  Shared ran,s$
  ran=ran*10+k
  s$="a string "+Str$(ran)
End Statement
Macro spy                               ; in a macro: no debug code in supervisor mode
  CMPI.l #32,(a7)
  BEQ sp_mine
  MOVE.l sp_old,-(a7)
  RTS
.sp_mine
  MOVEM.l d0-d7/a0-a6,sp_regs
  MOVE.l 6(a7),sp_pc
  MOVE USP,a0
  MOVE.l a0,sp_usp
  ADDQ.l #1,sp_times
  ADDQ.l #4,a7
  MOVE.l #sp_back,2(a7)
  RTE
End Macro
Macro spyin                             ; the trap handler errtraplib found
  MOVEA.l sp_hook+2,a0                  ; sethook: move.l a0,_erhook : rts
  MOVEA.l 2(a0),a0
  LEA -18(a0),a0
  MOVE.l (a0),sp_old
  MOVE.l #sp_spy,(a0)
End Macro
Macro spyout
  MOVEA.l sp_hook+2,a0
  MOVEA.l 2(a0),a0
  LEA -18(a0),a0
  MOVE.l sp_old,(a0)
End Macro
Macro trapit                              ; every register but d1 known, a4, a5 not the program's
  MOVE.l a4,sp_a4
  MOVE.l a5,sp_a5
  MOVE.l a7,sp_sp
  MOVEM.l sp_in,d0-d7/a0-a6
  TRAP #0
.sp_after
End Macro
Macro oldregs
  MOVE.l sp_a4,a4
  MOVE.l sp_a5,a5
End Macro
.sp_old
  Dc.l 0
.sp_pc
  Dc.l 0
.sp_usp
  Dc.l 0
.sp_times
  Dc.l 0
.sp_a4
  Dc.l 0
.sp_a5
  Dc.l 0
.sp_sp
  Dc.l 0
.sp_in
  Dc.l sr_boom,$11111111,$22222222,$33333333,$44444444,$55555555,$66666666,$77777777
  Dc.l $80808080,$81818180,$82828280,$83838380,$84848480,$85858580,$86868680
.sp_regs
  Dc.l 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0

!TestCase{place}
  Goto pl_go
.sp_hook
  TokeJsr $d206
.sp_spy
  !spy
.pl_go
  ran=0
  !spyin
  Defer hit{1}
  Defer hit{2}
  !trapit
.sp_back
  !oldregs
  !spyout
  MOVE.l sp_pc,d0
  SUB.l #sp_after,d0
  PutReg d0,dpc
  MOVE.l sp_usp,d0
  SUB.l sp_sp,d0
  PutReg d0,dsp
  MOVE.l sp_times,d0
  PutReg d0,times
  bad=0
  For i=0 To 14
    MOVE.l #sp_in,d0
    PutReg d0,p
    MOVE.l #sp_regs,d0
    PutReg d0,q
    If Peek.l(p+4*i)<>Peek.l(q+4*i) Then bad=bad+(1 LSL i)
  Next
  !CheckEq{ran,21,"defers_ran"}
  !CheckStrEq{s$,"a string 21","string"}
  !CheckEq{times,1,"once"}
  !CheckEq{dpc,0,"place"}
  !CheckEq{dsp,0,"a7"}
  !CheckEq{bad,2,"registers_but_d1"}
!EndTestCase
