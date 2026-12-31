; a Return, a Pop and a Goto in front of the Defer, in a subroutine
Gosub part
End
.part
While x
  If x=1 Then Return
  If x=2 Then Pop While:Goto out
  If x=3 Then Goto out
  Defer CloseFile 0
Wend
.out
Return
