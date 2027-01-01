; no Gosub: both directly
x.l=1
.part
Defer CloseFile 0
If x=1
  Defer CloseFile 1
EndIf
End
