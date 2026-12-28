Dim q(3)
Statement fail{x}
  Shared q(),n
  For y=1 To x
    Gosub fsub
  Next
  Statement Return
.fsub
  For z=1 To 2
    n=n+20
    q(9)=1
    n=n+1000
  Next
  Return
End Statement
n=200:b=500:e=3
For i=1 To e
b=b+i
If i=1 Then Stop
c=b
Next
a=1
Stop
End
.bad
For k=1 To 5
For w.w=1 To e
n=n+11
q(9)=1
n=n+1000
Next
Next
Return
