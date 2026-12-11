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
End
.dcp
Dc.l 1e10
.dtp
Data.l 1e10
