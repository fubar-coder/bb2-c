; a child of defer-places-main.test.bas: a procedure that ends behind a Pop Gosub, then a
; Goto out of a For without Pop For: this text stands behind no Pop Gosub
DEFTYPE .l
Statement run{a$}
  Shared t$
  t$=t$+a$
End Statement
n=3
Gosub part
t$=t$+"b"
NPrint t$
End
.part
Statement never{}
  Gosub inner
  Statement Return
inner:
  Pop Gosub
End Statement
For i=1 To n
  If i=2 Then Goto out
  t$=t$+"."
Next
.out
Defer run{"1"}
t$=t$+"o"
Return
