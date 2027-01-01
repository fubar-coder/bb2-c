; a Pop Gosub: no subroutine shares, and a Defer takes the first free place
x.w=1
Gosub a1
End
.a1
  Defer CloseFile 1
  Gosub a2
Return
.a2
  Defer CloseFile 2
  If x=1 Then Pop Gosub:Goto a3
Return
.a3
  While x=1
    Defer CloseFile 3
    Gosub a2
  Wend
  If x=1
    Defer CloseFile 4
  EndIf
Return
