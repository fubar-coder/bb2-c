; string.bas: a Select of a string
a$="b"
Select a$
  Default
    NPrint "default"
  Case "b"
    NPrint "b"
End Select
End
