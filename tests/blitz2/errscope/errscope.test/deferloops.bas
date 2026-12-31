; a Defer in each kind of block, one Next for two loops
For i.l=1 To 2
  Defer CloseFile i
  For j.l=1 To 2
    Defer CloseFile j
Next j,i
Repeat
  Select i
    Defer CloseFile 0
    Case 1
      Defer CloseFile 1
    Default
      If x Then Defer CloseFile 2 Else Defer CloseFile 3
  End Select
Until 1
Defer CloseFile 4
