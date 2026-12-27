; onfwd.bas: On Goto, both targets further down, at different depths
For i=1 To 3
  On i Goto a,b
  a:
Next
b:
End
