; defer-memory (OpenSpec changes scope-cleanup and defer-block-heads, #1477) - the
; Defer blocks (libs/seterrlib): the one of a call by Gosub comes from a store of eight;
; eight more at a time come from AllocMem, which stay for the next calls and go
; when the program ends.  The Defers of one call need no memory, however many they
; are, and those of a Statement none at any depth.  A Defer whose call gets no
; block runs its statement at once,
; raises "Out of Memory!" and registers nothing.  The program runs through
; inject (track: what the process leaves allocated).  (Without a handler:
; defer-memory-reported.)
; Correct: the checks, and nothing is left allocated.
DEFTYPE .l
Statement dm_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement dm_next{}                    ; the number of the call, and back to the one around it
  Shared t$,lvl
  t$=t$+Str$(lvl)
  lvl-1
End Statement
Statement dm_mark{n.l}
  Shared ran,bad
  If n<>100-ran Then bad+1
  ran+1
End Statement
Statement dm_down{n.l}
  k=101-n
  Defer dm_mark{k}
  If n>1 Then dm_down{n-1}
End Statement
; AllocMem as this program sees it: those for eight Defer blocks counted (dm_n),
; refused while dm_no is set
.dm_task
  Dc.l 0
.dm_size
  Dc.l 0
.dm_old
  Dc.l 0
.dm_n
  Dc.l 0
.dm_all                               ; every call of this program
  Dc.l 0
.dm_no
  Dc.l 0
Macro patch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l -32764(a5),a1               ; what eight Defer blocks more take, with a
  MOVEA.l 8(a1),a1                    ; link: one lies behind the other (libs/seterrlib)
  MOVE.l 8(a1),d0
  SUB.l a1,d0
  LSL.l #3,d0
  ADDQ.l #4,d0
  MOVE.l d0,dm_size
  MOVEA.l 4,a6
  MOVE.l 276(a6),dm_task
  CLR.l dm_n
  CLR.l dm_no
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l #dm_alloc,d0
  JSR -420(a6)                        ; SetFunction
  MOVE.l d0,dm_old
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro
Macro unpatch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l dm_old,d0
  JSR -420(a6)
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro

!TestCase{blocks}                     ; 20 calls, each with a Defer
  Goto bl_go
.dm_alloc
  MOVE.l a0,-(a7)
  MOVEA.l 276(a6),a0
  CMPA.l dm_task,a0
  BNE dm_alloc1
  ADDQ.l #1,dm_all
  CMP.l dm_size,d0                    ; eight Defer blocks
  BNE dm_alloc1
  TST.l dm_no
  BNE dm_alloc2
  ADDQ.l #1,dm_n
.dm_alloc1
  MOVEA.l (a7)+,a0
  MOVE.l dm_old,-(a7)
  RTS
.dm_alloc2
  MOVEA.l (a7)+,a0
  MOVEQ #0,d0
  RTS
.bl_sub
  lvl+1
  Defer dm_run{Chr$(64+lvl)}
  If lvl<20
    Gosub bl_sub
    lvl-1
  EndIf
  Return
.bl_go
  !patch
  For k=1 To 8                        ; eight need no memory
    t$="":lvl=20-8
    Gosub bl_sub
  Next
  MOVE.l dm_n,d0:PutReg d0,n8
  s$=t$
  For k=1 To 3                        ; they stay
    t$="":lvl=0
    Gosub bl_sub
  Next
  MOVE.l dm_n,d0:PutReg d0,n20
  !unpatch
  !CheckStrEq{s$,"TSRQPONM","eight"}
  !CheckStrEq{t$,"TSRQPONMLKJIHGFEDCBA","twenty"}
  !CheckEq{n8,0,"blocks_for_eight"}
  !CheckEq{n20,2,"blocks_for_twenty"}
!EndTestCase

!TestCase{one_call}                   ; eleven Defers and a handler between them
  t$=""
  !patch
  For i=1 To 2
    Defer dm_run{"1"}
    Defer dm_run{"2"}
    Defer dm_run{"3"}
    Defer dm_run{"4"}
    SetErr
      t$=t$+"wrong"
    End SetErr
    Defer dm_run{"5"}
    Defer dm_run{"6"}
    Defer dm_run{"7"}
    Defer dm_run{"8"}
    Defer dm_run{"9"}
    If 1
      Defer dm_run{"A"}
      Defer dm_run{"B"}
    EndIf
  Next
  !unpatch
  MOVE.l dm_n,d0:PutReg d0,n
  !CheckStrEq{t$,"BA987654321BA987654321","order"}
  !CheckEq{n,0,"blocks"}
!EndTestCase

!TestCase{procedures}                 ; its Defer block is in its frame
  ran=0:bad=0
  !patch
  CLR.l dm_all
  dm_down{100}
  MOVE.l dm_all,d0:PutReg d0,a
  !unpatch
  !CheckEq{ran,100,"each_once"}
  !CheckEq{bad,0,"the_last_first"}
  !CheckEq{a,0,"allocations"}
!EndTestCase

!TestCase{no_memory}                  ; the ninth block: the handler outside takes the error
  t$="":m=0
  Goto nm_go
.nm_sub
  lvl+1
  Defer dm_next{}
  If lvl<20 Then Gosub nm_sub
  t$=t$+"wrong"
  Return
.nm_go
  lvl=0
  !patch
  MOVE.l #1,dm_no
  SetErr                              ; the case has the first of the eight blocks
    PutReg d0,m
    t$=t$+"h"
    Goto nm_on
  End SetErr
  Gosub nm_sub
  t$=t$+"wrong"
.nm_on
  t$=t$+"."
  !unpatch
  !CheckStrEq{t$,"87654321h.","order"}
  !CheckStrEq{Peek$(m),"Out of Memory!","message"}
!EndTestCase
