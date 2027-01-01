; a child of defer-places-main.test.bas: a Statement whose only Defer stands
; in a subroutine of its own, which executes End
DEFTYPE .l
Statement run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement last{}
  Shared t$
  NPrint t$
End Statement
Statement ends{}
  Shared t$
  Gosub inner
  t$=t$+"y"
  Statement Return
.inner
  Defer run{"1"}
  t$=t$+"a"
  End
End Statement
Defer last{}
ends{}
t$=t$+"y"
