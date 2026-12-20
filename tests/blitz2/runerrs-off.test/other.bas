DEFTYPE .l
Function.l plus1{x.l}
  y.l=x+1
  Function Return y
End Function
Restore vals
Read a.w,b.l
vals: Data.w 5
Data.l 70000
For i.w=1 To 3
  n+1
Next
Select n
  Case 1:n=2
  Case 3:n=6
End Select
SetInt 5
  t+1
End SetInt
Gosub bump
BLITZ
AMIGA
ClrInt 5
NPrint plus1{n+a+b}
End
.bump
  n+1
  Return
