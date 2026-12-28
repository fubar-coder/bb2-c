x=3:b.l=0:y.l=0:s0.l=0:s1.l=0:s$="abc"
Stop
MOVE.l a7,d0
PutReg d0,s0
Select x
y=y+1
Case 3
b=b+1
End Select
Select s$
Case "abd"
b=b+10
End Select
Select x
y=y+10
y=y+100
Case 4
b=b+100
End Select
b=b+1000
MOVE.l a7,d0
PutReg d0,s1
Stop
End
