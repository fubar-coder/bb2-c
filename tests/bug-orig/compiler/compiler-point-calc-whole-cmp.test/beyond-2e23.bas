; beyond-2e23.bas: whole decimal calculations with a point from 8388608 up (#1334)
Statement sp{p.l}
  NPrint p
End Statement
l.l=-2 : r.l=0
r=(l=4294967294.0)
NPrint r
r=(l=4294967293.5+0.5)
NPrint r
r=(l<>4294967294.0)
NPrint r
m.l=-1
r=(m=4294967294.5+0.5)
NPrint r
rc.l=0
Select l
  Case 4294967294.0 : rc=1
  Default : rc=2
End Select
NPrint rc
Select l
  Case 4294967293.5+0.5 : rc=1
  Default : rc=2
End Select
NPrint rc
l=1
r=(l=4294967296.0*1)
NPrint r
r=(l<4294967296.0*1)
NPrint r
l=16777216
r=(l=16777217.0+0)
NPrint r
l=16777217
r=(l=16777217.0+0)
NPrint r
s.l=4294967296.0*1
NPrint s
s2.l=4294967297.0*1
NPrint s2
w.w=4294967297.0*1
NPrint w
t.l=(4294967295.5+0.5) LSR 1
NPrint t
sp{4294967297.0*1}
x.l=(4294967296.5+0.5) AND 255
NPrint x
End
