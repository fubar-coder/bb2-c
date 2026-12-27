; toomany.bas: more Pop Select in a row than open Selects
w=1
Select w
  Case 1
    Select w
      Case 1:Pop Select:Pop Select
        Pop Select
        Goto out
    End Select
End Select
out:
End
