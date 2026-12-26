; endless recursion through a Function without parameters (#1449); run
; from the editor with runtime error checking it has to end with "Out of
; Stack Space"
Function.l f{}
  Function Return f{}+1
End Function

NPrint "start"
x.l=f{}
NPrint "behind"
