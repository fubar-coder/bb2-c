; a child of defer-places-main.test.bas: a For left by On..Goto without Pop For,
; then an If with a Defer, then End; no Gosub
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
For i=1 To 3
  Defer run{"1"}
  On i Goto out
Next
.out
t$=t$+"."
If 1
  Defer run{"2"}
  t$=t$+"a"
EndIf
End
