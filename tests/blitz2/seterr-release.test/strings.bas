; seterr-release.test/strings.bas: no variable is a string and nothing is
; allocated, so memlib is in the program only for strings1lib's work area;
; an error in a Function that a string expression calls, 100 times
DEFTYPE .l
Function st_num{e}
  If e Then MOVEQ #0,d0:TRAP #0
  Function Return 5
End Function
n=0
SetErr
  Goto st_on
End SetErr
.st_on
n+1
If n<=100 Then NPrint "abc"+Str$(st_num{1})
ClrErr
NPrint "x"+Str$(st_num{0})+" "+Str$(n-1)
End
