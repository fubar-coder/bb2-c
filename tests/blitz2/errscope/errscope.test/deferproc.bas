; the same in a procedure; no call in the main program runs a Defer
.first
Statement f{x.l}
  Gosub part
  Statement Return
.part
  While x
    If x=1 Then Return
    If x=2 Then Pop While:Goto out
    If x=3 Then Goto out
    Defer CloseFile x
  Wend
.out
  Return
End Statement
f{1}
Gosub empty
End
.empty
Return
