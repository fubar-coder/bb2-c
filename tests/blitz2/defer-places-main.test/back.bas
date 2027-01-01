; a child of defer-places-main.test.bas: a Goto back executes two Defers in
; the other order, in an If and outside every block; no Gosub
DEFTYPE .l
Statement run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement last{}
  Shared t$
  NPrint t$
End Statement
Defer last{}
If 1
  Goto i8
.i9
  Defer run{"1"}
  Goto i7
.i8
  Defer run{"2"}
  Goto i9
.i7
  t$=t$+"a"
EndIf
t$=t$+"b"
Goto o8
.o9
Defer run{"3"}
Goto o7
.o8
Defer run{"4"}
Goto o9
.o7
t$=t$+"c"
End
