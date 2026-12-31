; in every block, in a line of an If, behind another statement
Statement f{}
Defer CloseFile 0
If x Then Statement Return
End Statement
Function g{a.l}
If a Then Defer CloseFile a Else Defer CloseFile 0
Function Return 1
End Function
For i=1 To 2:Defer CloseFile i:Next
While x
Defer CloseFile 0
Repeat
Defer CloseFile 1
Until x
Wend
Select x
Defer CloseFile 0
Case 1
Defer CloseFile 1
Default
Defer CloseFile 2
End Select
f{}:y=g{1}
SetErr
Defer CloseFile 0
End SetErr
Gosub part
End
part:
Defer CloseFile 0
Return
