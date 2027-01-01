; defer-memory-handler (OpenSpec changes scope-cleanup and defer-block-heads, #1477) -
; each call of a recursion by Gosub opens a file and defers its closing, until a Defer
; gets no memory for the Defer block of its call: that one closes its file at once, and
; the error runs
; the others on its way to the handler outside.  The case and three calls
; take the first blocks, since a program has five files.  (What a Defer block
; is: defer-memory; without a handler: defer-memory-reported.)
; Correct: the checks: five files, each closed once when the handler starts,
; the last one first, and nothing is left allocated.
DEFTYPE .l
Statement dy_shut{}                   ; the file opened last that is still open
  Shared t$,top
  top-1
  CloseFile top
  t$=t$+Str$(top)
End Statement
Statement dy_none{}
End Statement
; AllocMem as this program sees it: eight Defer blocks are refused
.dy_task
  Dc.l 0
.dy_size
  Dc.l 0
.dy_old
  Dc.l 0
Macro patch
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l -32764(a5),a1               ; what eight Defer blocks more take, with a
  MOVEA.l 8(a1),a1                    ; link: one lies behind the other (libs/seterrlib)
  MOVE.l 8(a1),d0
  SUB.l a1,d0
  LSL.l #3,d0
  ADDQ.l #4,d0
  MOVE.l d0,dy_size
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
  CMP.l dy_size,d0                     ; eight Defer blocks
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
.dy_deep                               ; three calls, then those that open a file
  k+1
  Defer dy_none{}
  If k<3 Then Gosub dy_deep
  Gosub dy_open
  t$=t$+"wrong"
  Return
.dy_open
  If WriteFile(top,"RAM:defer-memory"+Str$(top))=0 Then Return
  ok+1
  FileOutput top
  NPrint "file",top
  DefaultOutput
  top+1
  Defer dy_shut{}
  Gosub dy_open
  t$=t$+"wrong"
  Return
.re_go
  t$="":h$="":ok=0:m=0:top=0:k=0
  !patch
  SetErr                              ; in the first of the eight blocks of the store
    PutReg d0,m
    h$=t$
    Goto re_on
  End SetErr
  Gosub dy_deep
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
