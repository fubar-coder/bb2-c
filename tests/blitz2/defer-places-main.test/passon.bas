; a child of defer-places-main.test.bas: an ErrFail in a For of a handler, behind a
; Gosub whose Return leaves the empty block of its call; the outer handler takes it
DEFTYPE .l
Statement run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement last{}
  Shared t$
  NPrint t$
End Statement
n=3
SetErr
  NPrint t$+"O"
  End
End SetErr
If 1
  SetErr
    t$=t$+"h"
    If Len(t$)>8
      NPrint t$+"LOOP"
      End
    EndIf
    Gosub mysub
    For i=1 To n
      If i=2 Then ErrFail
    Next
  End SetErr
  MOVE.l #boom,d0:TRAP #0
EndIf
NPrint t$+"end"
End
.mysub
  If 1
    Defer run{"d"}
  EndIf
  Return
.boom
  Dc.b "Boom",0
  Even
