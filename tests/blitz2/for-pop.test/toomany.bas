; toomany.bas: more Pop For in a row than open loops
For i=1 To 3
  For j=1 To 3
    Pop For:Pop For
    Pop For
    Goto out
  Next
Next
out:
End
