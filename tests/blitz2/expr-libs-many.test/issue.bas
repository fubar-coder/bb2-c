; issue.bas (#1347): the expression of the issue, 35 libraries with
; relocations used for the first time in it; compiled only (Event, Wait
; and the requesters need a window)
Dim List l(1)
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
a.l=!m0+!m1+!m2+!m3+!m4+!m5
