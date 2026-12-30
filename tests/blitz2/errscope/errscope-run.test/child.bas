; the program run from the editor: a handler in a loop
n=0
Repeat
  SetErr
    Goto again
  End SetErr
  n+1
  If n<3 Then Goto again
.again
Until n>2
NPrint "tries ",n
End
