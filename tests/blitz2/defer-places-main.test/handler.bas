; a child of defer-places-main.test.bas: a SetErr and two Defers in one
; block with an error between them; the handler leaves the block by Goto, or
; goes on in it, in front of the second Defer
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
  SetErr
    t$=t$+"H"
    Goto out
  End SetErr
  Defer run{"1"}
  t$=t$+"a"
  MOVEQ #0,d0:TRAP #0
  Defer run{"2"}
  t$=t$+"y"
EndIf
.out
t$=t$+"/"
If 1
  SetErr
    t$=t$+"H"
    Goto goon
  End SetErr
  Defer run{"3"}
  t$=t$+"b"
  MOVEQ #0,d0:TRAP #0
  t$=t$+"y"
.goon
  Defer run{"4"}
  t$=t$+"c"
EndIf
t$=t$+"d"
End
