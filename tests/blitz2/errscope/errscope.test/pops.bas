; Pop If, Pop While and Pop Repeat: several in a row from the inside out
While a<3
  Repeat
    If a=1
      If a=2
        SetErr:End:End SetErr
        Pop If:Pop If:Pop Repeat:Pop While
        Goto out
      Else
        Pop If
        Goto out
      End If
    End If
  Until a=1
Wend
.out
