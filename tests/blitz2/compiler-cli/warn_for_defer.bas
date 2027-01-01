; warn_for_defer - in a program with a Defer the compiler writes the Pop For that
; a Goto out of a loop lacks (#1477), so forleave is given for the constant loops
; too, without runtime error checking as well: at the end, in the order of the
; lines, since the Defer can stand further down
Statement nothing{}
End Statement
  For c=1 To 3
    Goto out1                           ; forleave, forward
  Next
.out1
.again
  n.w+1
  If n>2 Then Goto over
  For c=1 To 3
    If c=1 AND n=1 Then Pop For:Goto over ; none
    If c=2 Then Goto again              ; forleave, back
    If c=1 Then Goto nextc              ; none: in the loop
.nextc
    On n Goto over                      ; forleave with checks only
  Next
.over
  Defer nothing{}
  NPrint "ok"
  End
