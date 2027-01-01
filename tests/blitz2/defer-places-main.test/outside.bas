; a child of defer-places-main.test.bas: Defers outside every block, one in
; front of an If and one behind it, and End inside a further If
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
Defer run{"1"}
If 1
  Defer run{"2"}
  t$=t$+"a"
EndIf
Defer run{"3"}
If 1
  Defer run{"4"}
  t$=t$+"b"
  End
EndIf
t$=t$+"y"
