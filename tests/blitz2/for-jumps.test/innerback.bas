; innerback.bas: from two loops deep into the loop before them
For i=1 To 3
  in:
Next
For k=1 To 2
  For j=1 To 3
    Goto in
  Next
Next
End
