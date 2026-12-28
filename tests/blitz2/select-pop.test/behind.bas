; behind.bas: a Pop Select in a subroutine behind the Select
w=1
Select w
  Case 1:Gosub leave
End Select
End
leave:
Pop Select
Return
