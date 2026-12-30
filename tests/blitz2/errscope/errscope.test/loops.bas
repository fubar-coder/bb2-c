; a label behind a SetErr in a loop: While, in an If inside it
While i<3
  If i=1
    SetErr
      End
    End SetErr
  End If
  Gosub part
  i+1
  If i=9
.part
    Return
  End If
Wend
