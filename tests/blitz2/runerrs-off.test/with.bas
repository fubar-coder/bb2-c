DEFTYPE .l
Function.l plus1{x.l}
  y.l=x+1
RunErrsOff
  Function Return y
End Function
RunErrsOn
RunErrsOff
Restore vals
Read a.w,b.l
RunErrsOn
vals: Data.w 5
Data.l 70000
RunErrsOff
For i.w=1 To 3
  n+1
RunErrsOn
Next
Select n
  Case 1:n=2
RunErrsOff
  Case 3:n=5
End Select
RunErrsOn
SetInt 5
  t+1
RunErrsOff
End SetInt
RunErrsOn
Gosub bump
BLITZ
RunErrsOff
AMIGA
RunErrsOn
ClrInt 5
NPrint plus1{n+a+b}
End
.bump
RunErrsOff
  n+1
  Return
RunErrsOn
