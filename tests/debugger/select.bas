x=3:n=2:w.q=1.5:r.l=0:s.l=0
Stop
MOVE.l #4711,d0
MOVE.l #1066,d1
Goto over
b=b+5000
over:
PutReg d0,r
PutReg d1,s
Select x
Case n+7
b=b+1000
Case n+1
b=b+3
End Select
Select w*n
Case w+7
b=b+1000
Case 3
b=b+20
End Select
Select Str$(x)
Case "9"
b=b+1000
Case Str$(x)
b=b+100
End Select
b=b+500
Stop
End
twice:
n=n+0
Select n
Case 2
m=m+1
End Select
Return
