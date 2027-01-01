; handlers, one between the Defers of a While and of a For left open, and a ClrErr
x.w=1
SetErr
  End
End SetErr
While x=1
  Defer CloseFile 1
  For i.w=1 To 2
    SetErr
      End
    End SetErr
    Defer CloseFile 2
    If x=1 Then Goto inside
  Next
.inside
Wend
ClrErr
End
