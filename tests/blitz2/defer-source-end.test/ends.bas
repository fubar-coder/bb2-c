; a child of defer-source-end.test.bas: it ends at the end of its source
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
Defer run{"1"}
For i=1 To 2
  Defer run{"F"+Str$(i)}
Next
Defer run{"2"}
t$=t$+"."
