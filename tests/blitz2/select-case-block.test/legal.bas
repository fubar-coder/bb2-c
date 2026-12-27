; legal.bas: none of these is an error
a=1:x=2
Select x                           ; blocks that end in front of the Case
  If a : a=2 : End If
  Case 1
    If a Then a=1
  Case 2
    If a Then a=1 Else a=2
  Case 3
    If a
      a=1
    Else
      a=2
    End If
  Case 4
    While a<3 : a+1 : Wend
  Case 5
    Repeat
      a+1
    Until a>5
  Case 6
    For i=1 To 2
      For j=1 To 2
        If j=2 Then a+1
    Next j,i
  Case 7
    SetErr
      End
    End SetErr
  Default
    a=0
End Select
If a Then Select x : Case 1 : a=1 : Default : a=2 : End Select
If a                               ; a whole Select in a block
  Select x
    Case 1
  End Select
Else
  Select x
    Default
  End Select
End If
While a>0
  Select x
    Case 1
    Default
  End Select
  a-1
Wend
Repeat
  Select x
    Case 1
    Default
  End Select
  a+1
Until a>2
For i=1 To 2
  Select i
    Case 1
    Default
  End Select
Next
SetErr
  Select x
    Case 1
    Default
  End Select
  End
End SetErr
For i=1 To 2                       ; blocks around and between nested Selects
  Select i
    Case 1
      If a
        Select x
          Case 1
            a=1
          Case 2
            If a Then a=3
          Default
            a=4
        End Select
      End If
    Case 2
      While a>0
        Select a
          Case 1
          Default
        End Select
        a-1
      Wend
    Default
  End Select
Next
End
