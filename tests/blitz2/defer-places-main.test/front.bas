; a child of defer-places-main.test.bas: the code in front of the first
; label of a program with a Gosub
DEFTYPE .l
Statement run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement last{}
  Shared t$
  NPrint t$
End Statement
Defer last{}
For i=1 To 2
  Defer run{"F"}
  If i=2
    Defer run{"I"}
    t$=t$+"b"
  EndIf
  t$=t$+"a"
Next
If 1
  Defer run{"1"}
  Gosub inner
  t$=t$+"c"
EndIf
t$=t$+"d"
End
.inner
  Defer run{"S"}
  t$=t$+"s"
  Return
