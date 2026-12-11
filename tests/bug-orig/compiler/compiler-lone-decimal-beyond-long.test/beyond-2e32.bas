; compiler-lone-decimal-beyond-long.test/beyond-2e32.bas: whole decimal literals from 4294967296 to 5368709119 (#1328)
Statement s{p.l}
  NPrint p
End Statement
#c=4294967297
NPrint Str$(4294967296)
r.l=0 : If 4294967296 Then r=1
NPrint r
r2.l=4294967296 : NPrint r2
r3.l=5368709117 : NPrint r3
b.b=4294967301 : NPrint b
NPrint #c
s{4294967296}
Dim a.b(4294967299)
a(3)=5 : NPrint a(3)
t.l=4294967296 LSR 1 : NPrint t
k.l=1 : u.l=k+4294967297 : NPrint u
Restore dtl : Read dla.l,dlb.l,dlc.l
NPrint dla : NPrint dlb : NPrint dlc
Restore dtf : Read dfa.f
NPrint dfa
End
.dtl
Data.l 4294967301,2147483648,-2147483648
.dtf
Data.f 4294967296
