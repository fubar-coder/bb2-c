; a subroutine begins behind each unconditional jump, and not behind another statement
x.w=1
Gosub a1
Goto out
.a1
  Defer CloseFile 1
Return
.a2
  Defer CloseFile 2
Goto out
.out
  Defer CloseFile 3
End
.a4
  Defer CloseFile 4
  x=2
.a5
  Defer CloseFile 5
Return
Statement s{}
  Defer CloseFile 1
  Statement Return
.s1
  Defer CloseFile 2
  AsmExit
.s2
  Defer CloseFile 3
  Defer CloseFile 4
End Statement
Function.l f{}
  Defer CloseFile 1
  Function Return 1
.f1
  Defer CloseFile 2
End Function
.a6
  Defer CloseFile 6
Return
