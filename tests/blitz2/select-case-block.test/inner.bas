; inner.bas: a Case behind a whole Select, in the If around that one
a=1:x=2
Select x
  Case 1
    If a
      Select x
        Case 1
          NPrint "one"
      End Select
  Case 2
      NPrint "two"
    End If
End Select
End
