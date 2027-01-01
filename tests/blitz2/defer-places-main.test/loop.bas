; a child of defer-places-main.test.bas: a loop with a Defer over three
; passes, a second one only in the second, one in an If only in the third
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
n=0
While n<3
  n+1
  t$=t$+Str$(n)
  Defer run{"W"}
  If n<>2 Then Goto goon
  Defer run{"S"}
.goon
  If n=3
    Defer run{"I"}
    t$=t$+"c"
  EndIf
  t$=t$+"."
Wend
t$=t$+"e"
End
