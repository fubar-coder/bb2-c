; warn_seterr - each warning once in a program that is compiled again for its
; SetErr (change seterr-scope): of a type, of a jump at the end of the pass and of
; an operand of the inline assembler; CREATE EXECUTABLE has three passes here
  n=3:q.l=7
  SetErr
    Goto over
  End SetErr
  a.q=q/2                               ; divfrac
  For i=1 To n
    If i=2 Then Goto over               ; forleave
    If i=3
      Pop For                           ; popforstay
    EndIf
  Next
.over
  MOVE.l #4294967295,d0                 ; decwrap
  NPrint "ok"
  End
