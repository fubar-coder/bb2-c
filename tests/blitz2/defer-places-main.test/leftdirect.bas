; a child of defer-places-main.test.bas: as leftend.bas, with the assembler in a
; Statement only, so the handlers of the main program are reached directly
DEFTYPE .l
Statement boom{}
  MOVE.l #text,d0:TRAP #0
  Statement Return
.text
  Dc.b "Boom",0
  Even
End Statement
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
  boom{}
EndIf
If t$="never"                        ; the original refuses the program
  Defer NPrint t$
EndIf
End
