; proc.bas: in a Statement, to a local label by its full name
Statement s{}
  For i=1 To 3
    Goto main'in
  Next
.main
  For j=1 To 3
.'in
  Next
End Statement
s{}
End
