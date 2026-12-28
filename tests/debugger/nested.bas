Function dbl{x}
  z=x*2
  Function Return z
End Function
Statement pr{x}
  Shared r
  y=x*2
  Gosub ps
  r=r+y
  Statement Return
.ps
  y=y+100
  Return
End Statement
Stop
a=1
Gosub s1
b=a
Gosub s1
c=a
pr{3}
d=r
pr{4}
e=r
Gosub s2
f=a
Stop
End
.s1
Gosub s2
a=a+1
Return
.s2
a=a+10
Return
