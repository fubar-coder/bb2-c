; a Goto down, up and an On..Goto join subroutines, and each can leave a For
x.w=1
Gosub first
End
.first
  For i.w=1 To 2
    Defer CloseFile 1
    If x=1 Then Goto second
  Next
Return
.second
  If x=1
    Defer CloseFile 2
    On x Goto first,third
  EndIf
  Defer CloseFile 3
Return
.third
  While x=1
    Defer CloseFile 4
  Wend
  Defer CloseFile 5
  If x=2 Then Goto second
Return
.fourth
  Defer CloseFile 6
Return
