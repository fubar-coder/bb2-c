; defer-memory (OpenSpec change scope-cleanup, #1477) - the entries of the
; Defers and handlers (libs/seterrlib): eight at a time need no memory,
; further ones come in blocks of eight, which stay for the next ones and go
; when the program ends.  A Defer that gets none runs its statement at once,
; raises "Out of Memory!" and registers nothing.  The program runs through
; inject (track: what the process leaves allocated).  (Without a handler:
; defer-memory-reported.)
; Correct: the checks, and nothing is left allocated.
DEFTYPE .l
Statement dm_run{a$}
  Shared t$
  t$=t$+a$
End Statement
; AllocMem as this program sees it: the blocks of records counted (dm_n),
; refused while dm_no is set
.dm_task
  Dc.l 0
.dm_old
  Dc.l 0
.dm_n
  Dc.l 0
.dm_no
  Dc.l 0
Macro patch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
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
  CMPI.l #260,d0                      ; a block of eight records
  BNE dm_alloc1
  MOVEA.l 276(a6),a0
  CMPA.l dm_task,a0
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
  For k=1 To 3                        ; the blocks stay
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

!TestCase{below_handler}              ; the ninth entry goes in below a handler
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
  !CheckEq{n,1,"blocks"}
!EndTestCase

!TestCase{no_memory}                  ; the handler of the block takes the error
  t$="":m=0
  !patch
  MOVE.l #1,dm_no
  If 1
    SetErr
      PutReg d0,m
      t$=t$+"h"
      Goto nm_on
    End SetErr
    Defer dm_run{"1"}
    Defer dm_run{"2"}
    Defer dm_run{"3"}
    Defer dm_run{"4"}
    Defer dm_run{"5"}
    Defer dm_run{"6"}
    Defer dm_run{"7"}
    Defer dm_run{"8"}
    t$=t$+"wrong"
.nm_on
    t$=t$+"."
  EndIf
  !unpatch
  !CheckStrEq{t$,"8h.7654321","order"}
  !CheckStrEq{Peek$(m),"Out of Memory!","message"}
!EndTestCase
