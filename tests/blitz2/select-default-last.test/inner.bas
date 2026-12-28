; inner.bas: the inner Select has the Case behind its Default
x=2
Select x
  Case 1
    Select x
      Default
        NPrint "default"
      Case 2
        NPrint "two"
    End Select
  Case 2
    NPrint "outer two"
End Select
End
