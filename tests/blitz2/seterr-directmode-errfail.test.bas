; seterr-directmode-errfail (OpenSpec change seterr-scope, #1466) - ErrFail as
; a line of the debugger's direct mode, typed by the scripted debugger module
; (tests/corpus/amiga/scriptdbug.c) at the Stop of the case, behind an error
; that handler B took.
; Correct: as in the program: B ends, and handler A takes the error.
DEFTYPE .l
.sd_boom
  Dc.b "Boom",0
  Even
!TestCase{errfail_line}
  a=0:b=0:k=1:msg=?sd_boom
  SetErr                              ; A
    PutReg d0,msg
    a+1
    Goto sf_end
  End SetErr
  If k
    SetErr                            ; B
      b+1
      Goto sf_stop
    End SetErr
    MOVE.l #sd_boom,d0:TRAP #0
.sf_stop
    Stop
    b+100
  EndIf
.sf_end
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase
