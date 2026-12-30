; seterr-release (OpenSpec change seterr-scope, #1466, #1471) - the release
; of the local memory in front of a SetErr handler (libs/seterrlib `start`,
; `release` of libs/acidlibs/memlib.c), where the original has nothing:
; errors that go from handler to handler, an error in the release itself,
; interrupts, a program that has memlib only through strings1lib.  The
; memory of the original: bug-orig test errtraplib-seterr-local-memory.
; Correct: the checks, and nothing is left allocated at the end.
DEFTYPE .l
.sl_boom
  Dc.b "Boom",0
  Even
.sl_second
  Dc.b "Second",0
  Even
Statement sl_calls{n,e,s$}            ; n calls deep, three blocks each (s$ too)
  u$=s$+"x"
  v$=String$("v",500)
  If n>0
    sl_calls{n-1,e,u$}
  Else
    If e Then MOVE.l #sl_boom,d0:TRAP #0
  EndIf
End Statement
Statement sl_int{n}                   ; called from the interrupt routine
  SHARED ic
  If n<0 Then ic+100000
  ic+1
End Statement

; FreeMem as this program sees it, while sl_watch is set: counted; the
; sl_raise-th raises an error
.sl_task
  Dc.l 0
.sl_old
  Dc.l 0
.sl_watch
  Dc.l 0
.sl_n
  Dc.l 0
.sl_raise
  Dc.l 0
Macro patch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVE.l 276(a6),sl_task
  CLR.l sl_n
  CLR.l sl_raise
  CLR.l sl_watch
  MOVEA.l a6,a1
  MOVEA.w #-210,a0
  MOVE.l #sl_free,d0
  JSR -420(a6)                        ; SetFunction
  MOVE.l d0,sl_old
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro
Macro unpatch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVEA.l a6,a1
  MOVEA.w #-210,a0
  MOVE.l sl_old,d0
  JSR -420(a6)
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro

!TestCase{before_the_handler}         ; all 33 blocks, then its first statement
  Goto bh_go
.sl_free
  TST.l sl_watch
  BEQ sl_free1
  MOVE.l a0,-(a7)
  MOVEA.l 276(a6),a0
  CMPA.l sl_task,a0
  MOVEA.l (a7)+,a0                    ; keeps the CCR
  BNE sl_free1
  ADDQ.l #1,sl_n
  SUBQ.l #1,sl_raise
  BNE sl_free1
  MOVE.l #sl_second,d0
  TRAP #0
.sl_free1
  MOVE.l sl_old,-(a7)
  RTS
.bh_go
  g$="global":w=0:n=0
  sl_calls{10,0,g$}
  !patch
  SetErr
    CLR.l sl_watch
    Goto bh_on
  End SetErr
  MOVEQ #1,d0:MOVE.l d0,sl_watch
  sl_calls{10,1,g$}
  w=1
.bh_on
  ClrErr
  !unpatch
  MOVE.l sl_n,d0:PutReg d0,n
  !CheckEq{w,0,"abandoned"}
  !CheckEq{n,33,"blocks_freed"}
  !CheckStrEq{g$,"global","global_string"}
!EndTestCase

!TestCase{error_in_release}           ; the fifth FreeMem raises one
  g$="global":w=0:n=0:h=0:msg=0
  sl_calls{10,0,g$}
  !patch
  SetErr
    CLR.l sl_watch
    PutReg d0,msg
    h+1
    Goto er_on
  End SetErr
  MOVEQ #1,d0:MOVE.l d0,sl_watch
  MOVEQ #5,d0:MOVE.l d0,sl_raise
  sl_calls{10,1,g$}
  w=1
.er_on
  ClrErr
  !unpatch
  MOVE.l sl_n,d0:PutReg d0,n
  a=AvailMem_(0)
  sl_calls{10,0,g$}
  b=AvailMem_(0)
  !CheckEq{w,0,"abandoned"}
  !CheckEq{h,1,"handler_once"}
  !CheckStrEq{Peek$(msg),"Second","message"}
  !CheckEq{n,32,"blocks_freed"}       ; the last block of that list is lost
  !CheckEq{a-b,0,"later_calls"}
  !CheckStrEq{g$,"global","global_string"}
!EndTestCase

!TestCase{handler_to_handler}         ; errors in the handler's own calls
  g$="global":w=0:h=0:x=0:y=0:msg=0
  sl_calls{10,0,g$}
  a=AvailMem_(0)
  SetErr
    y=AvailMem_(0)
    PutReg d0,msg
    Goto hh_on
  End SetErr
  If g$<>""
    SetErr
      h+1
      x=AvailMem_(0)
      If h<3 Then sl_calls{h+3,1,g$}  ; it enters itself again
    End SetErr                        ; the last error goes on
    sl_calls{10,1,g$}
    w=1
  EndIf
.hh_on
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{h,3,"inner_handler"}
  !CheckEq{a-x,0,"inner_memory"}
  !CheckEq{a-y,0,"outer_memory"}
  !CheckStrEq{g$,"global","global_string"}
!EndTestCase

!TestCase{interrupted}                ; a procedure called by an interrupt
  Goto in_go
.in_sub
  sl_int{1}
  Return
.in_go
  g$="global":ic=0:n=0:bad=0
  sl_calls{10,0,g$}
  SetInt 5                            ; (takes memory until the ClrInt)
    sl_int{1}
    Gosub in_sub
  End SetInt
  a=AvailMem_(0)
  SetErr
    b=AvailMem_(0)
    If a<>b Then bad+1
    Goto in_next
  End SetErr
.in_next
  n+1
  If ic<300 Then sl_calls{10,1,g$}
  ClrErr
  c=AvailMem_(0)
  ClrInt 5
  !Check{ic>=300,"interrupts"}
  !Check{n>10,"errors"}
  !CheckEq{bad,0,"handlers"}
  !CheckEq{a-c,0,"end"}
  !CheckStrEq{g$,"global","global_string"}
!EndTestCase

!TestCase{strings_only}               ; memlib only for the work area
  *r.TLRun=!RunProgram{"@TESTDIR@/strings","strings"}
  !CheckStrEq{*r\printed,"x5 100"+Chr$(10),"printed"}
!EndTestCase
