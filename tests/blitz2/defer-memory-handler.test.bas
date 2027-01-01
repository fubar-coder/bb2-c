; defer-memory-handler (OpenSpec change scope-cleanup, #1477) - each call of a
; recursion opens a file and defers its closing, until a Defer gets no
; memory for its entry: that one closes its file at once, and the error runs
; the others on its way to the handler outside.  Three Defers and the
; handler take the first entries, since a program has five files.  (What a block of entries
; is: defer-memory; without a handler: defer-memory-reported.)
; Correct: the checks: five files, each closed once when the handler starts,
; the last one first, and nothing is left allocated.
DEFTYPE .l
Statement dy_shut{n.l}
  Shared t$
  CloseFile n
  t$=t$+Str$(n)
End Statement
Statement dy_none{}
End Statement
Statement dy_open{n.l}
  Shared ok
  If WriteFile(n,"RAM:defer-memory"+Str$(n))=0 Then Statement Return
  ok+1
  FileOutput n
  NPrint "file",n
  DefaultOutput
  Defer dy_shut{n}
  dy_open{n+1}
End Statement
; AllocMem as this program sees it: a block of records is refused
.dy_task
  Dc.l 0
.dy_old
  Dc.l 0
Macro patch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVE.l 276(a6),dy_task
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l #dy_alloc,d0
  JSR -420(a6)                        ; SetFunction
  MOVE.l d0,dy_old
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro
Macro unpatch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l dy_old,d0
  JSR -420(a6)
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
End Macro

!TestCase{recursion}
  Goto re_go
.dy_alloc
  MOVE.l a0,-(a7)
  CMPI.l #260,d0                      ; a block of eight records
  BNE dy_alloc1
  MOVEA.l 276(a6),a0
  CMPA.l dy_task,a0
  BNE dy_alloc1
  MOVEA.l (a7)+,a0
  MOVEQ #0,d0
  RTS
.dy_alloc1
  MOVEA.l (a7)+,a0
  MOVE.l dy_old,-(a7)
  RTS
.re_go
  t$="":h$="":ok=0:m=0
  !patch
  Defer dy_none{}
  Defer dy_none{}
  Defer dy_none{}
  SetErr                              ; the fourth of the eight without a block
    PutReg d0,m
    h$=t$
    Goto re_on
  End SetErr
  dy_open{0}
  t$=t$+"wrong"
.re_on
  !unpatch
  n=0
  For i=0 To 4                        ; a file that is open cannot be read
    If ReadFile(0,"RAM:defer-memory"+Str$(i))
      FileInput 0
      If Edit$(20)="file"+Str$(i) Then n+1
      DefaultInput
      CloseFile 0
    EndIf
    KillFile "RAM:defer-memory"+Str$(i)
  Next
  !CheckEq{ok,5,"opened"}
  !CheckStrEq{h$,"43210","closed"}
  !CheckStrEq{t$,"43210","each_once"}
  !CheckEq{n,5,"written"}
  !CheckStrEq{Peek$(m),"Out of Memory!","message"}
!EndTestCase
