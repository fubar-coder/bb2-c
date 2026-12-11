; compiler-lone-decimal-beyond-long.test/point-beyond.bas: whole literals with a point beyond the Long range (#1328)
r2.l=4294967297.0 : NPrint r2
#c=1e10
NPrint #c
t.l=1e10 LSR 1 : NPrint t
k.l=-1 : u.l=k AND 1e10 : NPrint u
MOVE.l #1e10,d0
PutReg d0,m.l
NPrint m
NPrint Peek.l(?dcp)
Restore dtp : Read x.l
NPrint x
#c2=2147483648.0
#c3=4294967296.0
#c4=-2147483649.0
NPrint #c2 : NPrint #c3 : NPrint #c4
MOVE.l #2147483648.0,d0
PutReg d0,m2.l
NPrint m2
End
.dcp
Dc.l 1e10
.dtp
Data.l 1e10
