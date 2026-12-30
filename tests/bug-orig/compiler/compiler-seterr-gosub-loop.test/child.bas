; compiler-seterr-gosub-loop.test/child.bas: the only labels stand behind
; the SetErr of the loop and behind the loop.  The Gosub enters the loop at
; its label, runs through the end of the loop to the SetErr and returns.
DEFTYPE .l
SetErr
  NPrint "outer handler"
  End
End SetErr
Repeat
  SetErr
    NPrint "handler of the ended call"
    End
  End SetErr
.inside
  n+1
  If n=3 Then Return
Until n=1
Gosub inside
NPrint "returned ",n
Gosub other
End
.other
  LEA -16(a7),a7:MOVEQ #0,d0:TRAP #0
  Return
