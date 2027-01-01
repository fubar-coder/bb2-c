; a child of defer-places-main.test.bas: the end of a While with a handler and an If that an
; On..Goto can leave, in a For behind such a Gosub; the handler ends with the While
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
Gosub mysub
For i=1 To n
  c=0
  While c<1
    c+1
    SetErr
      t$=t$+"X"
      Goto fin
    End SetErr
    If i=5
      Defer run{"1"}
      On 1 Goto away
    EndIf
  Wend
Next
MOVE.l #boom,d0:TRAP #0
NPrint t$+"end"
End
.away
.fin
NPrint t$+"fin"
End
.mysub
  If 1
    Defer run{"d"}
  EndIf
  Return
.boom
  Dc.b "Boom",0
  Even
