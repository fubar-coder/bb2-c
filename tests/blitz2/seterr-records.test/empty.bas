; only empty SetErr: no handler, no code
a.l=1
SetErr
End SetErr
For i.l=1 To 2
  SetErr:End SetErr
Next
NPrint "empty ",a
End
