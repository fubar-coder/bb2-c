; a SetErr in front of every label, in no loop: no call can run it
SetErr
  End
End SetErr
For i=1 To 3
.inloop
  Gosub part
Next
End
.part
Return
