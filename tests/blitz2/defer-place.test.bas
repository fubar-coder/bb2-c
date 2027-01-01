; defer-place (OpenSpec change scope-cleanup, #1477) - what the trap handler
; behind errtraplib (rundebuglib's with runtime error checking, exec's
; without) is given for an error without a handler when Defers were open: the
; place of the error, its stack pointer and the message in D0, once, behind
; the Defers.  The other registers are not kept for it.  A4 and A5 are not
; the program's at the error.  A spy in place of that trap handler keeps them
; and goes on in the case.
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
  MOVE.l sp_cont,2(a7)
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
Macro before                            ; what the error must find again; on at bk_`1
  MOVE.l #bk_`1,d0
  MOVE.l d0,sp_cont
  MOVE.l a4,sp_a4
  MOVE.l a5,sp_a5
  MOVE.l a7,sp_sp
End Macro
Macro trapit                            ; every register known, a4, a5 not the program's
  !before{`1}
  MOVE.l #af_`1,d0
  MOVE.l d0,sp_want
  MOVEM.l sp_in,d0-d7/a0-a6
  TRAP #0
.af_`1
End Macro
Macro oldregs
  MOVE.l sp_sp,a7
  MOVE.l sp_a4,a4
  MOVE.l sp_a5,a5
End Macro
.sp_old
  Dc.l 0
.sp_pc
  Dc.l 0
.sp_usp
  Dc.l 0
.sp_want
  Dc.l 0
.sp_cont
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

Statement code{}                        ; never called: the address of sethook, the spy
.sp_hook
  TokeJsr $d206
.sp_spy
  !spy
End Statement
Statement inproc{k}                     ; its own Defer and the older ones run
  Shared l$
  a$="local "+Str$(k)
  Defer hit{k}
  !trapit{pr}
.bk_pr
  !oldregs
  l$=a$
End Statement
Statement inlib{k}                      ; memlib: more than there is
  Defer hit{k}
  !before{lb}
  MOVE.l #$7ffffff0,d0
  TokeJsr $c000
.bk_lb
  !oldregs
End Statement
Macro start
  ran=0:s$=""
  MOVE.l #0,sp_times
  !spyin
End Macro
Statement result{times}                 ; the same for every place
  Shared ran,s$
  !CheckEq{ran,21,"defers_ran"}
  !CheckStrEq{s$,"a string 21","string"}
  !CheckEq{times,1,"once"}
End Statement

!TestCase{place}
  !start
  Defer hit{1}
  Defer hit{2}
  !trapit{pl}
.bk_pl
  !oldregs
  !spyout
  result{Peek.l(?sp_times)}
  !CheckEq{Peek.l(?sp_pc)-Peek.l(?sp_want),0,"place"}
  !CheckEq{Peek.l(?sp_usp)-Peek.l(?sp_sp),0,"a7"}
  !CheckStrEq{Peek$(Peek.l(?sp_regs)),"Boom","d0"}
!EndTestCase

!TestCase{in_a_procedure}
  l$=""
  !start
  Defer hit{1}
  inproc{2}
  !spyout
  result{Peek.l(?sp_times)}
  !CheckStrEq{l$,"local 2","local"}
  !CheckEq{Peek.l(?sp_pc)-Peek.l(?sp_want),0,"place"}
  !CheckEq{Peek.l(?sp_usp)-Peek.l(?sp_sp),0,"a7"}
  !CheckStrEq{Peek$(Peek.l(?sp_regs)),"Boom","d0"}
!EndTestCase

!TestCase{in_a_library}                 ; the place is behind a TRAP #0 of memlib
  !start
  Defer hit{1}
  inlib{2}
  !spyout
  result{Peek.l(?sp_times)}
  !CheckEq{Peek.w(Peek.l(?sp_pc)-2),$4e40,"place"}
  n=Peek.l(?sp_sp)-Peek.l(?sp_usp)
  !Check{n>0 AND n<200,"a7"}
  !CheckStrEq{Peek$(Peek.l(?sp_regs)),"Out of Memory!","d0"}
!EndTestCase
