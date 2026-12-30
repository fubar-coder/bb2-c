; the child of seterr-passon-debugger.test.bas
DEFTYPE .l
Goto go
.boom
  Dc.b "Boom",0
  Even
.go
SetErr
  n+1
  If WriteFile(0,"RAM:seterr-passon")
    FileOutput 0
    NPrint n
    CloseFile 0
  EndIf
  DefaultOutput
End SetErr
If n=0 Then MOVE.l #boom,d0:TRAP #0
End
