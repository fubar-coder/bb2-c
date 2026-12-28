Dim q(3)
Statement fail{x}
  Shared q(),n
  y=x
  n=n+10
  q(y)=1
  n=n+1000
End Statement
n=0
Gosub work
a=1
Stop
End
.work
Stop
b=2
Return
.deep
Gosub bad
n=n+1000
Return
.bad
n=n+100
q(9)=1
n=n+1000
Return
