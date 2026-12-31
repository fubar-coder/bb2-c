; in the block of the SetErr, behind its handler
If x
SetErr
  Goto away
End SetErr
MOVE.l #0,d0:TRAP #0
away:
ErrFail
End If
End
