; a child of defer-places-main.test.bas: nested Ifs with a Defer each, and
; an If beside an inner one; no Gosub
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
  Defer run{"1"}
  t$=t$+"a"
  If 1
    Defer run{"2"}
    If 1
      Defer run{"3"}
      t$=t$+"b"
    EndIf
    If 1
      Defer run{"4"}
      t$=t$+"c"
    EndIf
    t$=t$+"d"
  EndIf
  If 1
    Defer run{"5"}
    t$=t$+"e"
  EndIf
  t$=t$+"f"
EndIf
t$=t$+"g"
End
