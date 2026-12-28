; outer.bas: the outer Select has it, behind a whole Select in its Default
x=2
Select x
  Case 1
    NPrint "one"
  Default
    Select x
      Case 3
        NPrint "three"
      Default
        NPrint "default"
    End Select
  Case 2
    NPrint "two"
End Select
End
