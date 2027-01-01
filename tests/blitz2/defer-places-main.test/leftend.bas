; a child of defer-places-main.test.bas: a For left by On..Goto without Pop For
; in front of two handlers; the inner one comes to its End SetErr, which passes
; the error to the outer one; no Gosub
DEFTYPE .l
Goto begin
.boom
  Dc.b "Boom",0
  Even
.begin
For i=1 To 3
  If i=2 Then On 1 Goto out
Next
.out
SetErr
  NPrint t$+"O"
  End
End SetErr
If 1
  SetErr
    t$=t$+"h"
    If t$="hhh"
      NPrint t$
      End
    EndIf
  End SetErr
  MOVE.l #boom,d0:TRAP #0
EndIf
If t$="never"                        ; the original refuses the program
  Defer NPrint t$
EndIf
End
