; seterr-records (OpenSpec change seterr-scope, #1466) - the registered
; SetErr handlers (libs/seterrlib): one per block of each call, the newest
; on top, in blocks of eight.  An error starts the newest one with the stack
; of its SetErr and the message in D0; ClrErr takes away that of its own
; block and call.  The program runs through inject (track: what the process
; leaves allocated).
; Correct: the checks, and nothing is left allocated.  The original has one
; handler for the whole program.
DEFTYPE .l

Statement sr_error{m}                 ; a runtime error in a procedure
  GetReg d0,m
  TRAP #0
End Statement
Macro boom
  sr_error{?sr_boom}
End Macro
.sr_boom
  Dc.b "Boom",0
  Even
; AllocMem as this program sees it: the blocks of records counted (sr_n),
; refused while sr_fail is set
.sr_task
  Dc.l 0
.sr_old
  Dc.l 0
.sr_n
  Dc.l 0
.sr_fail
  Dc.l 0
.sr_regs
  Dcb.b 120,0
Function sr_look{n$}                  ; two instructions of seterrlib in the file n$
  l=Exists(n$)
  m=AllocMem_(l+8,$10001)
  f=0
  If ReadFile(0,n$)
    ReadMem 0,m,l
    CloseFile 0
    For p=m To m+l Step 2
      If Peek.l(p)=$22780004          ; MOVEA.l 4.w,a1
        If Peek.l(p+4)=$bfe9003a Then f=-1 ; CMPA.l 58(a1),a7
      EndIf
    Next
  EndIf
  FreeMem_ m,l+8
  Function Return f
End Function

Macro patch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVE.l 276(a6),sr_task
  CLR.l sr_n
  CLR.l sr_fail
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l #sr_alloc,d0
  JSR -420(a6)                        ; SetFunction
  MOVE.l d0,sr_old
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro
Macro unpatch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l sr_old,d0
  JSR -420(a6)
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro

!TestCase{recursion}                  ; 20 calls, each with a handler
  Dim sp(41)
  Goto rc_go
.sr_alloc
  MOVE.l a0,-(a7)
  CMPI.l #260,d0
  BNE sr_alloc1
  MOVEA.l 276(a6),a0
  CMPA.l sr_task,a0
  BNE sr_alloc1
  TST.l sr_fail
  BNE sr_alloc2
  ADDQ.l #1,sr_n
.sr_alloc1
  MOVEA.l (a7)+,a0
  MOVE.l sr_old,-(a7)
  RTS
.sr_alloc2
  MOVEA.l (a7)+,a0
  MOVEQ #0,d0
  RTS
.rc_sub
  lvl+1
  MOVE.l a7,d0:PutReg d0,v
  sp(lvl)=v
  SetErr
    PutReg d0,msg
    MOVE.l a7,d0:PutReg d0,v
    PutReg a4,fr
    ran+1
    If v<>sp(lvl) Then wrong+1
    If fr<>root Then wrong+1
    If Peek$(msg)<>"Boom" Then wrong+1
    Goto rc_on
  End SetErr
  If lvl<20 Then Gosub rc_sub
  !boom
  wrong+1
.rc_on
  ClrErr
  lvl-1
  Return
.rc_go
  PutReg a4,root
  !patch
  For k=1 To 8                        ; eight need no memory
    lvl=20-8:ran=0:wrong=0
    MOVE.l a7,d0:PutReg d0,sp0
    Gosub rc_sub
    MOVE.l a7,d0:PutReg d0,sp1
  Next
  MOVE.l sr_n,d0:PutReg d0,n8
  For k=1 To 3                        ; the blocks stay
    lvl=0:ran=0:wrong=0
    Gosub rc_sub
  Next
  MOVE.l sr_n,d0:PutReg d0,n20
  !unpatch
  !CheckEq{ran,20,"handlers"}
  !CheckEq{wrong,0,"stack_and_message"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{n8,0,"blocks_for_eight"}
  !CheckEq{n20,2,"blocks_for_twenty"}
!EndTestCase

!TestCase{no_memory}                  ; the ninth handler gets none
  Dim sq(41)
  Goto nm_go
.nm_sub
  lvl+1
  SetErr
    PutReg d0,msg
    MOVE.l a7,d0:PutReg d0,v
    taken+1
    Goto nm_on
  End SetErr
  MOVE.l a7,d0:PutReg d0,v
  sq(lvl)=v
  If lvl<40 Then Gosub nm_sub
.nm_on
  If taken=1 AND at=0 Then at=lvl:sv=v
  ClrErr
  lvl-1
  Return
.nm_go
  lvl=0:taken=0:at=0:outer=0
  !patch
  MOVE.l #1,sr_fail
  SetErr
    outer+1
    Goto nm_out
  End SetErr
  Gosub nm_sub
  !boom
.nm_out
  ClrErr
  !unpatch
  !CheckEq{taken,1,"taken"}
  !CheckEq{at,8,"level"}              ; 1 of the case and 7 of the calls
  !CheckEq{sv,sq(7),"stack"}
  !CheckStrEq{Peek$(msg),"Out of Memory!","message"}
  !CheckEq{outer,1,"outer_handler"}
!EndTestCase

!TestCase{again}                      ; the same SetErr in 1000 passes
  !patch
  a=0:b=0
  SetErr
    a+1
    Goto ag_on
  End SetErr
  For i=1 To 1000
    SetErr
      b+1
      Goto ag_next
    End SetErr
    If i=1000 Then !boom
.ag_next
    ClrErr
  Next
  !boom
.ag_on
  ClrErr
  !unpatch
  MOVE.l sr_n,d0:PutReg d0,n
  !CheckEq{b,1,"handler_of_the_loop"}
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{n,0,"blocks"}
!EndTestCase

!TestCase{error_in_handler}           ; an error in the handler enters it again
  MOVE.l a7,d0:PutReg d0,sp0
  n=0:wrong=0
  SetErr
    MOVE.l a7,d0:PutReg d0,v
    If v<>sp0 Then wrong+1
    n+1
    If n<5 Then !boom
    Goto eh_on
  End SetErr
  !boom
.eh_on
  ClrErr
  !CheckEq{n,5,"entered"}
  !CheckEq{wrong,0,"stack"}
!EndTestCase

!TestCase{handler_body}               ; the body is no block of its own
  a=0:b=0
  SetErr
    a+1
    Goto hb_out
  End SetErr
  For i=1 To 2
    If i=2
      SetErr
        For j=1 To 2
          b+1
        Next
        ClrErr                        ; the handler itself
        !boom
        b=100
      End SetErr
      !boom
    EndIf
  Next
.hb_out
  ClrErr
  !CheckEq{b,2,"handler"}
  !CheckEq{a,1,"outer_handler"}
!EndTestCase

!TestCase{registers}                  ; ClrErr keeps them, SetErr all but d0, a0 and a1
  MOVEM.l d2-d7/a2-a3/a6,-(a7)
  For k=1 To 2
    MOVEM.l rg_in,d0-d7/a0-a3/a6
    SetErr
      End
    End SetErr
    MOVEM.l d0-d7/a0-a3/a6,sr_regs
    MOVEM.l rg_in,d0-d7/a0-a3/a6
    ClrErr
    MOVEM.l d0-d7/a0-a3/a6,sr_regs+52
  Next
  MOVEM.l (a7)+,d2-d7/a2-a3/a6
  bad=0
  For i=0 To 12
    If i<>0 AND i<>8 AND i<>9
      If Peek.l(?sr_regs+i*4)<>Peek.l(?rg_in+i*4) Then bad+1
    EndIf
    If Peek.l(?sr_regs+52+i*4)<>Peek.l(?rg_in+i*4) Then bad+100
  Next
  !CheckEq{bad,0,"kept"}
  Goto rg_on
.rg_in
  Dc.l $11111111,$22222222,$33333333,$44444444,$55555555,$66666666,$77777777
  Dc.l $88888888,$99999999,$aaaaaaaa,$bbbbbbbb,$cccccccc,$dddddddd
.rg_on
!EndTestCase

!TestCase{empty}                      ; an empty SetErr
  !CheckEq{Exists("@TESTDIR@/empty"),Exists("@TESTDIR@/none"),"same_size"}
  !CheckEq{sr_look{"@TESTDIR@/empty"},0,"no_runtime"}
  !Check{sr_look{"@TESTDIR@/handler"}<>0,"runtime_found"}
!EndTestCase
