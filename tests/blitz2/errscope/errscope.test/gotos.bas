; Goto out of nested blocks, down and up, with and without Pop For
.start
a=1
While a<9
  Repeat
.top
    SetErr
      Goto done                 ; out of both
    End SetErr
    If a=2 Then Goto done
    If a=3 Then Goto lower      ; out of the Repeat
    If a=4 Then Goto near       ; stays in it
.near
    If a=5 Then Goto top        ; up, in the same block
    If a=6 Then Goto start      ; up, out of both
    a+1
  Until a>7
.lower
Wend
For i=1 To 2
  While a<9
    SetErr
      Goto upper                ; out of the While
    End SetErr
    If a=3 Then Goto done       ; the For stays: out of the While
    If a=4 Then Pop For:Goto done
    a+1
  Wend
.upper
Next
If a=1 Then Goto done           ; a block without a SetErr
.done
