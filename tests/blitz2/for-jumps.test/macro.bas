; macro.bas: the Goto comes from a macro, the line is the call's
Macro leave
  If `1=2 Then Goto `2
End Macro
For i=1 To 3
  !leave{i,in}
Next
For j=1 To 3
in:
Next
End
