; onmixed.bas: On Goto, one target known, the other further down
For i=1 To 3
  a:
  On i Goto a,b
Next
b:
End
