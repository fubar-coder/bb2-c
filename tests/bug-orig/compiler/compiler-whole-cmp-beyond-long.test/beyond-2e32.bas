; compiler-whole-cmp-beyond-long.test/beyond-2e32.bas: a decimal literal beyond 4294967295 compared with a Long (#1327)
l.l=1 : r.l=0
r=(l<4294967296)
NPrint r
l=0
r=(l=4294967296)
NPrint r
r=(l<>4294967296)
NPrint r
rc.l=0
Select l
  Case 4294967296 : rc=1
  Default : rc=2
End Select
NPrint rc
End
