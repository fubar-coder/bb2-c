; a child of defer-source-end.test.bas: the end of the source in a subroutine,
; where a Defer fails; the handler goes on to an End
DEFTYPE .l
Statement run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement last{}
  Shared t$
  NPrint t$
End Statement
Statement fail{a$}
  Shared t$
  t$=t$+a$
  MOVEQ #1,d0:TRAP #0
  t$=t$+"wrong"
End Statement
Defer last{}
Defer run{"A"}
SetErr
  t$=t$+"h"
  Goto out
End SetErr
Gosub inner
.out
t$=t$+"."
End
.inner
Defer run{"wrong"}
Defer fail{"C"}
Defer run{"D"}
