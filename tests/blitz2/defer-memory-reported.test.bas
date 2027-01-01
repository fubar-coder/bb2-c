; defer-memory-reported (OpenSpec changes scope-cleanup and defer-block-heads, #1477) - as
; defer-memory, without a handler: the first Defer that gets no memory runs
; its statement at once, and then "Out of Memory!" is reported and the
; program ends.
; Correct: the checks, the requester, and nothing is left allocated.
DEFTYPE .l
Statement dm_run{l.l}                 ; the first one: that without memory
  Shared ran
  If ran=0
    !CheckEq{l,9,"at_once"}
    !ExpectError{"Out of Memory!","reported"}
  EndIf
  ran+1
End Statement
; AllocMem as this program sees it: the first eight Defer blocks are refused
.dm_task
  Dc.l 0
.dm_size
  Dc.l 0
.dm_old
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
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l #dm_alloc,d0
  JSR -420(a6)                        ; SetFunction
  MOVE.l d0,dm_old
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro

!TestCase{recursion}
  Goto nr_go
.dm_alloc
  MOVE.l a0,-(a7)
  CMP.l dm_size,d0                     ; eight Defer blocks
  BNE dm_alloc1
  MOVEA.l 276(a6),a0
  CMPA.l dm_task,a0
  BEQ dm_alloc2
.dm_alloc1
  MOVEA.l (a7)+,a0
  MOVE.l dm_old,-(a7)
  RTS
.dm_alloc2                             ; only once: the program ends behind it
  MOVEM.l d1/a1,-(a7)
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l dm_old,d0
  JSR -420(a6)                        ; SetFunction
  MOVEM.l (a7)+,d1/a1
  MOVEA.l (a7)+,a0
  MOVEQ #0,d0
  RTS
.nr_sub
  lvl+1
  Defer dm_run{lvl}
  If lvl<20 Then Gosub nr_sub
  Return
.nr_go
  ran=0:lvl=0
  !patch
  Gosub nr_sub
  !CheckEq{ran,-1,"goes_on"}          ; never reached: the error ends the program
!EndTestCase
