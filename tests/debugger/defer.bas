DEFTYPE .l
Dim q(5)
Statement note{k}
  Shared ran
  ran=ran*10+k
End Statement
Statement fails{k}
  Shared ran,j,q()
  ran=ran*10+k
  q(j)=1
  ran=ran*10+8
End Statement
Statement mark{k}
  If WriteFile(0,"RAM:dbgdefer"+Str$(k))
    CloseFile 0
  EndIf
End Statement
j=9:way=1
Stop
If way=2 Then Goto breaks
If way=3 Then Goto closes
For i=1 To 1
  Defer note{1}
  Defer note{2}
  q(j)=1
  a=1
Next
b=1
Stop
ran=0:j=9
For i=1 To 1
  Defer note{3}
  Defer fails{4}
  Defer note{5}
  a=2
Next
b=2
Stop
ran=0
SetErr
  h=ran
  Goto past
End SetErr
If 1
  Defer note{6}
  Stop
  q(j)=1
  a=3
EndIf
.past
ClrErr
b=3
Stop
ran=0
Defer mark{1}
Defer note{7}
Goto ending
.breaks
Defer mark{2}
If 1
  Defer note{1}
  n.l=SetSignal_($1000,$1000)
  NPrint "a Print"
  a=4
EndIf
.closes
Defer mark{3}
q(j)=1
.ending
a=5
