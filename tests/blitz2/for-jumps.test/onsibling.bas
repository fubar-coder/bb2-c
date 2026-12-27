; onsibling.bas: On Goto into the loop behind, all targets at one depth
For i=1 To 3
  On i Goto a,b
Next
For j=1 To 3
  a:
  b:
Next
End
