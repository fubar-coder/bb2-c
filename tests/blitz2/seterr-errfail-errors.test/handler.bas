; in handlers, also inside blocks of them
SetErr
  If x Then ErrFail
  While x
    ErrFail
  Wend
End SetErr
For i=1 To 2
SetErr:ErrFail:End SetErr
Next
End
