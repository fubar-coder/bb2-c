; swap.bas: the For around the Select ends in it, and another one begins
For i=1 To 3
  Select i
    Case 1
      NPrint "one"
  Next
  For j=1 To 3
    Case 2
      NPrint "two"
  End Select
Next
End
