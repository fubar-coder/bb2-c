; seterr-directmode-return (OpenSpec change seterr-scope, #1466) - Return as a
; line of the debugger's direct mode in a program with a handler, typed by
; the scripted debugger module (tests/corpus/amiga/scriptdbug.c) at the Stop
; of the case.
; Correct: the line is no part of a subroutine: "Return without Gosub", which
; the handler takes with the stack of its SetErr.
DEFTYPE .l
!TestCase{return_line}
  a=0:b=0:msg=0:v=0
  MOVE.l a7,d0:PutReg d0,sp0
  SetErr
    PutReg d0,msg
    MOVE.l a7,d0:PutReg d0,v
    a+1
    Goto sr_end
  End SetErr
  Stop
  b=100
.sr_end
  ClrErr
  !CheckEq{a,1,"handler"}
  !CheckEq{b,0,"stopped_place"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Return without Gosub","message"}
!EndTestCase
