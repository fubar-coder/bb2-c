; default.bas: the Default in an If
a=1:x=2
Select x
  Case 1
    NPrint "one"
  If a
    Default
      NPrint "default"
  End If
End Select
End
