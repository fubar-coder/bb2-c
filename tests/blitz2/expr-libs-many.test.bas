; expr-libs-many (#1347) - one expression whose terms call more than 32
; libraries with relocations, each used for the first time in it.  The
; port keeps the relocations of a library used while an expression is
; built until the library's code is written; its table held 32 libraries,
; and the 33rd ended the compile with "SetInt without End SetInt".  The
; original has no such table.
; Case run: the expression of the issue (35 libraries; runtime error
; checking on makes more than 32 of them relocate), behind an If that is
; never true (Event, Wait and the requesters need a window); then the
; libraries' commands that need none are called from a second expression,
; their code relocated through the first one; a term whose value depends
; on the system is multiplied by 0.
; The data source issue.bas: the program of the issue, compiled only.
; Correct: both compile; the case gives 73, the sum of the other terms.
Macro m0
SystemDate+VoiceLoc+SerialEvent(0)+Frames(0)+Point(0,0)+NumPars
End Macro
Macro m1
PeekSound(0,0)+True+Eof(0)+XStatus+MenuChecked(0,0,0)+Event
End Macro
Macro m2
HPropPot(0,0)+CursX+CopLoc+ShapeWidth(0)+Red(0)+SMouseX
End Macro
Macro m3
ILBMWidth+Peek(0)+Joyx(0)+Sin(0)+WBWidth+BankSize(0)
End Macro
Macro m4
Wait+RexxEvent(0)+GetMedNote(0)+GTGetInteger(0,0)+ShapesHit(0,0,0,1,0,0)+FirstItem(l())
End Macro
Macro m5
Len(Str$(1))+Len(Inkey$)+Len(FileRequest$("",b$,c$))+Len(ASLFileRequest$("",b$,c$))+Len("a")
End Macro
Macro t0
Sgn(SystemDate)+0*NumPars+0*XStatus+Sgn(ExecVersion)+0*Joyx(1)+Sgn(Sin(1))
End Macro
Macro t1
Peek.l(&v)+Len(Str$(1))+Asc("A")+FirstItem(l())+0*ILBMWidth+RectsHit(0,0,4,4,2,2,4,4)
End Macro

!TestCase{run}
  Dim List l(1)
  go.l=0 : a.l=0 : v.l=5
  If go=1
    a=!m0+!m1+!m2+!m3+!m4+!m5
  EndIf
  !CheckEq{a,0,"skipped"}
  a=!t0+!t1+0*VoiceLoc+0*Bank(0)
  !CheckEq{a,73,"sum"}
!EndTestCase
